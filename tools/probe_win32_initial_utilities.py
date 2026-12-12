"""Execute complete original004292BA: counters, power, water, terrain, bonds.

Explicit scratch and CRT inputs; only the CRT TLS accessor is adapted.
No service, queue, terrain, random result or initial-load counter is substituted.
"""
import argparse
import hashlib
import json
from pathlib import Path
import struct

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_ESP

from probe_win32_dispatch import HASH, put, resolve, u32
from probe_win32_power import function_instructions

ENTRY, STOP, STACK, TLS = 0x4292ba, 0x200f000, 0x2008000, 0x2001000
SCRATCH, COUNTS = 0x3100000, 0x3110000
PLANES = ((0x4b50f0,0x3000000,128), (0x4b3710,0x3010000,128),
          (0x4b3a10,0x3020000,256), (0x4b2df0,0x3030000,128),
          (0x4b2b58,0x3040000,128), (0x4b3200,0x3050000,128))
SCALARS = ((0x4b50d8,2),(0x4b11a0,4),(0x4b11a4,4),(0x4b1200,4),
           (0x4b1fb0,4),(0x4b3650,4),(0x4b1fac,4),(0x4b50b8,4),
           (0x4b3fdc,2),(0x4b1fb4,2),(0x4d0540,2),(0x4b3000,4),(0x4b1fa8,2))


def fixture(variant):
    building,flags,altitude,zones,terrain,text = [bytearray(n) for n in (16384,16384,32768,16384,16384,16384)]
    flags[:]=bytes([0x9b])*16384
    # Distinct explicit seeds also test signed16 wrap and untouched scratch cells.
    scratch=b''.join(struct.pack('<H',(i*73+variant*32760)&65535) for i in range(16384))
    counts=bytearray(512);struct.pack_into('<h',counts,0x1e8,(0,4,-4,32767)[variant])
    bonds=() if variant==0 else (-32768,32767,-3,9) if variant<3 else tuple(i*1000-24500 for i in range(50))
    if variant:
        for y in range(50,80):
            i=64*128+y;building[i]=0x70;flags[i]=0xba
        building[64*128+64]=0xdc;building[64*128+65]=0xeb;building[64*128+66]=0xf4
        flags[64*128+65]=0xfa
        if variant!=2:building[64*128+50]=0xc6
        if variant==3:
            building[64*128+50]=0xc8;building[64*128+51]=0xcc
            struct.pack_into('<H',altitude,(64*128+50)*2,31)
        # Cover all building IDs with mixed XTXT markers.
        for tile in range(256):
            i=10*128+tile%128 if tile<128 else 11*128+tile%128
            building[i]=tile;text[i]=0xfa if tile%3 else 0xf9
            terrain[i]=tile%17;zones[i]=tile%16
        for y in (63,64,65):flags[63*128+y]=0x9c
    return [building,flags,altitude,zones,terrain,text],scratch,counts,bonds


