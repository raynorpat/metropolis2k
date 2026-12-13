"""Run isolated 004505AB scans with the original random and tile helpers."""
import argparse
import hashlib
from pathlib import Path
import struct

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32
from unicorn.x86_const import UC_X86_REG_EIP, UC_X86_REG_ESP, UC_X86_REG_EAX

from probe_win32_dispatch import HASH, STACK, STOP, put, u32


def frame(pe, marker, seed, timer, responder, motion=False):
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    image = pe.get_memory_mapped_image()
    cpu.mem_map(0x400000, (len(image)+4095) & ~4095)
    cpu.mem_write(0x400000, bytes(image))
    cpu.mem_map(0x2000000, 0x100000)
    thread, things = 0x2001000, 0x2002000
    cpu.mem_write(0x47F4AB, b"\xb8" + struct.pack("<I", thread) + b"\xc3")
    # Window receiver, audio and presentation callbacks only.
    cpu.mem_write(0x477937, b"\xb8" + struct.pack("<I", 0x2003000) + b"\xc3")
    for addr, pop in [(0x41EA6F,4),(0x41EA98,8),(0x46F110,0),(0x42DCFB,0),
                      (0x42D6B3,8),(0x46ED37,0),(0x2004000,4)]:
        cpu.mem_write(addr, b"\xc2"+struct.pack("<H",pop))
    put(cpu, 0x4D7D48, 0x2004000)
    for n, table in enumerate([0x4B3200,0x4B50F0,0x4B3710,0x4B3540,
                               0x4B3A10,0x4B2B58,0x4B3678,0x4B2030]):
        for x in range(128 if n not in (3,6,7) else 64 if n == 3 else 32):
            put(cpu, table+4*x, 0x2010000+n*65536+x*256)
    put(cpu, 0x4B3034, things)
    put(cpu, 0x4B1FA8, timer, 2)
    put(cpu, 0x4D0540, 0, 2)
    put(cpu, thread+20, seed)
    put(cpu, 0x4B677C, 9, 2)
    centre = 0x2010000+64*256+64
    put(cpu, centre, marker, 1)
    put(cpu, centre+65536-256, 29, 1)
    if responder:
        put(cpu, things+12, responder, 1)
        put(cpu, centre-256, 202, 1)
    if motion:
        # Airplane 1 at (64,64) with a covered label. Fly north past an
        # occupied tile, preserving both the obstruction and destination label.
        cpu.mem_write(things+12, bytes([1,0,7,64,64,16,8,8,0,0,3,0]))
        cpu.mem_write(centre-2, bytes([9,252,202]))
        cpu.mem_write(STACK, struct.pack("<4I",STOP,1,1,0))
        cpu.reg_write(UC_X86_REG_ESP, STACK)
        cpu.emu_start(0x44398D, STOP, count=1000)
        if cpu.reg_read(UC_X86_REG_EIP) != STOP:
            raise RuntimeError("unexpected movement return")
        return list(cpu.mem_read(things+12,12)), list(cpu.mem_read(centre-2,3))
    put(cpu, STACK, STOP)
    cpu.reg_write(UC_X86_REG_ESP, STACK)
    cpu.emu_start(0x4505AB, STOP, count=3000000)
    if cpu.reg_read(UC_X86_REG_EIP) != STOP or cpu.reg_read(UC_X86_REG_ESP) != STACK+4:
        raise RuntimeError("unexpected scan return")
    tiles = cpu.mem_read(0x2010000, 32768)
    return (cpu.reg_read(UC_X86_REG_EAX), u32(cpu, thread+20), u32(cpu, 0x4B677C)&65535,
            [(i//256, i%256, t) for i,t in enumerate(tiles) if t])


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--exe", type=Path, required=True)
    data = parser.parse_args().exe.read_bytes()
    if hashlib.sha256(data).hexdigest() != HASH:
        raise ValueError("Expected the Win95 demo build")
    pe = pefile.PE(data=data, fast_load=True)
    print("motion",frame(pe,0,1,0,0,motion=True))
    for case in [(255,2415,0,0),(252,3,60,0),(254,1,0,0),(253,1,0,7),(251,3,0,0),(0,1,0,0)]:
        print(case, frame(pe,*case))
