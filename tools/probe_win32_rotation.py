"""Check the Win95 counterclockwise plane loop on synthetic columns."""

import argparse
import hashlib
from pathlib import Path
import struct

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_ECX, UC_X86_REG_EIP, UC_X86_REG_ESP

from probe_win32_dispatch import HASH


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--exe", type=Path, required=True)
    args = parser.parse_args()
    data = args.exe.read_bytes()
    if hashlib.sha256(data).hexdigest() != HASH:
        parser.error("unexpected Win95 demo SHA-256")
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(0x400000, 0x200000)
    with pefile.PE(data=data) as pe:
        cpu.mem_write(0x400000, pe.get_memory_mapped_image())
    cpu.reg_write(UC_X86_REG_ESP, 0x5ff000)
    cpu.reg_write(UC_X86_REG_ECX, 0x510000)
    pointers = (0x4b50f0, 0x4b2b58, 0x4b3dd0, 0x4b3200, 0x4b3a10, 0x4b2df0, 0x4b3710)
    for plane, pointer in enumerate(pointers):
        for x in range(128):
            address = 0x520000 + plane * 65536 + x * 256
            cpu.mem_write(pointer + 4*x, struct.pack("<I", address))
    cpu.mem_write(0x560000, struct.pack("<16384H", *range(16384)))
    for x in range(2):
        cpu.mem_write(0x520000 + 256*x, bytes(range(128)))
        cpu.mem_write(0x580000 + 256*x, bytes([2*x])*128)

    def run(start, stop):
        cpu.emu_start(start, stop, count=3000000)
        if cpu.reg_read(UC_X86_REG_EIP) != stop:
            raise RuntimeError("rotation block did not complete")

    run(0x456f14, 0x456fea)  # initialize ramp lookup and stack frame
    run(0x457095, 0x4574a4)  # skip center-picking and projection calls
    result = struct.unpack("<16384H", cpu.mem_read(0x560000, 32768))
    for x in range(128):
        for y in range(128):
            if result[y*128 + 127-x] != x*128+y:
                raise RuntimeError(f"unexpected transform at {x},{y}")
    print("16384 cells matched (x,y) -> (y,127-x)")

    # Replace the building setter with its XBLD write only. No statistics,
    # callbacks, simulation or live window state are exercised here.
    def assign(machine, address, size, user_data):
        args = machine.reg_read(UC_X86_REG_ESP) + 4
        x, y, building = struct.unpack("<III", machine.mem_read(args, 12))
        machine.mem_write(0x520000 + 256*(x & 127) + (y & 127), bytes([building & 255]))

    cpu.mem_write(0x40175d, b"\xc3")
    cpu.hook_add(UC_HOOK_CODE, assign, begin=0x40175d, end=0x40175d)
    run(0x457502, 0x4576c3)
    for bit in (0, 2):
        for tile in (29, 81, 93, 97, 106):
            offset = tile*256 + 127 - bit//2
            print(tile, bit, "->", cpu.mem_read(0x520000 + offset, 1)[0],
                  cpu.mem_read(0x580000 + offset, 1)[0])


if __name__ == "__main__":
    main()
