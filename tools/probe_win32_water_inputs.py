"""Capture native eligible-tile water supply/demand/storage effects.

Execute00455478..004556D0, after traversal eligibility and before visited marking.
No calls execute or are substituted. The tank's native flag clear is observed.
Private references stay under work/m1. Optional pefile/Unicorn dependencies.
"""
import argparse
import hashlib
import json
from pathlib import Path
import struct

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE, UC_HOOK_MEM_READ, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EBP, UC_X86_REG_EIP, UC_X86_REG_ESI, UC_X86_REG_ESP

from probe_win32_dispatch import HASH, put

ENTRY, STOP = 0x455478, 0x4556d0
FRAME, STACK, PLANE, TILE_ROW, ROWS = 0x2008000, 0x2007000, 0x3000000, 0x3100000, 0x4b3710
POSITIONS = ((64, 64), (0, 0), (127, 0), (0, 127), (127, 127),
             (0, 64), (127, 64), (64, 0), (64, 127))


def pattern_value(pattern, index):
    if pattern == 0:
        return 0
    if pattern == 1:
        return 4
    if pattern == 2:
        return 5
    return (0, 4, 5, 1, 0xc4, 0xc5, 0xff, 0x84, 0x85)[index]


def cases():
    for tile in range(256):
        for flags in (0, 0x40, 0x10, 0x50):
            yield tile, flags, 15, 4, 64, 64, 3
    for tile in (0xdc, 0xfa, 0xeb):
        for flags in range(256):
            yield tile, flags, 255, 31, 64, 64, 0
    for level in (0, 1, 15, 31, -1, -32768, 32767):
        for weather in (0, 1, 15, 254, 255):
            for x, y in POSITIONS:
                for pattern in range(4):
                    yield 0xdc, 0x40 | (pattern_value(pattern, 4) & 5), weather, level, x, y, pattern
    for x, y in POSITIONS:
        for pattern in range(4):
            yield 0xfa, 0x40 | (pattern_value(pattern, 4) & 5), 255, -32768, x, y, pattern


def capture(pe, tile, flags, weather, level, x, y, pattern):
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(0x400000, 0x200000)
    cpu.mem_write(0x400000, pe.get_memory_mapped_image())
    cpu.mem_map(0x2000000, 0x10000)
    cpu.mem_map(PLANE - 0x1000, 130 * 0x1000)
    cpu.mem_map(TILE_ROW, 0x1000)
    for row in range(128):
        put(cpu, ROWS + row * 4, PLANE + row * 0x1000)
    put(cpu, 0x4b50f0 + x * 4, TILE_ROW)
    put(cpu, TILE_ROW + y, tile, 1)
    for dx in range(-1, 2):
        for dy in range(-1, 2):
            if 0 <= x + dx < 128 and 0 <= y + dy < 128:
                put(cpu, PLANE + (x + dx) * 0x1000 + y + dy,
                    pattern_value(pattern, (dx + 1) * 3 + dy + 1), 1)
    current = PLANE + x * 0x1000 + y
    put(cpu, current, flags, 1)
    put(cpu, 0x4b3fd4, weather, 1)
    put(cpu, 0x4b3418, level, 2)
    put(cpu, FRAME - 0x1c, x)
    put(cpu, FRAME - 0x18, y)
    cpu.reg_write(UC_X86_REG_EBP, FRAME)
    cpu.reg_write(UC_X86_REG_ESP, STACK)
    cpu.reg_write(UC_X86_REG_ESI, 0)
    instructions = 0

    def instruction(machine, address, size, data):
        nonlocal instructions
        instructions += 1
        if not ENTRY <= address < STOP:
            raise RuntimeError(f'water input conversion escaped at {address:08X}')

    def read(machine, access, address, size, value, data):
        if ROWS - 4 <= address < ROWS + 128 * 4 + 4:
            if not (ROWS <= address and address + size <= ROWS + 128 * 4):
                raise RuntimeError('native water read used an out-of-range row')
        if PLANE - 0x1000 <= address < PLANE + 129 * 0x1000:
            offset = address - PLANE
            if not (0 <= offset < 128 * 0x1000 and offset % 0x1000 + size <= 128):
                raise RuntimeError('native water read used row padding')

    def written(machine, access, address, size, value, data):
        if not ((0x2000000 <= address and address + size <= 0x2010000) or
                (address == current and size == 1)):
            raise RuntimeError(f'unexpected water input write {address:08X}/{size}')

    cpu.hook_add(UC_HOOK_CODE, instruction)
    cpu.hook_add(UC_HOOK_MEM_READ, read)
    cpu.hook_add(UC_HOOK_MEM_WRITE, written)
    cpu.emu_start(ENTRY, STOP, count=1500)
    if cpu.reg_read(UC_X86_REG_EIP) != STOP or cpu.reg_read(UC_X86_REG_ESP) != STACK:
        raise RuntimeError('water input block exceeded instruction/stack bounds')
    return {'tile': tile, 'flags': flags, 'weather_c': weather, 'water_level': level,
            'x': x, 'y': y, 'pattern': pattern, 'supply': cpu.reg_read(UC_X86_REG_ESI),
            'demand': struct.unpack('<I', cpu.mem_read(FRAME - 0x14, 4))[0],
            'storage_capacity': struct.unpack('<I', cpu.mem_read(FRAME - 0x10, 4))[0],
            'flags_after': cpu.mem_read(current, 1)[0], 'instructions': instructions}


def run(exe, out):
    exe, out = exe.resolve(), out.resolve()
    if not out.is_relative_to(Path('work/m1').resolve()):
        raise ValueError('native water references must stay under work/m1')
    target = out / 'water-inputs.json'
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
            raise AssertionError('repeated water input reference differs')
        for byte in struct.pack('<IIIB', result['supply'], result['demand'],
                                result['storage_capacity'], result['flags_after']):
            checksum = ((checksum ^ byte) * 16777619) & 0xffffffff
        results.append(result)
    report = {'exe_sha256': HASH, 'entry': f'{ENTRY:08X}', 'stop_before_visited': f'{STOP:08X}',
              'substitutions': [], 'scope': 'eligible-tile supply/demand/storage/flag effect; no traversal',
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
