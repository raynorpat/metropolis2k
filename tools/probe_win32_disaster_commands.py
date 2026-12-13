"""Measure the eight menu actions in the local demo. Requires pefile and Unicorn."""
import argparse
import hashlib
from pathlib import Path
import struct

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32
from unicorn.x86_const import UC_X86_REG_EIP, UC_X86_REG_ESP

from probe_win32_dispatch import HASH, STACK, STOP, put, u32, resolve


def measure(image):
    if hashlib.sha256(image).hexdigest() != HASH:
        raise ValueError("Expected the Win95 demo build")
    pe = pefile.PE(data=image, fast_load=True)
    base = pe.OPTIONAL_HEADER.ImageBase
    memory = pe.get_memory_mapped_image()
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(base, (len(memory) + 4095) & ~4095)
    cpu.mem_write(base, bytes(memory))
    cpu.mem_map(0x2000000, 0x10000)
    # Substitute only the CRT per-thread data pointer. Run the native
    # rand() arithmetic at 00479D15 and point writer at 00423A11.
    thread = 0x2001000
    cpu.mem_write(0x47F4AB, b"\xb8" + struct.pack("<I", thread) + b"\xc3")
    for command in [*range(32776, 32782), 32919, 32920]:
        record = memory.index(struct.pack("<4I", 0x111, 0, command, command))
        entry = resolve(pe, struct.unpack_from("<I", memory, record + 20)[0])
        put(cpu, 0x4B4058, 2)
        put(cpu, 0x4B405C, 3)
        put(cpu, 0x4B3658, 31)
        put(cpu, 0x4B365C, 29)
        put(cpu, 0x4B3020, 12, 2)
        put(cpu, 0x4B50D4, 255)
        put(cpu, thread + 20, 1)
        put(cpu, STACK, STOP)
        cpu.reg_write(UC_X86_REG_ESP, STACK)
        cpu.emu_start(entry, STOP, count=500)
        if cpu.reg_read(UC_X86_REG_EIP) != STOP or cpu.reg_read(UC_X86_REG_ESP) != STACK + 4:
            raise RuntimeError(f"Unexpected return from {entry:08X}")
        x, y = struct.unpack("<ii", cpu.mem_read(0x4B3658, 8))
        yield command, f"{entry:08X}", u32(cpu, 0x4B3020) & 65535, x, y, u32(cpu, thread + 20), u32(cpu, 0x4B50D4)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--exe", required=True, type=Path)
    print("command entry pending x y crt suppression")
    for row in measure(parser.parse_args().exe.read_bytes()):
        print(*row)
