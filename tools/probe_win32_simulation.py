"""Bounded original integer-pass captures; optional pefile and Unicorn.

Initial slice: actual XTRF decay, with no callee substitutions. Phase-boundary
captures use the structural dispatcher probe and are labelled separately.
This does not yet capture full original post-load state.
"""

import argparse
import hashlib
import json
from pathlib import Path

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EIP, UC_X86_REG_ESP

from cityfile import parse_city, rle_decode
from probe_win32_dispatch import HASH, machine, put, step

ENTRY, END = 0x449dd0, 0x449e1a
STACK, STOP, TRAFFIC = 0x2008000, 0x200f000, 0x3001000


def digest(data):
    return hashlib.sha256(data).hexdigest()


def decay(pe, source):
    if len(source) != 4096:
        raise ValueError('XTRF must contain 4096 bytes')
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(0x400000, 0x200000)
    cpu.mem_write(0x400000, pe.get_memory_mapped_image())
    cpu.mem_map(0x2000000, 0x10000)
    cpu.mem_map(0x3000000, 0x3000)
    cpu.mem_write(TRAFFIC, source)
    for row in range(64):
        put(cpu, 0x4b3540 + 4 * row, TRAFFIC + 64 * row)
    put(cpu, 0x4b52f4, 0xdeadbeef)  # must be reset by native pass
    rng_addresses = (0x4b6780, 0x4b677c)
    seeds = (0x12345678, 0x87654321)
    for address, value in zip(rng_addresses, seeds):
        put(cpu, address, value)
    instructions = 0

    def instruction(machine, address, size, data):
        nonlocal instructions
        instructions += 1
        if not ENTRY <= address < END:
            raise RuntimeError(f'pass escaped to {address:08X}')

    def written(machine, access, address, size, value, data):
        allowed = ((TRAFFIC, TRAFFIC + 4096), (0x4b52f4, 0x4b52f8),
                   (0x2000000, 0x2010000))
        if not any(start <= address and address + size <= end for start, end in allowed):
            raise RuntimeError(f'unexpected pass write {address:08X}/{size}')

    put(cpu, STACK, STOP)
    cpu.reg_write(UC_X86_REG_ESP, STACK)
    cpu.hook_add(UC_HOOK_CODE, instruction)
    cpu.hook_add(UC_HOOK_MEM_WRITE, written)
    cpu.emu_start(ENTRY, STOP, count=300000)
    if cpu.reg_read(UC_X86_REG_EIP) != STOP:
        raise RuntimeError('native pass exceeded instruction bound')
    actual = bytes(cpu.mem_read(TRAFFIC, 4096))
    total = int.from_bytes(cpu.mem_read(0x4b52f4, 4), 'little')
    # Independent integer specification: remove floor(one quarter) from each
    # unsigned byte; sum all remaining values. Includes every possible byte.
    expected = bytes(value - value // 4 for value in source)
    if actual != expected or total != sum(expected):
        raise AssertionError('native XTRF decay differs from integer specification')
    rng_after = tuple(int.from_bytes(cpu.mem_read(address, 4), 'little') for address in rng_addresses)
    if rng_after != seeds:
        raise AssertionError('integer pass unexpectedly changed random states')
    return {'entry': f'{ENTRY:08X}', 'input_sha256': digest(source),
            'output_sha256': digest(actual), 'total': total,
            'minimum': min(actual), 'maximum': max(actual),
            'instructions': instructions, 'instruction_bound': 300000,
            'rng_before': list(seeds), 'rng_after': list(rng_after),
            'callee_substitutions': [], 'verified_bytes': 4096}


def main(exe, city, out):
    binary = exe.read_bytes()
    if digest(binary) != HASH:
        raise ValueError('expected original Win95 simdemo.exe SHA-256')
    pe = pefile.PE(data=binary)
    _, chunks = parse_city(city)
    traffic_chunks = [chunk for chunk in chunks if chunk['id'] == 'XTRF']
    if len(traffic_chunks) != 1:
        raise ValueError('city must contain exactly one XTRF chunk')
    traffic_chunk = traffic_chunks[0]
    offset = traffic_chunk['offset'] + 8
    traffic = rle_decode(city.read_bytes()[offset:offset + traffic_chunk['size']])
    cases = {'all-byte-values': bytes(range(256)) * 16, 'demo-XTRF': traffic}
    captures = {}
    for label, source in cases.items():
        first, second = decay(pe, source), decay(pe, source)
        if first != second:
            raise AssertionError('identical input did not reproduce capture')
        captures[label] = first
    boundaries = {}
    for label, before in (('ordinary', 9618), ('month', 9624), ('year', 9899)):
        first = step(machine(pe, before), pe)
        second = step(machine(pe, before), pe)
        if first != second:
            raise AssertionError('structural boundary capture not reproducible')
        after = before + 1
        expected_calendar = (after, after // 25 % 12, ((after // 25 % 12 + 1) % 12) // 3,
                             after // 300)
        if tuple(first[key] for key in ('after', 'month', 'season', 'elapsed_years')) != expected_calendar:
            raise AssertionError('native dispatcher calendar boundary mismatch')
        wanted = ['00449DD0'] if label == 'ordinary' else ['004091CB', '00463EEC']
        if [call['target'] for call in first['calls']] != wanted:
            raise AssertionError('unexpected structural boundary call sequence')
        boundaries[label] = first
    result = {'format': 'm1-original-reference-v1', 'binary_sha256': HASH,
              'city_sha256': digest(city.read_bytes()),
              'scope': 'native XTRF integer pass; separate structural dispatcher boundaries with ALL callees stubbed; no full post-load capture',
              'adapters': ['host city decoder supplies XTRF bytes', 'synthetic row-pointer and stack allocation'],
              'integer_passes': captures, 'structural_boundaries': boundaries,
              'unexecuted': ['full loader/reset', 'all other simulation callees', 'modal UI and decisions', 'CRT TLS/RNG routine']}
    out.mkdir(parents=True, exist_ok=True)
    (out / 'reference.json').write_text(json.dumps(result, indent=2) + '\n', encoding='utf-8')
    print(f'Verified two native XTRF inputs twice and three structural boundaries twice; wrote {out}')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--exe', type=Path, required=True)
    parser.add_argument('--city', type=Path, required=True)
    parser.add_argument('--out', type=Path, required=True)
    arguments = parser.parse_args()
    main(arguments.exe, arguments.city, arguments.out)
