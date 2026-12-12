"""Trace the supplied Win95 demo's underground sprite requests on one tile."""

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

    # Stub the view lookup and raster sink. All heights are one except
    # the flat soil metric, which distinguishes top from bottom alignment.
    cpu.mem_write(0x402725, b"\xb8" + struct.pack("<I", 0x510000) + b"\xc3")
    cpu.mem_write(0x401370, b"\xc3")
    put(0x510140, 1)
    put(0x4b3918, 40)
    put(0x4b391c, 60)
    put(0x4b090c, 0)
    put(0x4b0914, 128)
    put(0x4b0918, 128)
    put(0x4b3db8, 0x520000)
    for i in range(500, 1000):
        cpu.mem_write(0x520004 + 8*i, struct.pack("<HH", 5 if i == 805 else 1, 16))
    draws = []

    def record(machine, address, size, user_data):
        args = machine.reg_read(UC_X86_REG_ESP) + 4
        draws.append(tuple(v & 65535 for v in struct.unpack("<4I", machine.mem_read(args, 16))))

    cpu.hook_add(UC_HOOK_CODE, record, begin=0x401370, end=0x401370)
    for und, flags, depth, building in [
        (0, 0, 0, 0), (1, 0x20, 0, 0), (16, 0x30, 0, 0), (30, 0, 0, 0),
        (31, 0x30, 0, 0), (32, 0, 0, 0), (35, 0, 0, 0), (0, 0, 1, 0),
        (0, 0, 3, 0), (0, 0x30, 0, 112), (1, 2, 0, 97), (0, 0x80, 0, 29),
    ]:
        planes = {0x4b3a10: depth << 10, 0x4b2b58: 0, 0x4b3dd0: und, 0x4b3710: flags,
                  0x4b50f0: building, 0x4b2df0: 0x81, 0x4b3200: 0}
        for i, (address, value) in enumerate(planes.items()):
            put(address, 0x530000 + i*4)
            put(0x530000 + i*4, value)
        draws.clear()
        cpu.reg_write(UC_X86_REG_ESP, 0x5ff000)
        cpu.mem_write(0x5ff000, struct.pack("<III", 0x540000, 0, 0))
        cpu.emu_start(0x42ee48, 0x540000, count=1000)
        if cpu.reg_read(UC_X86_REG_EIP) != 0x540000:
            raise RuntimeError("tile routine failed to return")
        print(und, flags, depth, building, draws)


if __name__ == "__main__":
    main()
