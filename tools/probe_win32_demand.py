"""Execute original census/demand arithmetic, excluding callback and random tail.

Both x87 precision profiles are supplied experiments, not runtime observations.
No instructions, floating-point operations or callees are substituted.
"""
import argparse
import hashlib
import json
from pathlib import Path
import struct

import pefile
from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EBP, UC_X86_REG_EIP, UC_X86_REG_ESP, UC_X86_REG_FPCW
from probe_win32_census_history import machine, words, fnv, STACK, SCAN, SECTORS, COUNTS, ACCOUNTS
from probe_win32_dispatch import HASH, put

START, END = 0x45896e, 0x458d84
CASE_COUNT = 550


def fixture(case):
    f = dict(scan=[0, 100, 200, 30, 40, 50, 60, 7], old=300,
             difficulty=1, modifier=0, transport=0, native004B2FF0=0,
             supplement=0, policy=0, rates=[7]*3, demand=[0]*3, counts=[0]*256)
    if case == 1: f['scan'] = [0]*8; f['old'] = 0
    elif case in (2, 3): f['difficulty'] = case
    elif 4 <= case <= 26: f['rates'] = [case-4]*3
    elif 27 <= case <= 34: f['policy'] = (2, 0x4000, 1, 0x1000, 0x8000, 0x40000, 0x2000, 0x80000)[case-27]
    elif case == 35: f['policy'] = 0xcd003; f['rates'] = [0]*3
    elif case == 36: f['demand'] = [32767, -32768, 2000]
    elif case == 37: f['supplement'] = 0xffffffed
    elif case == 38: f['old'] = 0x80000000
    elif case == 39: f['scan'] = [0, 0x80000000, 0, 0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff, 1]
    elif case == 40: f['modifier'] = -32768
    elif case == 41: f['modifier'] = 32767
    elif case == 42:
        for tile in (0xd5, 0xd7, 0xda, 0xf8, 0xdd, 0xde, 0xe0): f['counts'][tile] = 32767
        f['transport'] = f['native004B2FF0'] = 65535
    elif case == 43:
        for tile in (0xd5, 0xd7, 0xda, 0xf8, 0xdd, 0xde, 0xe0): f['counts'][tile] = -32768
    elif case == 44: f['rates'] = [-1, -2147483648, 0]; f['policy'] = 0xc0003
    elif case in (45,46,47):
        # Wrapped Si+1 becomes zero. Observe original masked x87 conversion,
        # including retention of the old demand when FISTP returns indefinite.
        f['scan'][1+(case-45)*2]=0xffffffff;f['scan'][2+(case-45)*2]=0
        f['demand']=[123,-456,789]
    elif case == 48:
        f['scan']=[0,0xffffffff,0,0,0,0,0,0];f['old']=0;f['demand']=[123,-456,789]
    elif case == 49: f['rates']=[0x7fffffff]*3;f['policy']=0x80003
    elif 50 <= case < CASE_COUNT:
        # Small rational targets sweep repeating fractions and exact/near
        # integer truncation boundaries without saturating all demand values.
        f['scan']=[0,case-49,0,1,0,0,0,0];f['old']=0
    return f


