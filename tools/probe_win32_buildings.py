"""Capture the native building size/origin query without substituted code.

Optional pefile/Unicorn dependencies. Original references stay under work/m1.
Out-of-grid native reads are reported, never supplied as invented zero tiles.
"""
import argparse
from collections import Counter
import hashlib
import json
from pathlib import Path
import struct

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_ESP

from probe_win32_dispatch import HASH, put

ENTRY, END = 0x44c340, 0x44c664
STACK, STOP, ARGS, PLANE = 0x2008000, 0x200f000, 0x3000000, 0x3100000
ROWS = 0x4b2df0
SIZE_HASH = '2121b2e0b7a982f645d92ced57479da17ee69324317f7e6b18ba02c152545018'
CORNER_HASH = 'f8047e76ddbd5451d68d989b720bcccf95e8acee15962db4a783f7fa06620203'


def tables(pe):
    sizes = pe.get_data(0xd0548, 288)
    corners = pe.get_data(0xc3f08, 32)
    if hashlib.sha256(sizes).hexdigest() != SIZE_HASH or hashlib.sha256(corners).hexdigest() != CORNER_HASH:
        raise ValueError('native footprint table identity mismatch')
    return struct.unpack('<144h', sizes), struct.unpack('<16H', corners)


def cases(sizes):
    for rotation in range(4):
        for tile in range(256):
            yield dict(family='byte-ids', tile=tile, rotation=rotation, query=[64, 64],
                       origin=None, size=0, zone=0, layout='empty')
    representatives = {size: 0x70 + sizes.index(size) for size in (1, 2, 3, 4)}
    for size, tile in representatives.items():
        for rotation in range(4):
            for zone in range(16):
                for dx in range(size):
                    for dy in range(size):
                        yield dict(family='footprints', tile=tile, rotation=rotation,
                                   query=[60 + dx, 60 + dy], origin=[60, 60],
                                   size=size, zone=zone, layout='corners')
            for x, y in ((0, 0), (128 - size, 0), (0, 128 - size), (128 - size, 128 - size)):
                for dx in range(size):
                    for dy in range(size):
                        yield dict(family='edges', tile=tile, rotation=rotation,
                                   query=[x + dx, y + dy], origin=[x, y],
                                   size=size, zone=7, layout='corners')
            for layout in ('missing', 'repeated', 'all-bits'):
                for dx in range(size):
                    for dy in range(size):
                        yield dict(family='malformed', tile=tile, rotation=rotation,
                                   query=[60 + dx, 60 + dy], origin=[60, 60],
                                   size=size, zone=5, layout=layout)
    # Explicit parity and map-edge cases for the special transport branch.
    for tile in (0x49, 0x50, 0x61, 0x6b):
        for rotation in range(4):
            for x, y in ((0, 0), (1, 1), (126, 126), (127, 127), (62, 63), (63, 62)):
                yield dict(family='transport', tile=tile, rotation=rotation,
                           query=[x, y], origin=None, size=0, zone=0, layout='empty')


def fixture(case, corners):
    grid = bytearray(128 * 128)
    if case['origin'] is None:
        return grid
    x, y = case['origin']
    size = case['size']
    for dx in range(size):
        for dy in range(size):
            grid[(x + dx) * 128 + y + dy] = case['zone']
    marks = corners[case['rotation'] * 4:case['rotation'] * 4 + 4]
    positions = ((x, y), (x + size - 1, y),
                 (x + size - 1, y + size - 1), (x, y + size - 1))
    if size == 1 and case['layout'] == 'corners':
        grid[x * 128 + y] |= 0xf0
    else:
        for index, (cx, cy) in enumerate(positions):
            marker = marks[index]
            if case['layout'] == 'missing' and index == 0:
                marker = 0
            elif case['layout'] == 'repeated':
                marker = marks[0]
            elif case['layout'] == 'all-bits':
                marker = 0xf0
            grid[cx * 128 + cy] = case['zone'] | marker
    return grid


