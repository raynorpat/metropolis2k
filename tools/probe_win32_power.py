"""Execute the original complete power rebuild and bounded native ring queue.

Only the CRT TLS accessor is adapted. No traversal, capacities, flags, queue
operations, draws or no-op yield calls are substituted. References stay private.
"""
import argparse
import hashlib
import json
from pathlib import Path
import struct

import capstone
import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EBX, UC_X86_REG_ECX, UC_X86_REG_EIP, UC_X86_REG_ESP

from probe_win32_dispatch import HASH, put, resolve, u32

ENTRY, STOP, STACK, TLS = 0x458117, 0x200f000, 0x2008000, 0x2001000
BUILDING, FLAGS, ALTITUDE = 0x3000000, 0x3010000, 0x3020000
NAMES = ('no-source', 'nonconductive-source', 'sufficient', 'shortfall-order',
         'disconnected', 'edges', 'two-sources', 'multitile-source', 'wind-solar',
         'policy-off', 'policy-on', 'dense-ring', 'diagonal', 'wire-crossing', 'zero-wind', 'sparse-wall-ring',
         'weather-extremes')


def fixture(name):
    building, flags, altitude = bytearray(16384), bytearray([0x5f] * 16384), bytearray(32768)
    policy, seed, weather_b, weather_c = 0, 1, 6, 15

    def tile(x, y, value=0x70, bits=0x95, height=0x123f):
        index = x * 128 + y
        building[index], flags[index] = value, bits
        struct.pack_into('<H', altitude, index * 2, height)

    if name == 'no-source':
        tile(64, 64)
    elif name == 'nonconductive-source':
        tile(64, 64, 0xc6, 0x5f)
    elif name == 'sufficient':
        for y in range(54, 75): tile(64, y)
        tile(64, 64, 0xc6)
    elif name in ('shortfall-order', 'policy-off', 'policy-on'):
        for offset in range(-15, 16):
            tile(64, 64 + offset); tile(64 + offset, 64)
        tile(64, 64, 0xc9 if name == 'shortfall-order' else 0xc6)
        policy = 0x10000 if name == 'policy-on' else 0
    elif name == 'disconnected':
        for y in range(10, 20): tile(10, y)
        tile(10, 10, 0xc6); tile(80, 80)
    elif name == 'edges':
        for offset in range(16):
            tile(0, offset); tile(offset, 0); tile(127, 127-offset); tile(127-offset, 127)
        tile(0, 0, 0xc6); tile(127, 127, 0xc9)
        tile(0, 127); tile(127, 0)
    elif name == 'two-sources':
        for y in range(20, 101): tile(50, y)
        tile(50, 20, 0xc9); tile(50, 100, 0xc9)
    elif name == 'multitile-source':
        for x in range(60, 64):
            for y in range(60, 64): tile(x, y, 0xc9)
        for y in range(64, 76): tile(63, y)
    elif name in ('wind-solar', 'weather-extremes'):
        for y in range(60, 68): tile(64, y)
        tile(64, 63, 0xc8); tile(64, 64, 0xcc)
        seed = 0xf01bf641
        if name == 'weather-extremes': weather_b = weather_c = 255
    elif name in ('dense-ring', 'sparse-wall-ring'):
        for x in range(128):
            for y in range(128):
                tile(x, y, bits=0x15 if name == 'sparse-wall-ring' and (x+2*y)%7 == 0 else 0x95)
        tile(64, 64, 0xc6)
    elif name == 'diagonal':
        tile(64, 64, 0xc6); tile(65, 65)
    elif name == 'wire-crossing':
        for offset in range(-15, 16):
            tile(64, 64+offset, 0x1d); tile(64+offset, 64, 0x1d)
        tile(64, 49, 0xc6)
        for x, y in ((49,64),(79,64),(64,79)): tile(x,y)
    elif name == 'zero-wind':
        tile(64,64,0xc8,height=0); tile(64,65)
        weather_b = 0
    else:
        raise ValueError('unknown power fixture')
    return building, flags, altitude, policy, seed, weather_b, weather_c


def function_instructions(pe, entry):
    decoder = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    result = set()
    for instruction in decoder.disasm(pe.get_data(entry - 0x400000, 512), entry):
        result.add(instruction.address)
        if instruction.mnemonic == 'ret': return result
    raise ValueError(f'no bounded return for helper {entry:08X}')


