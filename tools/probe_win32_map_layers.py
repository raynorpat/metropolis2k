"""Recover native coordinate divisions and shared scratch layout without calls."""
import argparse
import hashlib
import json
from pathlib import Path
import struct

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE, UC_HOOK_MEM_WRITE, UC_HOOK_MEM_READ
from unicorn.x86_const import UC_X86_REG_EBP, UC_X86_REG_EIP, UC_X86_REG_EAX, UC_X86_REG_ESP

from probe_win32_dispatch import HASH, put

FRAME, STACK = 0x2008000, 0x2007000
SCRATCH = 0x3000000
PLANES = ((0x4b52f8, SCRATCH, 128, 256), (0x4b3710, 0x3010000, 128, 128),
          (0x4b3540, 0x3020000, 64, 64), (0x4b3428, 0x3030000, 64, 64),
          (0x4b3ca8, 0x3040000, 64, 64), (0x4b30d8, 0x3050000, 64, 64),
          (0x4b2030, 0x3060000, 32, 32), (0x4b3678, 0x3070000, 32, 32),
          (0x4b3048, 0x3080000, 32, 32), (0x4b3c28, 0x3090000, 32, 32))
VIEWS = (('Full128', 128, 0), ('Coarse64', 64, 0),
         ('Primary32', 32, 0), ('Secondary32', 32, 32))


def fnv(data):
    result = 2166136261
    for byte in data:
        result = ((result ^ byte) * 16777619) & 0xffffffff
    return f'{result:08X}'