def capture(pe, case, corners):
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(0x400000, 0x200000)
    cpu.mem_write(0x400000, pe.get_memory_mapped_image())
    cpu.mem_map(0x2000000, 0x10000)
    cpu.mem_map(ARGS, 0x1000)
    # Separate logical rows by page-sized strides so bad y reads cannot become
    # plausible values from another row. Hooks also reject unused row padding.
    cpu.mem_map(PLANE - 0x1000, 130 * 0x1000)
    grid = fixture(case, corners)
    for row in range(128):
        put(cpu, ROWS + row * 4, PLANE + row * 0x1000)
        cpu.mem_write(PLANE + row * 0x1000, bytes(grid[row * 128:(row + 1) * 128]))
    put(cpu, 0x4b202c, case['rotation'], 2)
    put(cpu, ARGS, case['query'][0], 2)
    put(cpu, ARGS + 2, case['query'][1], 2)
    for index, value in enumerate((STOP, ARGS, ARGS + 2, case['tile'])):
        put(cpu, STACK + index * 4, value)
    cpu.reg_write(UC_X86_REG_ESP, STACK)
    instructions = 0
    unsafe = None

    def instruction(machine, address, size, data):
        nonlocal instructions
        instructions += 1
        if not ENTRY <= address < END:
            raise RuntimeError(f'footprint query escaped at {address:08X}')

    def read(machine, access, address, size, value, data):
        nonlocal unsafe
        if ROWS - 4 <= address < ROWS + 128 * 4 + 4:
            if not (ROWS <= address and address + size <= ROWS + 128 * 4):
                unsafe = {'kind': 'row-index', 'instruction': f'{machine.reg_read(UC_X86_REG_EIP):08X}'}
        if PLANE - 0x1000 <= address < PLANE + 129 * 0x1000:
            offset = address - PLANE
            if not (0 <= offset < 128 * 0x1000 and offset % 0x1000 + size <= 128):
                unsafe = {'kind': 'column-index', 'instruction': f'{machine.reg_read(UC_X86_REG_EIP):08X}'}
        if unsafe:
            machine.emu_stop()

    def written(machine, access, address, size, value, data):
        if not ((ARGS <= address and address + size <= ARGS + 4) or
                (0x2000000 <= address and address + size <= 0x2010000)):
            raise RuntimeError(f'unexpected footprint write {address:08X}/{size}')

    cpu.hook_add(UC_HOOK_CODE, instruction)
    cpu.hook_add(UC_HOOK_MEM_READ, read)
    cpu.hook_add(UC_HOOK_MEM_WRITE, written)
    cpu.emu_start(ENTRY, STOP, count=1000)
    if unsafe:
        if case['family'] not in ('edges', 'malformed'):
            raise AssertionError(f'unexpected unsafe read in controlled case: {case}')
        return {'status': 'unsafe-native-read', 'fault': unsafe, 'instructions': instructions}
    if cpu.reg_read(UC_X86_REG_EIP) != STOP or cpu.reg_read(UC_X86_REG_ESP) != STACK + 4:
        raise RuntimeError('footprint query did not return within its instruction/stack bound')
    result = {'status': 'returned', 'size': cpu.reg_read(UC_X86_REG_EAX) & 0xffff,
              'origin': list(struct.unpack('<2h', cpu.mem_read(ARGS, 4))), 'instructions': instructions}
    if case['family'] == 'footprints':
        expected = [case['origin'][0], case['origin'][1] + case['size'] - 1]
        if result['size'] != case['size'] or result['origin'] != expected:
            raise AssertionError(f'controlled footprint normalization differs: {case} -> {result}')
    return result


def run(exe, out):
    exe, out = exe.resolve(), out.resolve()
    if not out.is_relative_to(Path('work/m1').resolve()):
        raise ValueError('native footprint references must stay under work/m1')
    target = out / 'footprints.json'
    if target.resolve() == exe or (target.exists() and target.samefile(exe)):
        raise ValueError('native reference cannot overwrite supplied executable')
    payload = exe.read_bytes()
    if hashlib.sha256(payload).hexdigest() != HASH:
        raise ValueError('unsupported original executable SHA-256')
    pe = pefile.PE(data=payload)
    sizes, corners = tables(pe)
    results, counts = [], Counter()
    for case in cases(sizes):
        try:
            result = capture(pe, case, corners)
            repeated = capture(pe, case, corners)
        except Exception as error:
            raise RuntimeError(f'native footprint case failed: {case}') from error
        if result != repeated:
            raise AssertionError('repeated native footprint output differs')
        counts[case['family'] + '/' + result['status']] += 1
        results.append({'input': case, 'output': result})
    manifest = {'exe_sha256': HASH, 'entry': f'{ENTRY:08X}', 'return_sentinel': f'{STOP:08X}',
                'substitutions': [], 'size_table_sha256': SIZE_HASH,
                'corner_table_sha256': CORNER_HASH, 'repeated_cases': len(results),
                'counts': dict(counts), 'cases': results}
    out.mkdir(parents=True, exist_ok=True)
    target.write_text(json.dumps(manifest, indent=2) + '\n', encoding='utf-8')
    print(json.dumps({key: value for key, value in manifest.items() if key != 'cases'}))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--exe', type=Path, required=True)
    parser.add_argument('--out', type=Path, required=True)
    args = parser.parse_args()
    run(args.exe, args.out)