def capture(pe, name):
    building, flags, altitude, policy, seed, weather_b, weather_c = fixture(name)
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(0x400000, 0x200000); cpu.mem_write(0x400000, pe.get_memory_mapped_image())
    cpu.mem_map(0x2000000, 0x10000)
    for base, data in ((BUILDING,building),(FLAGS,flags),(ALTITUDE,altitude)):
        cpu.mem_map(base, len(data)); cpu.mem_write(base, bytes(data))
    for row in range(128):
        for table, base, stride in ((0x4b50f0,BUILDING,128),(0x4b3710,FLAGS,128),(0x4b3a10,ALTITUDE,256)):
            put(cpu,table+row*4,base+row*stride)
    put(cpu,0x4b3640,policy); put(cpu,0x4b3a0c,weather_b,1); put(cpu,0x4b3fd4,weather_c,1)
    put(cpu,TLS+20,seed); put(cpu,STACK,STOP)
    cpu.reg_write(UC_X86_REG_ESP,STACK)
    thunks = (0x4020bd,0x401942,0x401483,0x4023ec,0x402f13)
    allowed = set(thunks)
    for entry in (0x40f2a6,0x40f2cc,0x40f32c,0x44890d,0x479d15):
        allowed.update(function_instructions(pe,entry))
    if [resolve(pe,entry) for entry in thunks] != [0x458250,0x44890d,0x40f2a6,0x40f32c,0x40f2cc]:
        raise ValueError('unexpected original power call binding')
    instructions = draws = roots = drops = max_pending = 0
    remaining_budgets = []

    def instruction(machine,address,size,data):
        nonlocal instructions, draws, roots, drops, max_pending
        instructions += 1
        if address == 0x47f4ab:
            sp = machine.reg_read(UC_X86_REG_ESP)
            target = u32(machine,sp)
            machine.reg_write(UC_X86_REG_EAX,TLS)
            machine.reg_write(UC_X86_REG_ESP,sp+4)
            machine.reg_write(UC_X86_REG_EIP,target)
            return
        if not (0x458117 <= address < 0x458212 or 0x458250 <= address < 0x4587c9 or address in allowed):
            raise RuntimeError(f'power escaped at {address:08X}')
        if address == 0x479d15: draws += 1
        if address == 0x458250: roots += 1
        if address == 0x4587bd: remaining_budgets.append(machine.reg_read(UC_X86_REG_EBX))
        if address == 0x40f2cc:
            head = struct.unpack('<H',machine.mem_read(0x4b5508,2))[0]
            tail = struct.unpack('<H',machine.mem_read(0x4b3024,2))[0]
            max_pending = max(max_pending,(tail-head)&511)
            if (tail+1)&511 == head: drops += 1
        if address == 0x4583c6 and machine.reg_read(UC_X86_REG_ECX) == 0:
            raise RuntimeError('fixture reached undefined native solar divisor')

    def written(machine,access,address,size,value,data):
        if not ((0x2006000 <= address and address+size <= 0x2009000) or
                (FLAGS <= address and address+size <= FLAGS+16384) or
                (0x4b4068 <= address and address+size <= 0x4b5068) or
                (address in (0x4b5508,0x4b3024) and size == 2) or
                (address in (0x4b3650,0x4b1fb0,TLS+20) and size == 4)):
            raise RuntimeError(f'unexpected native power write {address:08X}/{size}')

    cpu.hook_add(UC_HOOK_CODE,instruction); cpu.hook_add(UC_HOOK_MEM_WRITE,written)
    cpu.emu_start(ENTRY,STOP,count=30000000)
    if cpu.reg_read(UC_X86_REG_EIP) != STOP or cpu.reg_read(UC_X86_REG_ESP) != STACK+4:
        raise RuntimeError('power exceeded instruction/stack bounds')
    after = bytes(cpu.mem_read(FLAGS,16384))
    capacity, metric, seed_after = u32(cpu,0x4b1fb0),u32(cpu,0x4b3650),u32(cpu,TLS+20)
    checksum = 2166136261
    for byte in struct.pack('<III',capacity,metric,seed_after)+after:
        checksum = ((checksum^byte)*16777619)&0xffffffff
    result = {'name':name,'input_sha256':hashlib.sha256(building+flags+altitude+struct.pack('<IIBB',policy,seed,weather_b,weather_c)).hexdigest(),
              'capacity':capacity,'native_metric':metric,'seed_after':seed_after,'draws':draws,
              'root_calls':roots,'remaining_budgets':remaining_budgets,'queue_drops':drops,'max_pending_before_push':max_pending,
              'powered_tiles':sum(bool(value&0x40) for value in after),
              'visited_tiles_remaining':sum(bool(value&8) for value in after),
              'output_fnv1a':f'{checksum:08X}','instructions':instructions}
    return result, after


def run(exe,out,names=None):
    names = NAMES if names is None else tuple(names)
    if not names or any(name not in NAMES for name in names): raise ValueError('unknown or empty power fixture selection')
    exe,out = exe.resolve(),out.resolve()
    if not out.is_relative_to(Path('work/m1').resolve()): raise ValueError('power references must stay under work/m1')
    target = out/'power.json'
    targets = [target, *(out/(name+'.xbit.bin') for name in NAMES)]
    if any(path.resolve() == exe or (path.exists() and path.samefile(exe)) for path in targets):
        raise ValueError('reference cannot overwrite supplied executable')
    payload = exe.read_bytes()
    if hashlib.sha256(payload).hexdigest() != HASH: raise ValueError('unsupported original executable SHA-256')
    pe = pefile.PE(data=payload)
    results,outputs = [],[]
    for name in names:
        result,after = capture(pe,name)
        if (result,after) != capture(pe,name): raise AssertionError('repeated native power differs')
        results.append(result); outputs.append(after)
        print(json.dumps(result),flush=True)
    report = {'exe_sha256':HASH,'entry':f'{ENTRY:08X}','substitutions':['0047F4AB returns scratch CRT TLS pointer'],
              'scope':'complete power rebuild, native traversal/ring/CRT; no Windows integration',
              'packed_output_bytes':16396,'cases':results}
    out.mkdir(parents=True,exist_ok=True)
    for name,data in zip(names,outputs): (out/(name+'.xbit.bin')).write_bytes(data)
    target.write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--exe',type=Path,required=True); parser.add_argument('--out',type=Path,required=True)
    parser.add_argument('--case',choices=NAMES,action='append',help='Select fixtures; repeat for multiple cases. Default: all.')
    args = parser.parse_args(); run(args.exe,args.out,args.case)
