"""Run the supplied Win95 demo's normal map picker on synthetic ALTM rows."""

import argparse
import hashlib
from pathlib import Path
import struct

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32
from unicorn.x86_const import UC_X86_REG_ESP, UC_X86_REG_EIP, UC_X86_REG_EAX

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
    # Stub only the view lookup. Use native dispatch, both scan branches,
    # packed-coordinate validation and the actual elevation helper.
    cpu.mem_write(0x402725, b'\xb8' + struct.pack('<I', 0x510000) + b'\xc3')
    cpu.mem_write(0x4d1cd8, bytes(4))
    cpu.mem_write(0x4b3918, struct.pack('<h', 123))
    cpu.mem_write(0x4b391c, struct.pack('<h', -37))
    for x in range(128):
        cpu.mem_write(0x4b3a10 + x * 4, struct.pack('<I', 0x520000 + x * 256))

    def pick(dx, dy):
        cpu.mem_write(0x5ff000, struct.pack('<Iii', 0x530000, dx + 123, dy - 37))
        cpu.reg_write(UC_X86_REG_ESP, 0x5ff000)
        cpu.emu_start(0x437ea4, 0x530000, count=30000)
        if cpu.reg_read(UC_X86_REG_EIP) != 0x530000:
            raise RuntimeError("picker failed to return")
        return cpu.reg_read(UC_X86_REG_EAX) & 0xffff

    for zoom, scale in enumerate((1, 2, 4)):
        cpu.mem_write(0x510140, struct.pack('<hI', zoom, 0))
        cpu.mem_write(0x520000, bytes(32768))
        points = [(4*scale, -2*scale), (4*scale, 506*scale), (-400*scale, 250*scale),
                  (408*scale, 250*scale), (0, -50*scale), (0, 540*scale)]
        print("flat", zoom, [hex(pick(x, y)) for x, y in points])
        front = 0x520000 + 256*21 + 2*11
        for elevation in (0, 1, 2 << 5):
            cpu.mem_write(front, struct.pack('<H', elevation))
            print("foreground", zoom, elevation, hex(pick(44*scale, 58*scale)))
        for x in range(128):
            for y in range(128):
                ground = (x * 7 + y * 3) % 32
                water = 31 if (x + y * 5) % 11 == 0 else 0
                cpu.mem_write(0x520000 + 256*x + 2*y, struct.pack('<H', 0xfc00 | ground | water << 5))
        digest = 2166136261
        for x in range(-490, 491, 31):
            for y in range(-40, 540, 13):
                hit = pick(x*scale + 1, y*scale - 1)
                digest = ((digest ^ hit) * 16777619) & 0xffffffff
        print("asymmetric", zoom, hex(digest))


if __name__ == "__main__":
    main()
