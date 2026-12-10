"""Capture native per-tile plant contributions and real CRT random draws.

Only the CRT TLS accessor returns a supplied scratch pointer. Stop before tile
marking/network traversal; trap a zero divisor before IDIV. No capacity outputs
or random draws are substituted. Private reference output stays under work/m1.
"""
import argparse
import hashlib
import json
from pathlib import Path
import struct

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EBP, UC_X86_REG_EBX, UC_X86_REG_ECX, UC_X86_REG_EDI, UC_X86_REG_EIP, UC_X86_REG_ESI, UC_X86_REG_ESP

from probe_win32_dispatch import HASH, put

ENTRY, STOP = 0x45833a, 0x4583f2
STACK, FRAME, TLS = 0x2007000, 0x2008000, 0x2001000
SEEDS = (1, 0, 0xffffffff, 0x80000000, 0xa170f641, 0xf01bf641)


def cases():
    for tile in range(256):
        yield tile, 0x1234, 6, 15, 1
    for altitude in (0, 1, 15, 31, 0xffe0, 0xffff):
        for weather_b in (*range(0, 256, 8), 7, 255):
            for seed in SEEDS:
                yield 0xc8, altitude, weather_b, 15, seed
    for weather_c in range(256):
        for seed in SEEDS:
            yield 0xcc, 0xffff, 255, weather_c, seed


def capture(pe, tile, altitude, weather_b, weather_c, seed):
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(0x400000, 0x200000)
    cpu.mem_write(0x400000, pe.get_memory_mapped_image())
    cpu.mem_map(0x2000000, 0x10000)
    cpu.mem_map(0x3000000, 0x1000)
    put(cpu, 0x4b3a10, 0x3000000)
    put(cpu, 0x3000000, altitude, 2)
    put(cpu, 0x4b3a0c, weather_b, 1)
    put(cpu, 0x4b3fd4, weather_c, 1)
    put(cpu, TLS + 20, seed)
    for register, value in ((UC_X86_REG_EAX, tile), (UC_X86_REG_EBX, 0),
                            (UC_X86_REG_EDI, 0), (UC_X86_REG_ESI, 0),
                            (UC_X86_REG_EBP, FRAME), (UC_X86_REG_ESP, STACK)):
        cpu.reg_write(register, value)
    instructions, draws, draw = 0, 0, None
    recognized, invalid = False, False

    def instruction(machine, address, size, data):
        nonlocal instructions, draws, draw, recognized, invalid
        instructions += 1
        if address == 0x47f4ab:
            sp = machine.reg_read(UC_X86_REG_ESP)
            target = struct.unpack('<I', machine.mem_read(sp, 4))[0]
            machine.reg_write(UC_X86_REG_EAX, TLS)
            machine.reg_write(UC_X86_REG_ESP, sp + 4)
            machine.reg_write(UC_X86_REG_EIP, target)
            return
        if address == 0x479d15:
            draws += 1
        if address in (0x458369, 0x4583ad):
            draw = machine.reg_read(UC_X86_REG_EAX) & 0xffff
        if address in (0x45835c, 0x458364, 0x458394, 0x458399, 0x45839e,
                       0x4583a3, 0x4583ce, 0x4583d6, 0x4583de):
            recognized = True
        if address == 0x4583c6 and machine.reg_read(UC_X86_REG_ECX) == 0:
            invalid = True
            machine.emu_stop()
        elif not (ENTRY <= address < STOP or 0x479d15 <= address <= 0x479d36):
            raise RuntimeError(f'plant contribution escaped at {address:08X}')

    def written(machine, access, address, size, value, data):
        if not (0x2006000 <= address <= 0x2009000 - size or TLS + 20 <= address <= TLS + 24 - size):
            raise RuntimeError(f'unexpected plant contribution write {address:08X}/{size}')

    cpu.hook_add(UC_HOOK_CODE, instruction)
    cpu.hook_add(UC_HOOK_MEM_WRITE, written)
    cpu.emu_start(ENTRY, STOP, count=150)
    if cpu.reg_read(UC_X86_REG_EIP) != (0x4583c6 if invalid else STOP):
        raise RuntimeError('plant conversion exceeded its instruction bound')
    if cpu.reg_read(UC_X86_REG_ESP) != STACK:
        raise AssertionError('plant conversion changed stack balance')
    expected_draws = int(tile in (0xc8, 0xcc))
    expected_seed = (seed * 214013 + 2531011) & 0xffffffff if expected_draws else seed
    expected_draw = (expected_seed >> 16) & 0x7fff if expected_draws else None
    actual_seed = struct.unpack('<I', cpu.mem_read(TLS + 20, 4))[0]
    if (draws, actual_seed, draw) != (expected_draws, expected_seed, expected_draw):
        raise AssertionError('native plant draw/state mismatch')
    status = 'invalid-weather' if invalid else 'ready' if recognized else 'not-plant'
    return {'tile': tile, 'altitude': altitude, 'weather_b': weather_b, 'weather_c': weather_c,
            'seed': seed, 'seed_after': actual_seed, 'draw': draw, 'draws': draws,
            'status': status, 'units': cpu.reg_read(UC_X86_REG_EBX) if status == 'ready' else None,
            'instructions': instructions}


def run(exe, out):
    exe, out = exe.resolve(), out.resolve()
    if not out.is_relative_to(Path('work/m1').resolve()):
        raise ValueError('native plant references must stay under work/m1')
    target = out / 'plant-power.json'
    if target.resolve() == exe or (target.exists() and target.samefile(exe)):
        raise ValueError('native reference cannot overwrite supplied executable')
    payload = exe.read_bytes()
    if hashlib.sha256(payload).hexdigest() != HASH:
        raise ValueError('unsupported original executable SHA-256')
    pe = pefile.PE(data=payload)
    results, checksum = [], 2166136261
    for case in cases():
        result = capture(pe, *case)
        if result != capture(pe, *case):
            raise AssertionError('repeated plant contribution differs')
        raw = bytes([{'not-plant': 0, 'invalid-weather': 2, 'ready': 3}[result['status']]])
        if result['status'] == 'ready':
            raw += struct.pack('<i', result['units'])
        for byte in raw:
            checksum = ((checksum ^ byte) * 16777619) & 0xffffffff
        results.append(result)
    report = {'exe_sha256': HASH, 'entry': f'{ENTRY:08X}', 'stop': f'{STOP:08X}',
              'substitutions': ['0047F4AB returns scratch CRT TLS pointer'],
              'scope': 'base contribution before tile marking, network/policy totals; zero divisor trapped before IDIV',
              'repeated_cases': len(results), 'output_fnv1a': f'{checksum:08X}', 'cases': results}
    out.mkdir(parents=True, exist_ok=True)
    target.write_text(json.dumps(report, indent=2) + '\n', encoding='utf-8')
    print(json.dumps({key: value for key, value in report.items() if key != 'cases'}))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--exe', type=Path, required=True)
    parser.add_argument('--out', type=Path, required=True)
    args = parser.parse_args()
    run(args.exe, args.out)
