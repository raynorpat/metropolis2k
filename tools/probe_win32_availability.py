"""Capture native availability state before its first UI call; no substitutions.

Optional pefile/Unicorn dependencies. Outputs contain original table data and
must stay under ignored work/m1. No RNG or UI code executes.
"""
import argparse
import hashlib
import json
from pathlib import Path
import struct

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EIP, UC_X86_REG_ESP

from probe_win32_dispatch import HASH, put

ENTRY, STOP, STACK = 0x45a5e2, 0x45a6ce, 0x2008000


def cases():
    # All blocked, all available, then one available index at a time. Vary the
    # policy gate, every byte-valued special state and the skipped mask's bits.
    yield [1950] * 17, 0, 0, 0x12345678
    for policy in (0, 0x20000):
        for special in range(256):
            yield [0] * 17, policy, special, 0xffff8000 | special
    for index in range(17):
        years = [-1] * 17
        years[index] = 0
        yield years, 0, 0, 0x80000000 | index


def capture(pe, years, policies, special, skipped):
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(0x400000, 0x200000)
    cpu.mem_write(0x400000, pe.get_memory_mapped_image())
    cpu.mem_map(0x2000000, 0x10000)
    cpu.reg_write(UC_X86_REG_ESP, STACK)
    # Poison previous outputs: the routine must reset all except the skipped slot.
    cpu.mem_write(0x4d18a0, b'\xa5' * 72)
    put(cpu, 0x4d18b4, skipped)
    put(cpu, 0x4b672c, 0x5a5a, 2)
    put(cpu, 0x4d1d18, 0x5a5a, 2)
    cpu.mem_write(0x4b4030, struct.pack('<17h', *years))
    put(cpu, 0x4b3640, policies)
    put(cpu, 0x4b50e4, special, 1)
    instructions = 0

    def instruction(machine, address, size, data):
        nonlocal instructions
        instructions += 1
        if not ENTRY <= address < STOP:
            raise RuntimeError(f'availability escaped at {address:08X}')

    def written(machine, access, address, size, value, data):
        allowed = ((0x4d18a0, 72), (0x4b672c, 2), (0x4d1d18, 2),
                   (0x2000000, 0x10000))
        if not any(start <= address and address + size <= start + length
                   for start, length in allowed):
            raise RuntimeError(f'unexpected availability write {address:08X}/{size}')

    cpu.hook_add(UC_HOOK_CODE, instruction)
    cpu.hook_add(UC_HOOK_MEM_WRITE, written)
    cpu.emu_start(ENTRY, STOP, count=2000)
    if cpu.reg_read(UC_X86_REG_EIP) != STOP:
        raise RuntimeError('availability exceeded instruction bound')
    if cpu.reg_read(UC_X86_REG_ESP) != STACK - 16:
        raise AssertionError('unexpected native stack at pre-UI boundary')
    if bytes(cpu.mem_read(0x4b4030, 34)) != struct.pack('<17h', *years):
        raise AssertionError('availability changed its saved years')
    masks = list(struct.unpack('<18I', cpu.mem_read(0x4d18a0, 72)))
    power = struct.unpack('<H', cpu.mem_read(0x4d1d18, 2))[0]
    rewards = struct.unpack('<h', cpu.mem_read(0x4b672c, 2))[0]
    if masks[5] != skipped:
        raise AssertionError('native skipped mask was overwritten')
    return {'years': years, 'policies': policies, 'special': special,
            'skipped_mask': skipped, 'masks': masks, 'additional_mask': power,
            'unlocked_group_count': rewards, 'instructions': instructions}


def run(exe, out):
    root = Path('work/m1').resolve()
    out = out.resolve()
    if not out.is_relative_to(root):
        raise ValueError('original reference output must stay under work/m1')
    payload = exe.read_bytes()
    if hashlib.sha256(payload).hexdigest() != HASH:
        raise ValueError('unsupported original executable SHA-256')
    pe = pefile.PE(data=payload)
    results = []
    checksum = 2166136261
    for case in cases():
        result = capture(pe, *case)
        if result != capture(pe, *case):
            raise AssertionError('repeated native availability output differs')
        for byte in struct.pack('<18IHh', *result['masks'], result['additional_mask'],
                                result['unlocked_group_count']):
            checksum = ((checksum ^ byte) * 16777619) & 0xffffffff
        results.append(result)
    manifest = {'exe_sha256': HASH, 'entry': f'{ENTRY:08X}',
                'stop_before_ui': f'{STOP:08X}', 'substitutions': [],
                'repeated_cases': len(results), 'output_fnv1a': f'{checksum:08X}',
                'cases': results}
    out.mkdir(parents=True, exist_ok=True)
    (out / 'availability.json').write_text(json.dumps(manifest, indent=2) + '\n',
                                           encoding='utf-8')
    print(json.dumps({key: value for key, value in manifest.items() if key != 'cases'}))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--exe', type=Path, required=True)
    parser.add_argument('--out', type=Path, required=True)
    args = parser.parse_args()
    run(args.exe, args.out)