def capture(pe):
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(0x400000, 0x200000)
    cpu.mem_write(0x400000, pe.get_memory_mapped_image())
    cpu.mem_map(0x2000000, 0x10000)
    cpu.reg_write(UC_X86_REG_EBP, FRAME)
    cpu.reg_write(UC_X86_REG_ESP, STACK)
    for table, base, rows, stride in PLANES:
        put(cpu, table, base)
    bounds = (0x425575, 0x4256b0)

    def instruction(machine, address, size, data):
        if not bounds[0] <= address < bounds[1]:
            raise RuntimeError(f'layer block escaped at {address:08X}')

    def written(machine, access, address, size, value, data):
        if not ((0x2000000 <= address and address + size <= 0x2010000) or
                any(table <= address and address + size <= table + rows * 4
                    for table, base, rows, stride in PLANES)):
            raise RuntimeError(f'unexpected layer write {address:08X}/{size}')

    cpu.hook_add(UC_HOOK_CODE, instruction)
    cpu.hook_add(UC_HOOK_MEM_WRITE, written)
    cpu.emu_start(*bounds, count=20000)
    if cpu.reg_read(UC_X86_REG_EIP) != bounds[1]:
        raise RuntimeError('native layer allocator exceeded instruction bound')
    bindings = []
    for table, base, rows, stride in PLANES:
        pointers = struct.unpack(f'<{rows}I', cpu.mem_read(table, rows * 4))
        if any(pointer != base + row * stride for row, pointer in enumerate(pointers)):
            raise AssertionError('native layer row stride differs')
        bindings.append({'table': f'{table:08X}', 'rows': rows, 'stride': stride})
    offsets = bytearray()
    for name, size, row_base in VIEWS:
        for x in range(size):
            pointer = struct.unpack('<I', cpu.mem_read(0x4b52f8 + (x + row_base) * 4, 4))[0]
            for y in range(size):
                offsets += struct.pack('<H', (pointer + y * 2 - SCRATCH) // 2)
    bounds = (0x45b189, 0x45b19e)
    coordinates = []
    for coordinate in range(128):
        put(cpu, FRAME - 8, coordinate, 2)
        cpu.emu_start(*bounds, count=30)
        if cpu.reg_read(UC_X86_REG_EIP) != bounds[1]:
            raise RuntimeError('native coordinate conversion exceeded instruction bound')
        coordinates.append((struct.unpack('<H', cpu.mem_read(FRAME - 4, 2))[0],
                            cpu.reg_read(UC_X86_REG_EAX)))
    if cpu.reg_read(UC_X86_REG_ESP) != STACK:
        raise RuntimeError('native layer blocks changed the stack pointer')
    pairs = bytearray()
    for sx, cx in coordinates:
        for sy, cy in coordinates:
            pairs += struct.pack('<HH', sx * 64 + sy, cx * 32 + cy)
    return {'bindings': bindings, 'coordinate_pairs': 128 * 128,
            'coordinate_fnv1a': fnv(pairs), 'scratch_cells_queried': len(offsets) // 2,
            'scratch_view_fnv1a': fnv(offsets), 'coordinates': coordinates}


def smoothing(pe, kind, inplace=False):
    """Observe native source/destination separation; inplace is a counterfactual."""
    entry, stop, table, total = ((0x45ae97, 0x45af55, 0x4b3428, 0x4b5510)
                                 if kind == 'pollution' else
                                 (0x45b9e4, 0x45baa0, 0x4b30d8, 0x4b4054))
    destination = SCRATCH + 0x10000
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(0x400000, 0x200000)
    cpu.mem_write(0x400000, pe.get_memory_mapped_image())
    cpu.mem_map(0x2000000, 0x10000)
    cpu.mem_map(SCRATCH, 0x8000)
    cpu.mem_map(destination, 0x1000)
    for row in range(128):
        put(cpu, 0x4b52f8 + row * 4, SCRATCH + row * 256)
    for row in range(64):
        put(cpu, table + row * 4, destination + row * 64)
    # Asymmetric impulses include corners, axis swaps and adjacent coarse cells.
    for x, y, value in ((0,0,75), (0,63,125), (63,0,175), (63,63,225),
                        (5,17,100), (17,5,200), (31,32,150), (32,31,50)):
        put(cpu, SCRATCH + (x * 128 + y) * 2, value, 2)
    before = bytes(cpu.mem_read(SCRATCH, 0x8000))
    put(cpu, total, 0)
    put(cpu, FRAME - 8, 4, 2)  # Pollution's already-derived divisor base.
    cpu.reg_write(UC_X86_REG_EBP, FRAME)
    cpu.reg_write(UC_X86_REG_ESP, STACK)
    reads, writes = 0, 0

    def instruction(machine, address, size, data):
        if not entry <= address < stop:
            raise RuntimeError(f'smoothing escaped at {address:08X}')

    def read(machine, access, address, size, value, data):
        nonlocal reads
        if SCRATCH <= address < SCRATCH + 0x8000:
            offset = address - SCRATCH
            if size != 2 or offset % 2 or offset // 256 >= 64 or offset % 256 >= 128:
                raise RuntimeError('smoothing read outside its64x64 scratch view')
            reads += 1

    def written(machine, access, address, size, value, data):
        nonlocal writes
        if destination <= address < destination + 0x1000 and size == 1:
            writes += 1
            if inplace:
                # Deliberately feed each result back into its source cell to test
                # the incorrect in-place interpretation using original arithmetic.
                x, y = divmod(address - destination, 64)
                put(machine, SCRATCH + (x * 128 + y) * 2, value & 255, 2)
        elif not ((0x2000000 <= address and address + size <= 0x2010000) or
                  (address == total and size == 4)):
            raise RuntimeError(f'unexpected smoothing write {address:08X}/{size}')

    cpu.hook_add(UC_HOOK_CODE, instruction)
    cpu.hook_add(UC_HOOK_MEM_READ, read)
    cpu.hook_add(UC_HOOK_MEM_WRITE, written)
    cpu.emu_start(entry, stop, count=400000)
    if cpu.reg_read(UC_X86_REG_EIP) != stop or cpu.reg_read(UC_X86_REG_ESP) != STACK:
        raise RuntimeError('smoothing exceeded instruction/stack bounds')
    if reads != 20224 or writes != 4096:
        raise RuntimeError('unexpected smoothing sample/output count')
    if not inplace and bytes(cpu.mem_read(SCRATCH, 0x8000)) != before:
        raise AssertionError('native smoothing overwrote its source scratch')
    output = bytes(cpu.mem_read(destination, 0x1000))
    return {'entry': f'{entry:08X}', 'stop': f'{stop:08X}', 'source_reads': reads,
            'destination_writes': writes, 'input_sha256': hashlib.sha256(before).hexdigest(),
            'output_fnv1a': fnv(output)}, output


def run(exe, out):
    exe, out = exe.resolve(), out.resolve()
    if not out.is_relative_to(Path('work/m1').resolve()):
        raise ValueError('native layer references must stay under work/m1')
    target = out / 'map-layers.json'
    if target.resolve() == exe or (target.exists() and target.samefile(exe)):
        raise ValueError('native reference cannot overwrite supplied executable')
    payload = exe.read_bytes()
    if hashlib.sha256(payload).hexdigest() != HASH:
        raise ValueError('unsupported original executable SHA-256')
    pe = pefile.PE(data=payload)
    reference = capture(pe)
    if reference != capture(pe):
        raise AssertionError('repeated native layer reference differs')
    buffering = {}
    for kind in ('pollution', 'crime'):
        observed, output = smoothing(pe, kind)
        if (observed, output) != smoothing(pe, kind):
            raise AssertionError('repeated native smoothing differs')
        counterfactual, overwritten = smoothing(pe, kind, inplace=True)
        differences = sum(a != b for a, b in zip(output, overwritten))
        if not differences:
            raise AssertionError('impulses did not distinguish buffered from in-place')
        buffering[kind] = {**observed, 'substitutions': [],
                           'counterfactual': {'substitution': 'copy each destination byte back to source word',
                                              'output_fnv1a': counterfactual['output_fnv1a'],
                                              'different_cells': differences}}
    report = {'exe_sha256': HASH, 'substitutions': [],
              'blocks': ['00425575..004256B0', '0045B189..0045B19E'],
              'buffering': buffering, **reference}
    out.mkdir(parents=True, exist_ok=True)
    target.write_text(json.dumps(report, indent=2) + '\n', encoding='utf-8')
    print(json.dumps({key: value for key, value in report.items() if key != 'coordinates'}))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--exe', type=Path, required=True)
    parser.add_argument('--out', type=Path, required=True)
    args = parser.parse_args()
    run(args.exe, args.out)
