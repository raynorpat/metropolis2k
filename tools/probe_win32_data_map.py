"""Exercise the supplied demo's statistics tile routine with a stub raster sink."""

import argparse
import hashlib
from pathlib import Path
import struct

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_EIP, UC_X86_REG_ESP

from probe_win32_dispatch import HASH


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--exe", type=Path, required=True)
    data = parser.parse_args().exe.read_bytes()
    if hashlib.sha256(data).hexdigest() != HASH:
        parser.error("unexpected Win95 demo SHA-256")
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(0x400000, 0x200000)
    with pefile.PE(data=data) as pe:
        cpu.mem_write(0x400000, pe.get_memory_mapped_image())

    def put(address, value):
        cpu.mem_write(address, struct.pack("<I", value))

    x, y = 73, 26
    cpu.mem_write(0x510000, bytes(0x30000))
    put(0x4b2b58 + 4*x, 0x510000)
    put(0x4b3a10 + 4*x, 0x511000)
    put(0x4b3db8, 0x520000)
    put(0x4b090c, 0)
    put(0x4b0914, 200)
    put(0x4b091c, 500)
    put(0x4b0930, 40)
    put(0x4b0934, 70)
    put(0x520004 + 756*8, 9)
    draws = []

    def record(machine, address, size, user_data):
        args = machine.reg_read(UC_X86_REG_ESP) + 4
        draws.append(tuple(v & 65535 for v in struct.unpack("<3I", machine.mem_read(args, 12))))

    cpu.mem_write(0x401370, b"\xc3")
    cpu.hook_add(UC_HOOK_CODE, record, begin=0x401370, end=0x401370)
    layers = [(0x4b3540,2), (0x4b3048,4), (0x4b3c28,4), (0x4b30d8,2),
              (0x4b2030,4), (0x4b3428,2), (0x4b3ca8,2), (0x4b3678,4),
              (0x4b3710,1), (0x4b3710,1), (0x4b3c28,4)]
    digest = 2166136261
    for mode, (table, divisor) in enumerate(layers, 1):
        put(0x4b3004, mode)
        pointer = table + 4*(x//divisor)
        put(pointer, 0x530000)
        for value in range(256):
            cpu.mem_write(0x530000 + y//divisor, bytes([value]))
            draws.clear()
            cpu.reg_write(UC_X86_REG_ESP, 0x5ff000)
            cpu.mem_write(0x5ff000, struct.pack("<III", 0x540000, x, y))
            cpu.emu_start(0x42f86c, 0x540000, count=300)
            if (cpu.reg_read(UC_X86_REG_EIP) != 0x540000 or len(draws) != 1
                    or draws[0][1:] != (40, 61)):
                raise RuntimeError(f"unexpected draw for {mode}, {value}: {draws}")
            digest = ((digest ^ (draws[0][0] - 500)) * 16777619) & 0xffffffff
        put(pointer, 0)
    print(f"{len(layers)*256} picks at ({x},{y}), sprite digest {digest:08x}")


if __name__ == "__main__":
    main()
