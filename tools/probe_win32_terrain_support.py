"""Execute post-utility terrain/scratch accumulation00429351..00429520.

The caller supplies all planes and the full scratch seed. No calls or RNG run.
This excludes preceding utilities and subsequent bond/counter initialization.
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

ENTRY, STOP = 0x429351, 0x429520
FRAME, STACK, SCRATCH = 0x2008000, 0x2007000, 0x3000000
PLANES = ((0x4b50f0, 0x3010000), (0x4b2df0, 0x3020000),
          (0x4b3710, 0x3030000), (0x4b2b58, 0x3040000))


def fixture(variant):
    planes = [bytearray(16384) for _ in range(4)]
    seed = bytearray()
    for x in range(128):
        for y in range(128):
            index = x * 128 + y
            if variant:
                planes[0][index] = (x * 13 + y * 7 + variant) & 255
                planes[1][index] = (x * 11 + y * 23 + variant * 3) & 255
                planes[2][index] = (x * 37 + y * 53 + variant * 19) & 255
                planes[3][index] = (x * 17 + y * 19 + variant * 29) & 255
            value = (0, 32760, 32776, index * 73 + variant)[variant]
            seed += struct.pack('<H', value & 0xffff)
    return planes, bytes(seed)


def fnv(data):
    value = 2166136261
    for byte in data:
        value = ((value ^ byte) * 16777619) & 0xffffffff
    return f'{value:08X}'


def capture(pe, variant):
    planes, seed = fixture(variant)
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(0x400000, 0x200000)
    cpu.mem_write(0x400000, pe.get_memory_mapped_image())
    cpu.mem_map(0x2000000, 0x10000)
    cpu.mem_map(SCRATCH, 0x8000)
    cpu.mem_write(SCRATCH, seed)
    for (table, base), data in zip(PLANES, planes):
        cpu.mem_map(base, 0x4000)
        cpu.mem_write(base, bytes(data))
        for row in range(128):
            put(cpu, table + row * 4, base + row * 128)
    for row in range(128):
        put(cpu, 0x4b52f8 + row * 4, SCRATCH + row * 256)
    put(cpu, 0x4b1fb4, 0xdead, 2)
    cpu.reg_write(UC_X86_REG_EBP, FRAME)
    cpu.reg_write(UC_X86_REG_ESP, STACK)
    cpu.reg_write(UC_X86_REG_ESI, 0)  # Original caller's callee-saved zero.
    instructions = 0

    def instruction(machine, address, size, data):
        nonlocal instructions
        instructions += 1
        if not ENTRY <= address < STOP:
            raise RuntimeError(f'terrain block escaped at {address:08X}')

    def written(machine, access, address, size, value, data):
        if not ((0x2000000 <= address and address + size <= 0x2010000) or
                (SCRATCH <= address and address + size <= SCRATCH + 0x8000) or
                (0x3030000 <= address and address + size <= 0x3034000) or
                (address == 0x4b1fb4 and size == 2)):
            raise RuntimeError(f'unexpected terrain write {address:08X}/{size}')

    cpu.hook_add(UC_HOOK_CODE, instruction)
    cpu.hook_add(UC_HOOK_MEM_WRITE, written)
    cpu.emu_start(ENTRY, STOP, count=4000000)
    if cpu.reg_read(UC_X86_REG_EIP) != STOP or cpu.reg_read(UC_X86_REG_ESP) != STACK:
        raise RuntimeError('terrain block exceeded instruction/stack bounds')
    scratch = bytes(cpu.mem_read(SCRATCH, 0x8000))
    flags = bytes(cpu.mem_read(0x3030000, 0x4000))
    count = bytes(cpu.mem_read(0x4b1fb4, 2))
    return {'variant': variant, 'instructions': instructions,
            'input_sha256': hashlib.sha256(seed + b''.join(planes)).hexdigest(),
            'active_tiles': struct.unpack('<H', count)[0],
            'output_fnv1a': fnv(count + scratch + flags)}


def run(exe, out):
    exe, out = exe.resolve(), out.resolve()
    if not out.is_relative_to(Path('work/m1').resolve()):
        raise ValueError('native terrain references must stay under work/m1')
    target = out / 'terrain-support.json'
    if target.resolve() == exe or (target.exists() and target.samefile(exe)):
        raise ValueError('native reference cannot overwrite supplied executable')
    payload = exe.read_bytes()
    if hashlib.sha256(payload).hexdigest() != HASH:
        raise ValueError('unsupported original executable SHA-256')
    pe = pefile.PE(data=payload)
    results = []
    for variant in range(4):
        result = capture(pe, variant)
        if result != capture(pe, variant):
            raise AssertionError('repeated terrain reference differs')
        results.append(result)
    report = {'exe_sha256': HASH, 'entry': f'{ENTRY:08X}', 'stop': f'{STOP:08X}',
              'substitutions': [], 'scope': 'terrain accumulation only, after utilities',
              'packed_output_bytes': 49154, 'cases': results}
    out.mkdir(parents=True, exist_ok=True)
    target.write_text(json.dumps(report, indent=2) + '\n', encoding='utf-8')
    print(json.dumps(report))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--exe', type=Path, required=True)
    parser.add_argument('--out', type=Path, required=True)
    args = parser.parse_args()
    run(args.exe, args.out)
