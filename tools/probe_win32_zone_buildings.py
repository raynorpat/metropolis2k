"""Capture native zone-building class, base weight and pre-RNG census branches.

Optional pefile/Unicorn. The isolated weight block is not an eligibility claim;
the separate state branch records the actual pre-RNG counter effect. No callees
execute or are substituted. Original reference records stay under work/m1.
"""
import argparse
import hashlib
import json
from pathlib import Path
import struct

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EBP, UC_X86_REG_EDI, UC_X86_REG_EIP, UC_X86_REG_ESP

from probe_win32_dispatch import HASH, put

FRAME, STACK, COUNTS = 0x2008000, 0x2007000, 0x3000000
ENDPOINTS = {0x42a4f8: 0, 0x42a53a: 1, 0x42a5af: 2}


def capture(pe, tile, zone):
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(0x400000, 0x200000)
    cpu.mem_write(0x400000, pe.get_memory_mapped_image())
    cpu.mem_map(0x2000000, 0x10000)
    cpu.mem_map(COUNTS, 0x1000)
    put(cpu, 0x4b3028, COUNTS)
    put(cpu, FRAME - 8, zone, 2)
    cpu.reg_write(UC_X86_REG_EBP, FRAME)
    cpu.reg_write(UC_X86_REG_ESP, STACK)
    cpu.reg_write(UC_X86_REG_EDI, tile)
    active = (0x42a450, 0x42a463)
    stops = set()
    instructions = 0

    def instruction(machine, address, size, data):
        nonlocal instructions
        instructions += 1
        if address in stops:
            machine.emu_stop()
        elif not active[0] <= address < active[1]:
            raise RuntimeError(f'zone metadata block escaped at {address:08X}')

    def written(machine, access, address, size, value, data):
        if not ((0x2000000 <= address and address + size <= 0x2010000) or
                (COUNTS <= address and address + size <= COUNTS + 32)):
            raise RuntimeError(f'unexpected zone metadata write {address:08X}/{size}')

    cpu.hook_add(UC_HOOK_CODE, instruction)
    cpu.hook_add(UC_HOOK_MEM_WRITE, written)
    cpu.emu_start(*active, count=100)
    if cpu.reg_read(UC_X86_REG_EIP) != active[1]:
        raise RuntimeError('class lookup exceeded its instruction bound')
    growth_class = struct.unpack('<h', cpu.mem_read(FRAME - 4, 2))[0]

    # Execute the load/add block independently, before considering eligibility.
    # The later branch capture resets these counters and observes real gating.
    cpu.mem_write(COUNTS, bytes(32))
    active = (0x42a4df, 0x42a4f8)
    cpu.emu_start(*active, count=100)
    if cpu.reg_read(UC_X86_REG_EIP) != active[1]:
        raise RuntimeError('base-weight lookup exceeded its instruction bound')
    base_weight = cpu.reg_read(UC_X86_REG_EAX)
    if base_weight & 0x80000000:
        base_weight -= 0x100000000

    before = tuple(0xffffffff if index % 2 else 0x80000000 + index for index in range(8))
    cpu.mem_write(COUNTS, struct.pack('<8I', *before))
    active = (0x42a4cc, 0x42a5b0)
    stops = set(ENDPOINTS)
    cpu.emu_start(*active, count=100)
    endpoint = cpu.reg_read(UC_X86_REG_EIP)
    if endpoint not in ENDPOINTS or cpu.reg_read(UC_X86_REG_ESP) != STACK:
        raise RuntimeError('state branch did not reach a pre-RNG boundary')
    state = ENDPOINTS[endpoint]
    after = struct.unpack('<8I', cpu.mem_read(COUNTS, 32))
    delta = [(new - old) & 0xffffffff for old, new in zip(before, after)]
    expected = [0] * 8
    if state == 0:
        expected[zone] = base_weight & 0xffffffff
    elif state == 2:
        expected[7] = base_weight & 0xffffffff
    if delta != expected:
        raise AssertionError('native state branch counter effect differs from its base-weight block')
    return {'tile': tile, 'zone': zone, 'growth_class': growth_class, 'state': state,
            'base_scan_weight': base_weight, 'scan_delta': delta,
            'stop_before_rng': f'{endpoint:08X}', 'instructions': instructions}


def run(exe, out):
    exe, out = exe.resolve(), out.resolve()
    if not out.is_relative_to(Path('work/m1').resolve()):
        raise ValueError('native zone references must stay under work/m1')
    target = out / 'zone-buildings.json'
    if target.resolve() == exe or (target.exists() and target.samefile(exe)):
        raise ValueError('native reference cannot overwrite supplied executable')
    payload = exe.read_bytes()
    if hashlib.sha256(payload).hexdigest() != HASH:
        raise ValueError('unsupported original executable SHA-256')
    pe = pefile.PE(data=payload)
    cases, checksum = [], 2166136261
    for tile in range(0x70, 0xc6):
        for zone in range(1, 7):
            result = capture(pe, tile, zone)
            if result != capture(pe, tile, zone):
                raise AssertionError('repeated zone metadata reference differs')
            data = struct.pack('<hBh8I', result['growth_class'], result['state'],
                               result['base_scan_weight'], *result['scan_delta'])
            for byte in data:
                checksum = ((checksum ^ byte) * 16777619) & 0xffffffff
            cases.append(result)
    manifest = {'exe_sha256': HASH, 'substitutions': [], 'repeated_cases': len(cases),
                'scope': 'isolated class/weight loads and pre-RNG state/counter branch; no full tile pass',
                'output_fnv1a': f'{checksum:08X}', 'cases': cases}
    out.mkdir(parents=True, exist_ok=True)
    target.write_text(json.dumps(manifest, indent=2) + '\n', encoding='utf-8')
    print(json.dumps({key: value for key, value in manifest.items() if key != 'cases'}))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--exe', type=Path, required=True)
    parser.add_argument('--out', type=Path, required=True)
    args = parser.parse_args()
    run(args.exe, args.out)
