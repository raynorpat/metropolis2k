"""Trace0044BACF..0044BC24 call order; tile/redraw bodies are boundaries.

No helper parity is claimed here. Tile dirty and redraw have separate native
references. Aggregate bounds below apply the already recovered tile entry gate
to this native trace for the zero-height, fully visible C++ composition fixture.
"""
import argparse
import hashlib
import json
from pathlib import Path
import struct
import pefile
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_EBP, UC_X86_REG_ESP, UC_X86_REG_EIP, UC_X86_REG_ECX
from probe_win32_census_history import machine, fnv
from probe_win32_dispatch import HASH, put, u32, resolve
from probe_win32_terrain import interval

START, END, FRAME = 0x44bacf, 0x44bc24, 0x2009000
EDGES = (-32768, -1, 0, 1, 126, 127, 128, 32767)


def execute(pe, x, y, size, fill):
    cpu = machine(pe)
    cpu.mem_write(FRAME-0x200, bytes([fill])*0x400)
    cpu.reg_write(UC_X86_REG_EBP, FRAME)
    cpu.reg_write(UC_X86_REG_ESP, FRAME-0x100)
    for offset, value in ((8, x), (12, y), (-20, size)):
        put(cpu, FRAME+offset, value, 2)
    put(cpu, FRAME-0x3c, 0x12345678)
    allowed = interval(pe, START, END)
    trace = []
    redraws = 0
    visited = set()

    def instruction(m, address, length, data):
        nonlocal redraws
        if address in (0x40129e, 0x4022fc):
            sp = m.reg_read(UC_X86_REG_ESP)
            if address == 0x40129e:
                trace.append(struct.unpack('<hh', m.mem_read(sp+4, 2)+m.mem_read(sp+8, 2)))
            else:
                redraws += 1
                if m.reg_read(UC_X86_REG_ECX) != 0x12345678:
                    raise RuntimeError('redraw receiver changed')
            m.reg_write(UC_X86_REG_EIP, u32(m, sp))
            m.reg_write(UC_X86_REG_ESP, sp+4)
            return
        if address not in allowed:
            raise RuntimeError(f'postlude escape {address:08X}')
        visited.add(address)

    cpu.hook_add(UC_HOOK_CODE, instruction)
    cpu.emu_start(START, END, count=10000)
    if cpu.reg_read(UC_X86_REG_EIP) != END or redraws != 1:
        raise RuntimeError('incomplete postlude')
    bounds = [1000, 1000, 0, 0]
    count = 0
    for tx, ty in trace:
        if 0 <= tx < 128 and 0 <= ty < 128:
            count += 1
            bounds = [min(bounds[0], tx-ty+127), min(bounds[1], tx+ty),
                      max(bounds[2], tx-ty+127), max(bounds[3], tx+ty)]
    return dict(x=x, y=y, size=size, trace=trace, bounds=bounds, invalidations=count), visited


def run(exe, out):
    exe, out = exe.resolve(), out.resolve()
    target = out/'removal-redraw.json'
    header = out/'removal_redraw_expected.h'
    targets = (target, header)
    if not out.is_relative_to(Path('work/m1').resolve()) or any(p.is_symlink() or (p.exists() and p.stat().st_nlink != 1) for p in targets):
        raise ValueError('unaliased output must stay under work/m1')
    if any(p == exe or (p.exists() and p.samefile(exe)) for p in targets):
        raise ValueError('source overwrite')
    raw = exe.read_bytes()
    if hashlib.sha256(raw).hexdigest() != HASH:
        raise ValueError('unsupported executable SHA256')
    pe = pefile.PE(data=raw)
    if resolve(pe, 0x40129e) != 0x42e439 or resolve(pe, 0x4022fc) != 0x42dcfb:
        raise ValueError('unexpected helper bindings')
    rows, visited = [], set()
    for size in range(5):
        for x in EDGES:
            for y in EDGES:
                baseline = None
                for fill in (0, 0x5a, 0xa5, 0xff):
                    row, seen = execute(pe, x, y, size, fill)
                    again, _ = execute(pe, x, y, size, fill)
                    if row != again or (baseline is not None and row != baseline):
                        raise RuntimeError('unstable postlude trace')
                    baseline = row
                    visited.update(seen)
                rows.append(baseline)
    packed = b''.join(struct.pack('<hhB', r['x'], r['y'], r['size'])+
                      b''.join(struct.pack('<hh', *p) for p in r['trace']) for r in rows)
    out.mkdir(parents=True, exist_ok=True)
    target.write_text(json.dumps(dict(exe_sha256=HASH, scope=__doc__, cases=rows,
        unique_instructions=len(visited), combined_fnv1a=fnv(packed)), indent=2)+'\n', encoding='utf-8')
    lines = [f'// Native0044BACF trace aggregates; probe_win32_removal_redraw.py, FNV{fnv(packed)}.',
        '#pragma once', 'struct RemovalTraceExpected { int x,y,size; unsigned bounds[4],invalidations; };',
        'inline constexpr RemovalTraceExpected removalTraceExpected[] = {']
    for r in rows:
        lines.append('    {'+','.join(map(str, (r['x'], r['y'], r['size'])))+',{'+
                     ','.join(map(str, r['bounds']))+'},'+str(r['invalidations'])+'},')
    lines += ['};', '// Native size4 x1,y1 trace: exact call order, duplicates retained.',
              'inline constexpr int removalAliasTrace[][2] = {']
    alias = next(r for r in rows if (r['x'], r['y'], r['size']) == (1, 1, 4))
    lines += ['    {'+str(x)+','+str(y)+'},' for x, y in alias['trace']]
    lines += ['};', '']
    header.write_text('\n'.join(lines), encoding='utf-8')
    print(f'{len(rows)} traces, four fills plus repeat; {len(visited)} instructions; FNV {fnv(packed)}')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--exe', type=Path, required=True)
    parser.add_argument('--out', type=Path, required=True)
    args = parser.parse_args()
    run(args.exe, args.out)
