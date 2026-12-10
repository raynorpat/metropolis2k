"""Capture native station-source selection and coverage call arguments.

Execute one interior tile of0045AD35, stopping before scan advancement.
Only the coverage application call is intercepted; selection/strength run natively.
"""
import argparse
import hashlib
import json
from pathlib import Path
import struct

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EBP, UC_X86_REG_EIP, UC_X86_REG_ESI, UC_X86_REG_ESP

from probe_win32_dispatch import HASH, put

ENTRY, STOP, CALL = 0x45b66d, 0x45b842, 0x45b83a
FRAME, STACK, DATA = 0x2008000, 0x2007000, 0x3000000
POSITIONS = ((1, 1), (126, 126), (3, 4), (4, 3),
             (63, 64), (64, 63), (126, 1), (1, 126))


def cases():
    for tile in range(256):
        for zone in (0, 0x7f, 0x80, 0xff):
            yield tile, zone, 0x40, 63, 64
    for tile in (0xd2, 0xd3):
        for zone in range(256):
            for flags in (0, 0x40):
                yield tile, zone, flags, 63, 64
    for tile in (0xd2, 0xd3):
        for flags in range(256):
            yield tile, 0x80, flags, 63, 64
    for x, y in POSITIONS:
        for tile in (0xd2, 0xd3):
            for zone in (0, 0x7f, 0x80, 0xff):
                for flags in (0, 0x40):
                    yield tile, zone, flags, x, y


def capture(pe, tile, zone, flags, x, y):
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(0x400000, 0x200000)
    cpu.mem_write(0x400000, pe.get_memory_mapped_image())
    cpu.mem_map(0x2000000, 0x10000)
    cpu.mem_map(DATA, 0x10000)
    # Independent row buffers; only the current tile/coarse-cell row is read.
    for table, row, coordinate in ((0x4b50f0, DATA, x), (0x4b2df0, DATA + 0x1000, x),
                                   (0x4b3710, DATA + 0x2000, x),
                                   (0x4b52f8, DATA + 0x3000, x // 4)):
        put(cpu, table + coordinate * 4, row)
    put(cpu, DATA + y, tile, 1)
    put(cpu, DATA + 0x1000 + y, zone, 1)
    put(cpu, DATA + 0x2000 + y, flags, 1)
    put(cpu, 0x4b3640, 0)  # Disable unrelated zone-policy coverage increments.
    put(cpu, 0x4b50cc, DATA + 0x4000)
    put(cpu, DATA + 0x4000 + 0x294, 100)
    put(cpu, DATA + 0x4000 + 0x304, 100)
    put(cpu, 0x4b2ddc, 5, 2)
    put(cpu, FRAME - 0x10, x, 2)
    cpu.reg_write(UC_X86_REG_EBP, FRAME)
    cpu.reg_write(UC_X86_REG_ESP, STACK)
    cpu.reg_write(UC_X86_REG_ESI, y)
    calls = []
    instructions = 0

    def instruction(machine, address, size, data):
        nonlocal instructions
        instructions += 1
        if not ENTRY <= address < STOP:
            raise RuntimeError(f'station block escaped at {address:08X}')
        if address == CALL:
            pointer = machine.reg_read(UC_X86_REG_ESP)
            plane, cx, cy, strength = struct.unpack('<IIII', machine.mem_read(pointer, 16))
            if plane not in (0x4b2030, 0x4b3678) or calls:
                raise RuntimeError('unexpected coverage call')
            calls.append({'kind': 1 if plane == 0x4b2030 else 2,
                          'x': cx, 'y': cy, 'strength': strength & 0xffff})
            machine.reg_write(UC_X86_REG_EIP, CALL + 5)

    def written(machine, access, address, size, value, data):
        if not ((0x2000000 <= address and address + size <= 0x2010000) or
                (DATA + 0x3000 <= address and address + size <= DATA + 0x3040)):
            raise RuntimeError(f'unexpected station write {address:08X}/{size}')

    cpu.hook_add(UC_HOOK_CODE, instruction)
    cpu.hook_add(UC_HOOK_MEM_WRITE, written)
    cpu.emu_start(ENTRY, STOP, count=200)
    if cpu.reg_read(UC_X86_REG_EIP) != STOP or cpu.reg_read(UC_X86_REG_ESP) != STACK:
        raise RuntimeError('station block exceeded instruction/stack bounds')
    return {'tile': tile, 'zone': zone, 'flags': flags, 'x': x, 'y': y,
            'call': calls[0] if calls else None, 'instructions': instructions}


def run(exe, out):
    exe, out = exe.resolve(), out.resolve()
    if not out.is_relative_to(Path('work/m1').resolve()):
        raise ValueError('native station references must stay under work/m1')
    target = out / 'station-sources.json'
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
            raise AssertionError('repeated station source differs')
        call = result['call']
        packed = struct.pack('<B', call['kind'] if call else 0)
        if call:
            packed += struct.pack('<HHH', call['x'], call['y'], call['strength'])
        for byte in packed:
            checksum = ((checksum ^ byte) * 16777619) & 0xffffffff
        results.append(result)
    report = {'exe_sha256': HASH, 'entry': f'{ENTRY:08X}', 'stop': f'{STOP:08X}',
              'substitutions': [f'{CALL:08X}: observe coverage call arguments, skip map application'],
              'rates': 100, 'police_modifier': 5, 'repeated_cases': len(results),
              'output_fnv1a': f'{checksum:08X}', 'cases': results}
    out.mkdir(parents=True, exist_ok=True)
    target.write_text(json.dumps(report, indent=2) + '\n', encoding='utf-8')
    print(json.dumps({key: value for key, value in report.items() if key != 'cases'}))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--exe', type=Path, required=True)
    parser.add_argument('--out', type=Path, required=True)
    args = parser.parse_args()
    run(args.exe, args.out)