def capture(pe,variant,supplied=None,crt_seed=1):
    planes,seed,counts,bonds=fixture(variant) if supplied is None else supplied
    cpu=Uc(UC_ARCH_X86,UC_MODE_32)
    cpu.mem_map(0x400000,0x200000);cpu.mem_write(0x400000,pe.get_memory_mapped_image())
    cpu.mem_map(0x2000000,0x10000);cpu.mem_map(SCRATCH,0x8000);cpu.mem_write(SCRATCH,seed)
    cpu.mem_map(COUNTS,0x1000);cpu.mem_write(COUNTS,bytes(counts));put(cpu,0x4b30c8,COUNTS)
    for (table,base,stride),data in zip(PLANES,planes):
        cpu.mem_map(base,len(data));cpu.mem_write(base,bytes(data))
        for row in range(128):put(cpu,table+row*4,base+row*stride)
    for row in range(128):put(cpu,0x4b52f8+row*4,SCRATCH+row*256)
    put(cpu,0x4b3640,0x10000 if variant==3 else 0)
    put(cpu,0x4b3a0c,6,1);put(cpu,0x4b3fd4,15,1);put(cpu,0x4b3418,4,2);put(cpu,0x4b202c,variant,2)
    put(cpu,0x4b50e8,len(bonds))
    for n,value in enumerate(bonds):put(cpu,0x4b2af0+n*2,value,2)
    for address,size in SCALARS:put(cpu,address,0xdeadbeef,size)
    put(cpu,TLS+20,crt_seed);put(cpu,STACK,STOP);cpu.reg_write(UC_X86_REG_ESP,STACK)
    bindings={0x402784:0x458117,0x401d11:0x454f2e,0x4020bd:0x458250,
              0x40178a:0x45539d,0x401942:0x44890d,0x401483:0x40f2a6,
              0x4023ec:0x40f32c,0x402f13:0x40f2cc}
    if not all(resolve(pe,a)==b for a,b in bindings.items()):raise ValueError("unexpected native call binding")
    allowed=set(bindings)
    for entry in (0x40f2a6,0x40f2cc,0x40f32c,0x44890d,0x479d15):allowed.update(function_instructions(pe,entry))
    ranges=((ENTRY,0x42955c),(0x458117,0x458212),(0x458250,0x4587c9),
            (0x454f2e,0x4552ba),(0x45539d,0x455b65))
    instructions=draws=0;calls=[]

    def instruction(machine,address,size,data):
        nonlocal instructions,draws
        instructions+=1
        if address==0x47f4ab:
            sp=machine.reg_read(UC_X86_REG_ESP);target=u32(machine,sp)
            machine.reg_write(UC_X86_REG_EAX,TLS);machine.reg_write(UC_X86_REG_ESP,sp+4)
            machine.reg_write(UC_X86_REG_EIP,target);return
        if address not in allowed and not any(a<=address<b for a,b in ranges):raise RuntimeError(f'escaped at {address:08X}')
        if address in (0x458117,0x454f2e,0x429351):calls.append(f'{address:08X}')
        if address==0x479d15:draws+=1

    def written(machine,access,address,size,value,data):
        if not ((0x2006000<=address and address+size<=0x2009000) or
                (0x3010000<=address and address+size<=0x3014000) or
                (SCRATCH<=address and address+size<=SCRATCH+0x8000) or
                (0x4b4068<=address and address+size<=0x4b5068) or
                (address in (0x4b5508,0x4b3024) and size==2) or
                (address==TLS+20 and size==4) or (address,size) in SCALARS):
            raise RuntimeError(f'unexpected write {address:08X}/{size}')

    cpu.hook_add(UC_HOOK_CODE,instruction);cpu.hook_add(UC_HOOK_MEM_WRITE,written)
    cpu.emu_start(ENTRY,STOP,count=40000000)
    if cpu.reg_read(UC_X86_REG_EIP)!=STOP or cpu.reg_read(UC_X86_REG_ESP)!=STACK+4:raise RuntimeError('instruction/stack limit')
    output=b''.join(bytes(cpu.mem_read(a,n)) for a,n in SCALARS)
    output+=bytes(cpu.mem_read(TLS+20,4))+bytes(cpu.mem_read(SCRATCH,0x8000))+bytes(cpu.mem_read(0x3010000,16384))
    fnv=2166136261
    for byte in output:fnv=((fnv^byte)*16777619)&0xffffffff
    inputs=b''.join(planes)+seed+counts+b''.join(struct.pack('<h',v) for v in bonds)
    return {'variant':variant,'input_sha256':hashlib.sha256(inputs).hexdigest(),'output_fnv1a':f'{fnv:08X}',
            'scalars':{f'{a:08X}':int.from_bytes(cpu.mem_read(a,n),'little') for a,n in SCALARS},
            'seed_after':u32(cpu,TLS+20),'draws':draws,'calls':calls,'instructions':instructions},output


def run(exe,out):
    exe,out=exe.resolve(),out.resolve()
    if not out.is_relative_to(Path('work/m1').resolve()):raise ValueError('references must stay under work/m1')
    targets=[out/'initial-utilities.json',*(out/f'{i}.bin' for i in range(4))]
    if any(p.resolve()==exe or (p.exists() and p.samefile(exe)) for p in targets):raise ValueError('cannot overwrite executable')
    payload=exe.read_bytes()
    if hashlib.sha256(payload).hexdigest()!=HASH:raise ValueError('unsupported executable SHA-256')
    pe=pefile.PE(data=payload);results=[];outputs=[]
    for variant in range(4):
        result,output=capture(pe,variant)
        if (result,output)!=capture(pe,variant):raise AssertionError('native repeat differs')
        results.append(result);outputs.append(output);print(json.dumps(result),flush=True)
    out.mkdir(parents=True,exist_ok=True)
    for target,data in zip(targets[1:],outputs):target.write_bytes(data)
    report={'exe_sha256':HASH,'entry':f'{ENTRY:08X}','substitutions':['0047F4AB returns scratch CRT TLS pointer'],
            'scope':'complete004292BA; explicit scratch; no recount/graph/availability/labels',
            'input_sha256_scope':'planes in PLANES order, scratch, counts, signed16 bonds; excludes configuration below',
            'configuration':{'weather_b':6,'weather_c':15,'water_level':4,'crt_seed':1,'rotation':'variant','policy':'0x10000 for variant3, else0'},
            'scalar_packing':[[f'{a:08X}',n] for a,n in SCALARS],
            'output_packing':'scalars in listed order, CRT seed u32, scratch32768 bytes, XBIT16384 bytes',
            'cases':results}
    targets[0].write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8')


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--exe',type=Path,required=True);parser.add_argument('--out',type=Path,required=True)
    args=parser.parse_args();run(args.exe,args.out)
