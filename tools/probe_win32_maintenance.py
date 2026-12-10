"""Native maintenance funding predicates after tile/feedback eligibility.

Executes original CRT rand; only its TLS accessor is replaced with a scratch
pointer. Stops before mutations/additional draws. This is not a tile-scan oracle.
Optional dependencies: pefile, Unicorn. Private output stays under work/m1.
"""
import argparse
import hashlib
import json
from pathlib import Path
import struct

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE, UC_HOOK_MEM_WRITE
from unicorn.x86_const import (
    UC_X86_REG_EAX, UC_X86_REG_EBP, UC_X86_REG_EBX, UC_X86_REG_EIP,
    UC_X86_REG_ESI, UC_X86_REG_ESP,
)
from probe_win32_dispatch import HASH, put

GATES = {10: (0x42a143, 0x42a17b), 11: (0x429f37, 0x429f83),
         12: (0x42a0cd, 0x42a10e), 13: (0x42a135, 0x42a17b),
         14: (0x42ac1b, 0x42ac4b), 15: (0x429ec4, 0x429efc)}
KEEP, STACK, FRAME, TLS, ACCOUNTS = 0x42ac67, 0x2007000, 0x2008000, 0x2001000, 0x3000000


def capture(pe, account, rate, seed, weather=0, x=0, y=0):
    entry, decline = GATES[account]
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(0x400000, 0x200000)
    cpu.mem_write(0x400000, pe.get_memory_mapped_image())
    cpu.mem_map(0x2000000, 0x10000)
    cpu.mem_map(ACCOUNTS, 0x1000)
    put(cpu, 0x4b50cc, ACCOUNTS)
    put(cpu, ACCOUNTS + account * 112 + 100, rate)
    put(cpu, 0x4b3a0c, weather, 1)
    put(cpu, TLS + 20, seed)
    for register, value in ((UC_X86_REG_ESP, STACK), (UC_X86_REG_EBP, FRAME),
                            (UC_X86_REG_EBX, x & 0xffff), (UC_X86_REG_ESI, y & 0xffff)):
        cpu.reg_write(register, value)
    draws, instructions, preserved = 0, 0, None

    def instruction(machine, address, size, data):
        nonlocal draws, instructions, preserved
        instructions += 1
        if address in (KEEP, decline):
            preserved = address == KEEP
            machine.emu_stop()
            return
        if address == 0x47f4ab:
            pointer = machine.reg_read(UC_X86_REG_ESP)
            target = struct.unpack('<I', machine.mem_read(pointer, 4))[0]
            machine.reg_write(UC_X86_REG_EAX, TLS)
            machine.reg_write(UC_X86_REG_ESP, pointer + 4)
            machine.reg_write(UC_X86_REG_EIP, target)
            return
        if address == 0x479d15:
            draws += 1
        if not (entry <= address < decline or 0x479d15 <= address <= 0x479d36):
            raise RuntimeError(f'funding predicate escaped at {address:08X}')

    def written(machine, access, address, size, value, data):
        if not (0x2006000 <= address <= 0x2009000 - size or
                TLS + 20 <= address <= TLS + 24 - size):
            raise RuntimeError(f'unexpected predicate write {address:08X}/{size}')

    cpu.hook_add(UC_HOOK_CODE, instruction)
    cpu.hook_add(UC_HOOK_MEM_WRITE, written)
    cpu.emu_start(entry, 0x200f000, count=100)
    if preserved is None:
        raise RuntimeError('predicate exceeded instruction bound')
    selected = rate & 0xffff
    if selected & 0x8000:
        selected -= 0x10000
    needs_draw = selected != 100 and not (account == 11 and (x & 1 or y & 1))
    next_seed = (seed * 214013 + 2531011) & 0xffffffff if needs_draw else seed
    draw = (next_seed >> 16) & 0x7fff if needs_draw else None
    expected = not needs_draw or (
        draw % (50 if account == 12 else 100) + (weather & 255 if account == 12 else 0) < selected)
    actual_seed = struct.unpack('<I', cpu.mem_read(TLS + 20, 4))[0]
    if (preserved, draws, actual_seed) != (expected, int(needs_draw), next_seed):
        raise AssertionError('native maintenance decision/draw/state mismatch')
    return {'account': account, 'rate_word': rate, 'selected_signed16': selected,
            'seed_before': seed, 'seed_after': actual_seed, 'crt_draw': draw,
            'draws': draws, 'preserved': preserved, 'weather_byte': weather & 255,
            'x': x, 'y': y, 'entry': f'{entry:08X}', 'instructions': instructions}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--exe', type=Path, required=True)
    parser.add_argument('--out', type=Path, required=True)
    args = parser.parse_args()
    out = args.out.resolve()
    if not out.is_relative_to(Path('work/m1').resolve()):
        raise ValueError('output must stay under work/m1')
    if out == args.exe.resolve() or (out.exists() and out.samefile(args.exe)):
        raise ValueError('output cannot overwrite the executable')
    if hashlib.sha256(args.exe.read_bytes()).hexdigest() != HASH:
        raise ValueError('expected pinned original Win95 executable')
    pe = pefile.PE(str(args.exe))
    cases = []
    for account in GATES:
        conditions = [(0, 0, 0)]
        if account == 11:
            conditions += [(0, 1, 0), (0, 0, 1), (0, 1, 1)]
        if account == 12:
            conditions += [(25, 0, 0), (255, 0, 0)]
        for weather, x, y in conditions:
            for rate in (0, 1, 33, 41, 50, 66, 99, 100, 101, 0x8000, 0x7fff, 0x10000, 0x12340064):
                # Final seeds produce native CRT draws0,99,100, distinguishing
                # optional zero values and the %50/%100 boundary behavior.
                for seed in (1, 0x7fffffff, 0x80000000, 0xffffffff,
                             0xa170f641, 0xb54ff641, 0xe6a4f641):
                    first = capture(pe, account, rate, seed, weather, x, y)
                    if first != capture(pe, account, rate, seed, weather, x, y):
                        raise AssertionError('nondeterministic predicate replay')
                    cases.append(first)
    report = {'exe_sha256': HASH, 'scope': 'native funding predicate after eligibility/feedback gate',
              'substitutions': ['0047F4AB returns scratch CRT TLS pointer'],
              'instruction_bound': 100, 'full_scan_executed': False, 'cases': cases}
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text(json.dumps(report, indent=2) + '\n', encoding='utf-8')
    print(f'Verified {len(cases)} native maintenance predicates, CRT counts and states twice')


if __name__ == '__main__':
    main()
