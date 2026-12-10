"""Print original x86 random vectors; optional pefile + unicorn dependencies.

Usage: python tools/probe_win32_random.py --exe work/win95/simdemo.exe
Only the three integer random routines run in emulated memory. The CRT TLS
accessor returns a scratch pointer. No original assets are written or executed
as host programs; the supplied binary is checked against the known demo hash.
"""

import argparse
import hashlib
from pathlib import Path
import struct

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_ESP


def main(exe: Path) -> None:
    payload = exe.read_bytes()
    expected = "4aa2e3a2c11cea2ceb0a2475042623bdcddbbc631d4fc874bf51fadb4fd58ff0"
    if hashlib.sha256(payload).hexdigest() != expected:
        raise ValueError("expected the original Win95 simdemo.exe SHA-256")
    pe = pefile.PE(data=payload)
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(0x400000, 0x200000)
    cpu.mem_write(0x400000, pe.get_memory_mapped_image())
    cpu.mem_map(0x2000000, 0x10000)
    stop, stack, tls = 0x200f000, 0x2008000, 0x2001000

    def tls_accessor(machine, address, size, user_data):
        if address == 0x47f4ab:
            pointer = machine.reg_read(UC_X86_REG_ESP)
            target = struct.unpack("<I", machine.mem_read(pointer, 4))[0]
            machine.reg_write(UC_X86_REG_EAX, tls)
            machine.reg_write(UC_X86_REG_ESP, pointer + 4)
            machine.reg_write(UC_X86_REG_EIP, target)

    cpu.hook_add(UC_HOOK_CODE, tls_accessor)

    def call(address, bound=32767):
        cpu.mem_write(stack, struct.pack("<II", stop, bound))
        cpu.reg_write(UC_X86_REG_ESP, stack)
        cpu.emu_start(address, stop, count=1000)
        if cpu.reg_read(UC_X86_REG_EIP) != stop:
            raise RuntimeError("original random routine exceeded instruction bound")
        return cpu.reg_read(UC_X86_REG_EAX) & 0xffff

    for name, address, state, seeds in (
        ("game", 0x46f4dd, 0x4b6780, (1, 0xffffffff, 0x80000000)),
        ("crt", 0x479d15, tls + 20, (1, 0xffffffff)),
        ("feedback", 0x46f51f, 0x4b677c, (1, 0x8000, 0xffff, 0)),
    ):
        for seed in seeds:
            cpu.mem_write(state, struct.pack("<I", seed))
            print(name, hex(seed), [call(address) for _ in range(8)])

    # Newspaper startup passes the signed low16 tick result to CRT srand.
    # Execute only the original MOV/MOVSX/PUSH block, stopping before srand.
    for tick in (0, 0x7fff, 0x8000, 0xffff, 0x12345678, 0xffffffff):
        cpu.reg_write(UC_X86_REG_ESP, stack)
        cpu.reg_write(UC_X86_REG_EAX, tick)
        cpu.emu_start(0x4699cb, 0x4699d9, count=10)
        if cpu.reg_read(UC_X86_REG_EIP) != 0x4699d9:
            raise RuntimeError('newspaper seed block exceeded instruction bound')
        pointer = cpu.reg_read(UC_X86_REG_ESP)
        actual = struct.unpack('<I', cpu.mem_read(pointer, 4))[0]
        expected = struct.unpack('<h', struct.pack('<H', tick & 0xffff))[0] & 0xffffffff
        if actual != expected:
            raise AssertionError('native newspaper signed16 seed conversion mismatch')
    print('Verified six native newspaper tick-to-signed16 seed boundary inputs')


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--exe", type=Path, required=True)
    main(parser.parse_args().exe)