def execute(pe, case, control):
    f = fixture(case); cpu = machine(pe)
    for address in (SCAN, SECTORS, COUNTS, ACCOUNTS): cpu.mem_map(address, 0x1000)
    cpu.mem_write(SCAN, words(f['scan']))
    cpu.mem_write(COUNTS, struct.pack('<256h', *f['counts']))
    for address, value in ((0x4b3028, SCAN), (0x4b3530, SECTORS), (0x4b30c8, COUNTS),
                           (0x4b50cc, ACCOUNTS), (0x4b2d94, f['old']),
                           (0x4b20c4, f['supplement']), (0x4b3640, f['policy']),
                           (0x4d3b9c, 0), (0x4b3674, 123), (0x4b31f0, 456)):
        put(cpu, address, value)
    for address, value in ((0x4b4004, f['difficulty']), (0x4b2de8, f['modifier']),
                           (0x4b50d8, f['transport']), (0x4b2ff0, f['native004B2FF0'])):
        put(cpu, address, value, 2)
    for i in range(3):
        put(cpu, ACCOUNTS+i*112+100, f['rates'][i])
        put(cpu, 0x4b54f8+i*2, f['demand'][i], 2)
    cpu.reg_write(UC_X86_REG_EBP, STACK); cpu.reg_write(UC_X86_REG_ESP, STACK-0x44)
    cpu.reg_write(UC_X86_REG_FPCW, control)
    visited = set(); calls = 0

    def instruction(m, address, size, data):
        nonlocal calls
        if not (START <= address < END or 0x47aa40 <= address <= 0x47aa66):
            raise RuntimeError(f'demand escaped {address:08X}')
        if address == 0x47aa40: calls += 1
        visited.add((address, size))

    def written(m, access, address, size, value, data):
        ranges = [(STACK-0x100, STACK), (SCAN, SCAN+4), (SECTORS, SECTORS+12),
                  (0x4b54f8, 0x4b54fe)]
        ranges += [(a, a+4) for a in (0x4b3674, 0x4b31f0, 0x4b3da8, 0x4b30cc, 0x4b2d94)]
        ranges += [(ACCOUNTS+i*112+96, ACCOUNTS+i*112+100) for i in range(3)]
        if not any(lo <= address and address+size <= hi for lo, hi in ranges):
            raise RuntimeError(f'demand write {address:08X}/{size}')

    cpu.hook_add(UC_HOOK_CODE, instruction); cpu.hook_add(UC_HOOK_MEM_WRITE, written)
    cpu.emu_start(START, END, count=10000)
    if cpu.reg_read(UC_X86_REG_EIP) != END or cpu.reg_read(UC_X86_REG_ESP) != STACK-0x44 or calls != 3:
        raise RuntimeError('demand boundary/call count')
    if cpu.reg_read(UC_X86_REG_FPCW) != control: raise RuntimeError('__ftol changed control word')
    output = bytes(cpu.mem_read(SCAN, 32))+bytes(cpu.mem_read(SECTORS, 12))
    output += b''.join(bytes(cpu.mem_read(a, 4)) for a in (0x4b3674, 0x4b31f0, 0x4b3da8, 0x4b30cc, 0x4b2d94))
    output += b''.join(bytes(cpu.mem_read(ACCOUNTS+i*112+96, 4)) for i in range(3))
    output += bytes(cpu.mem_read(0x4b54f8, 6))
    result = dict(case=case, control=f'{control:04X}', input_sha256=hashlib.sha256(json.dumps(f, sort_keys=True).encode()).hexdigest(),
                  output_fnv1a=fnv(output), demand=list(struct.unpack('<3h', output[-6:])))
    return result, output, visited


def run(exe, out):
    exe, out = exe.resolve(), out.resolve()
    root = Path('work/m1').resolve()
    if not out.is_relative_to(root): raise ValueError('references must stay under work/m1')
    targets = [out/'demand.json']+[out/f'demand-{cw:04X}-{i}.bin' for cw in (0x027f, 0x037f) for i in range(CASE_COUNT)]
    if any(p.resolve() == exe or (p.exists() and p.samefile(exe)) for p in targets): raise ValueError('cannot overwrite executable')
    if any(not p.resolve().is_relative_to(root) or p.is_symlink() or
           (p.exists() and p.stat().st_nlink != 1) for p in targets):
        raise ValueError('reference targets must be unaliased files under work/m1')
    payload = exe.read_bytes()
    if hashlib.sha256(payload).hexdigest() != HASH: raise ValueError('unsupported executable SHA-256')
    pe = pefile.PE(data=payload); results=[]; outputs=[]; visited=set()
    for control in (0x027f, 0x037f):
        for case in range(CASE_COUNT):
            result, output, instructions = execute(pe, case, control)
            if (result, output, instructions) != execute(pe, case, control): raise AssertionError('native repeat differs')
            results.append(result); outputs.append(output); visited.update(instructions)
    out.mkdir(parents=True, exist_ok=True)
    for path, output in zip(targets[1:], outputs): path.write_bytes(output)
    targets[0].write_text(json.dumps(dict(exe_sha256=HASH, substitutions=[],
        scope='0045896E..00458D84 and actual __ftol0047AA40; callback and random tail excluded',
        environment='supplied CW027F/037F and FDIV compatibility flag0; no live runtime observation',
        packing='scan8u32,sector3u32,population,accumulator,decrease,increase,previousSectorTotal,account3i32,demand3i16 (82 bytes)',
        unique_instructions=len(visited), cases=results), indent=2)+'\n', encoding='utf-8')
    print(f'{len(results)} repeated native cases; {len(visited)} distinct instructions; {len(outputs[0])} output bytes')


if __name__ == '__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--exe', type=Path, required=True); parser.add_argument('--out', type=Path, required=True)
    args=parser.parse_args(); run(args.exe, args.out)
