"""Run the supplied demo's two palette loops on uniquely tagged colors."""
import argparse
import hashlib
from pathlib import Path
import struct

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32
from unicorn.x86_const import UC_X86_REG_EIP, UC_X86_REG_ESP

from probe_win32_dispatch import HASH


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--exe", type=Path, required=True)
    image = parser.parse_args().exe.read_bytes()
    if hashlib.sha256(image).hexdigest() != HASH:
        parser.error("unexpected Win95 demo SHA-256")
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(0x400000, 0x200000)
    with pefile.PE(data=image) as pe:
        cpu.mem_write(0x400000, pe.get_memory_mapped_image())
    colors = bytearray(range(256))
    ranges = [(1, 0x4b17d8, 171, 49), (0, 0x4b1ca8, 224, 16)]
    for _, address, start, count in ranges:
        cpu.mem_write(address, b"".join(bytes((i, 255-i, i ^ 85, 1))
                                       for i in range(start, start+count)))
    digest = 2166136261
    for beat in range(1, 33):
        for fast, address, start, count in ranges:
            if not fast and beat % 8:
                continue
            cpu.reg_write(UC_X86_REG_ESP, 0x5ff000)
            cpu.mem_write(0x5ff000, struct.pack("<II", 0x540000, fast))
            cpu.emu_start(0x4489fc, 0x540000, count=5000)
            if cpu.reg_read(UC_X86_REG_EIP) != 0x540000:
                raise RuntimeError("palette loop did not return")
            colors[start:start+count] = cpu.mem_read(address, count*4)[::4]
        for index in colors:
            digest = ((digest ^ index) * 16777619) & 0xffffffff
        if beat in (1, 8, 16):
            print(beat, colors[171], colors[200], colors[224], colors[239])
    print(f"32 frames, digest {digest:08x}")


if __name__ == "__main__":
    main()
