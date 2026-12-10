"""Capture original station-strength conversion blocks, not full coverage passes.

Requires optional pefile and Unicorn. No calls execute or are substituted: stop
before the coverage call and inspect its native stack arguments. Output is private
reference evidence under ignored work/m1. The original executable is hash-pinned.
"""

import argparse
import hashlib
import json
from pathlib import Path
import struct

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE, UC_HOOK_MEM_WRITE
from unicorn.x86_const import (
    UC_X86_REG_EAX, UC_X86_REG_EBP, UC_X86_REG_EBX, UC_X86_REG_ECX, UC_X86_REG_EIP,
    UC_X86_REG_ESI, UC_X86_REG_ESP,
)

from probe_win32_dispatch import HASH, put
from cityfile import parse_city, rle_decode


STOP = 0x45b83a
FRAME, STACK, ACCOUNTS, ROW = 0x2008000, 0x2007000, 0x3000000, 0x3001000


def signed(value, bits):
    value &= (1 << bits) - 1
    return value - (1 << bits) if value & (1 << (bits - 1)) else value


def half(value):
    return value // 2 if value >= 0 else -((-value) // 2)


def capacity_inputs(pe, counts, rates):
    """Original account7/8/9 coefficients; stop before subsequent policy logic."""
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(0x400000, 0x200000)
    cpu.mem_write(0x400000, pe.get_memory_mapped_image())
    cpu.mem_map(0x2000000, 0x10000)
    cpu.mem_map(0x3000000, 0x2000)
    put(cpu, 0x4b30c8, ROW)
    put(cpu, 0x4b50cc, ACCOUNTS)
    for index, count in zip((0xd1, 0xd6, 0xd9), counts):
        put(cpu, ROW + index * 2, count, 2)
    for account, rate in zip((7, 8, 9), rates):
        put(cpu, ACCOUNTS + account * 112 + 100, rate)
    cpu.reg_write(UC_X86_REG_EBP, FRAME)
    cpu.reg_write(UC_X86_REG_ESP, STACK)
    executed = 0

    def instruction(machine, address, size, data):
        nonlocal executed
        executed += 1
        if not 0x459bcf <= address < 0x459c68:
            raise RuntimeError(f'capacity conversion escaped at {address:08X}')

    def written(machine, access, address, size, value, data):
        if not 0x2000000 <= address <= 0x2010000 - size:
            raise RuntimeError(f'unexpected capacity write {address:08X}/{size}')

    cpu.hook_add(UC_HOOK_CODE, instruction)
    cpu.hook_add(UC_HOOK_MEM_WRITE, written)
    cpu.emu_start(0x459bcf, 0x459c68, count=100)
    if cpu.reg_read(UC_X86_REG_EIP) != 0x459c68:
        raise RuntimeError('capacity conversion exceeded instruction bound')
    actual = [signed(cpu.reg_read(UC_X86_REG_EAX), 32),
              struct.unpack('<i', cpu.mem_read(FRAME - 0x20, 4))[0],
              struct.unpack('<i', cpu.mem_read(FRAME - 0x18, 4))[0]]
    expected = []
    for count, rate, footprint, factor in zip(counts, rates, (9, 9, 16), (25, 15, 50)):
        count = signed(count, 16)
        buildings = count // footprint if count >= 0 else -((-count) // footprint)
        product = signed(buildings * rate * factor, 32)
        expected.append(product // 100 if product >= 0 else -((-product) // 100))
    if actual != expected:
        raise AssertionError(f'native account7/8/9 coefficients: {actual} != {expected}')
    return {'counts_d1_d6_d9': list(counts), 'rates_7_8_9': list(rates),
            'effects_7_8_9': actual, 'entry': '00459BCF', 'stop': '00459C68',
            'instructions': executed}


def capture(pe, service, rate, modifier, powered, x=0, y=0):
    entry = 0x45b793 if service == 'police' else 0x45b7ec
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(0x400000, 0x200000)
    cpu.mem_write(0x400000, pe.get_memory_mapped_image())
    cpu.mem_map(0x2000000, 0x10000)
    cpu.mem_map(0x3000000, 0x2000)
    put(cpu, 0x4b50cc, ACCOUNTS)
    put(cpu, ACCOUNTS + (0x294 if service == 'police' else 0x304), rate)
    put(cpu, 0x4b2ddc, modifier, 2)
    put(cpu, 0x4b3710, ROW)
    put(cpu, ROW, 0x40 if powered else 0, 1)
    put(cpu, FRAME - 0x10, x, 2)
    put(cpu, FRAME - 0xc, 0)  # coarse coverage coordinates, not conversion inputs
    put(cpu, FRAME - 8, 0)
    for register, value in ((UC_X86_REG_EBP, FRAME), (UC_X86_REG_ESP, STACK),
                            (UC_X86_REG_ECX, 0), (UC_X86_REG_EBX, 0),
                            (UC_X86_REG_ESI, y & 0xffff)):
        cpu.reg_write(register, value)
    count = 0

    def instruction(machine, address, size, data):
        nonlocal count
        count += 1
        if not entry <= address < STOP:
            raise RuntimeError(f'conversion escaped at {address:08X}')

    def written(machine, access, address, size, value, data):
        if not 0x2000000 <= address <= 0x2010000 - size:
            raise RuntimeError(f'unexpected conversion write {address:08X}/{size}')

    cpu.hook_add(UC_HOOK_CODE, instruction)
    cpu.hook_add(UC_HOOK_MEM_WRITE, written)
    cpu.emu_start(entry, STOP, count=100)
    if cpu.reg_read(UC_X86_REG_EIP) != STOP:
        raise RuntimeError('conversion exceeded instruction bound')
    sp = cpu.reg_read(UC_X86_REG_ESP)
    if sp != STACK - 16:
        raise AssertionError('unexpected coverage argument stack')
    layer, coarse_x, coarse_y, argument = struct.unpack('<4I', cpu.mem_read(sp, 16))
    if (layer, coarse_x, coarse_y) != (
            0x4b2030 if service == 'police' else 0x4b3678, 0, 0):
        raise AssertionError('unexpected coverage target/coordinates')
    actual = signed(argument, 16)  # 0045BE68 consumes a signed16 fourth argument
    factor = signed(modifier, 16) + 5 if service == 'police' else 5
    expected = half(signed(factor * rate, 32))
    if not powered or not (0 <= x < 128 and 0 <= y < 128):
        expected = half(signed(expected, 16))
    expected = signed(expected, 16)
    if actual != expected:
        raise AssertionError(f'native {service} conversion: {actual} != {expected}')
    return {'service': service, 'rate': rate, 'police_modifier': modifier,
            'powered': powered, 'x': x, 'y': y, 'strength': actual,
            'entry': f'{entry:08X}', 'stop_before_call': f'{STOP:08X}',
            'instructions': count, 'argument_word': argument}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--exe', type=Path, required=True)
    parser.add_argument('--out', type=Path, required=True)
    parser.add_argument('--city', type=Path, help='optional loaded MISC funding inputs')
    args = parser.parse_args()
    root = Path('work/m1').resolve()
    out = args.out.resolve()
    if not out.is_relative_to(root):
        raise ValueError('reference output must stay under work/m1')
    if out == args.exe.resolve():
        raise ValueError('output cannot overwrite the executable')
    if args.city and (out == args.city.resolve() or (out.exists() and out.samefile(args.city))):
        raise ValueError('output cannot overwrite the input city')
    digest = hashlib.sha256(args.exe.read_bytes()).hexdigest()
    if digest != HASH:
        raise ValueError('expected pinned original Win95 simdemo.exe')
    pe = pefile.PE(str(args.exe))
    cases = []
    rates = (-2147483648, -1, 0, 1, 33, 50, 70, 100, 101, 2147483647)
    for service in ('police', 'fire'):
        modifiers = (-32768, -5, -4, 0, 32767) if service == 'police' else (0,)
        for modifier in modifiers:
            for rate in rates:
                for powered in (False, True):
                    first = capture(pe, service, rate, modifier, powered)
                    if first != capture(pe, service, rate, modifier, powered):
                        raise AssertionError('nondeterministic conversion replay')
                    cases.append(first)
        for x, y in ((-1, 0), (128, 0), (0, -1), (0, 128)):
            cases.append(capture(pe, service, 70, 0, True, x, y))
    # New-city selected rates originate in the signed16 default table. The
    # initializer sets the modifier to0; it is not executed by this block probe.
    for service, account in (('police', 5), ('fire', 6)):
        rate = struct.unpack('<h', pe.get_data(0xce598 + account * 2, 2))[0]
        for powered in (False, True):
            case = capture(pe, service, rate, 0, powered)
            case['input_kind'] = 'default-table-rate; initializer not executed'
            cases.append(case)
    city_hash = None
    if args.city:
        _, chunks = parse_city(args.city)
        chunk = next(chunk for chunk in chunks if chunk['id'] == 'MISC')
        data = args.city.read_bytes()
        city_hash = hashlib.sha256(data).hexdigest()
        start = chunk['offset'] + 8
        misc = rle_decode(data[start:start + chunk['size']])
        words = struct.unpack('>1200I', misc)
        for service, account in (('police', 5), ('fire', 6)):
            rate = signed(words[479 + account * 27 + 1], 32)
            modifier = signed(words[1039], 16)
            for powered in (False, True):
                case = capture(pe, service, rate, modifier, powered)
                case['input_kind'] = 'host-decoded saved MISC words; loader not executed'
                cases.append(case)
    capacities = []
    for counts in ((0, 0, 0), (8, 8, 15), (9, 9, 16), (18, 27, 32),
                   (-1, -9, -16), (-32768, 32767, 32767)):
        rate_cases = [(rate, rate, rate) for rate in (0, 33, 50, 100, -2147483648, 2147483647)]
        rate_cases += [(0, 33, 100), (100, 50, 1), (-2147483648, 2147483647, -1)]
        for rates in rate_cases:
            first = capacity_inputs(pe, counts, rates)
            if first != capacity_inputs(pe, counts, rates):
                raise AssertionError('nondeterministic capacity conversion replay')
            capacities.append(first)
    report = {'exe_sha256': digest, 'scope': 'bounded native conversion blocks',
              'callee_substitutions': [], 'full_coverage_executed': False,
              'city_sha256': city_hash,
              'instruction_bound': 100, 'cases': cases, 'capacity_inputs': capacities}
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text(json.dumps(report, indent=2) + '\n', encoding='utf-8')
    print(f'Verified {len(cases)} station and {len(capacities)} capacity conversions; no callees executed')


if __name__ == '__main__':
    main()
