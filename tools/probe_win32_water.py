"""Execute complete original water rebuild, storage and native traversal queue.

No calls, outputs, queue operations or RNG are substituted. XUND reads trap:
the recovered service routines consume XBIT20, not the underground sprite plane.
"""
import argparse
import hashlib
import json
from pathlib import Path
import struct

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE, UC_HOOK_MEM_WRITE, UC_HOOK_MEM_READ
from unicorn.x86_const import UC_X86_REG_EIP, UC_X86_REG_ESP

from probe_win32_dispatch import HASH, put, resolve, u32
from probe_win32_power import function_instructions

ENTRY, STOP, STACK = 0x454f2e, 0x200f000, 0x2008000
BUILDING, FLAGS, UNDERGROUND, COUNTS = 0x3000000, 0x3010000, 0x3020000, 0x3030000
NAMES = ('no-source','no-source-tank','dry-pump','unpowered-pump','no-pipe-source',
         'sufficient','shortfall','fresh-source','salt-pump','desal-salt','desal-fresh','desal-dry',
         'disconnected','xbit-only','xund-only','water-not-power','pipe-only','pipe-tail',
         'rotation-0','rotation-1','rotation-2','rotation-3','invalid-rotation',
         'tank-stored','tank-unpowered','tank-isolated','refill-49','refill-50','refill-unpowered',
         'multi-tank','multi-source','loop','edges','f4-powered','f4-unpowered',
         'count-f4-3','count-f4-4','count-f4-minus3','count-f4-minus4','count-f4-min',
         'level-negative','level-minimum','negative-cancel','dense-ring','sparse-wall-ring',
         'unpowered-member-pump','unpowered-member-desal','no-pipe-member')


def fixture(name):
    building, flags, underground = bytearray(16384), bytearray([0x9b]*16384), bytearray(16384)
    level, weather, rotation, count = 4, 15, 0, 0

    def node(x,y,value=0x70,bits=0xba):
        index=x*128+y;building[index]=value;flags[index]=bits
        underground[index]=0x10 if bits&0x20 else 0

    def water(x,y,kind):
        index=x*128+y;flags[index]=(flags[index]&0xfa)|kind

    def line():
        for y in range(54,75):node(64,y)
        node(64,64,0xdc,0xfa)

    if name=='no-source':node(64,64)
    elif name=='no-source-tank':node(64,64,0xeb,0xfa);node(64,65)
    elif name.startswith('rotation-') or name=='invalid-rotation':
        for x in range(40,61):node(x,30);node(x,70)
        for y in range(30,71):node(40,y);node(60,y)
        for x,y in ((40,30),(40,70),(60,30),(60,70)):node(x,y,0xdc,0xfa)
        level,weather=0,2;rotation=0xffff if name=='invalid-rotation' else int(name[-1])
    elif name in ('tank-stored','tank-unpowered'):
        for y in range(10,122):node(64,y)
        node(64,64,0xdc,0xfa);node(64,65,0xeb,0xba if name=='tank-unpowered' else 0xfa)
        level=weather=0
    elif name.startswith('refill-'):
        node(64,64,0xdc,0xfa);node(64,65,0xeb,0xaa if name=='refill-unpowered' else 0xea)
        level=0;weather=98 if name=='refill-49' else 100
    elif name=='multi-tank':
        node(64,64,0xdc,0xfa);node(64,65,0xeb,0xea);node(65,64,0xeb,0xea);node(64,66,0xeb,0xfa)
        weather=255
    elif name=='multi-source':
        for y in range(20,101):node(50,y)
        node(50,20,0xdc,0xfa);node(50,100,0xdc,0xfa);level,weather=0,2
    elif name=='loop':
        for x in range(64,69):node(x,64);node(x,68)
        for y in range(64,69):node(64,y);node(68,y)
        node(64,64,0xdc,0xfa);node(66,66)
    elif name=='edges':
        for offset in range(16):node(0,offset);node(offset,0)
        node(0,0,0xdc,0xfa);node(0,127);node(127,0)
    elif name=='negative-cancel':
        for y in range(30,51):node(30,y)
        for y in range(90,101):node(90,y)
        node(30,30,0xdc,0xfa);node(90,90,0xfa,0xfa);water(89,89,5)
        level,weather=-1,0
    elif name in ('dense-ring','sparse-wall-ring'):
        for x in range(128):
            for y in range(128):node(x,y,bits=0x9a if name=='sparse-wall-ring' and (x+2*y)%7==0 else 0xba)
        node(64,64,0xdc,0xfa)
    elif name in ('pipe-only','pipe-tail'):
        for y in range(64,75):node(64,y,0)
        node(64,64,0xdc,0xfa)
        if name=='pipe-tail':node(64,67)
    else:
        line()
        if name=='dry-pump':level=weather=0
        elif name=='unpowered-pump':flags[64*128+64]&=0xbf
        elif name=='no-pipe-source':flags[64*128+64]&=0xdf
        elif name in ('unpowered-member-pump','unpowered-member-desal'):
            node(64,65,0xdc if name=='unpowered-member-pump' else 0xfa,0xba)
            if name=='unpowered-member-desal':
                for y in range(64,67):water(63,y,5)
        elif name=='no-pipe-member':node(64,65,0xdc,0xda);underground[64*128+65]=0x10
        elif name=='shortfall':level,weather=0,4
        elif name in ('fresh-source','salt-pump','desal-salt','desal-fresh'):
            level=weather=0
            if name.startswith('desal-'):node(64,64,0xfa,0xfa)
            for y in range(63,66):water(63,y,5 if name in ('salt-pump','desal-salt') else 4)
        elif name=='desal-dry':node(64,64,0xfa,0xfa);level,weather=31,255
        elif name=='disconnected':flags[64*128+67]&=0xdf
        elif name=='xbit-only':underground[:]=bytes(16384)
        elif name=='xund-only':
            for i in range(16384):flags[i]&=0xdf
        elif name=='water-not-power':
            for i in range(16384):flags[i]&=0x7f
        elif name=='tank-isolated':node(80,80,0xeb,0xda)
        elif name in ('f4-powered','f4-unpowered'):
            level=weather=0;count=4
            for x in (64,65):
                for y in (65,66):node(x,y,0xf4,0xfa if name=='f4-powered' else 0xba)
        elif name.startswith('count-f4-'):
            count={'3':3,'4':4,'minus3':-3,'minus4':-4,'min':-32768}[name[len('count-f4-'):]]
        elif name in ('level-negative','level-minimum'):level,weather=(-1 if name=='level-negative' else -32768),0
        elif name!='sufficient':raise ValueError('unknown water fixture')
    return building,flags,underground,level,weather,rotation,count


def capture(pe,name):
    building,flags,underground,level,weather,rotation,count=fixture(name)
    cpu=Uc(UC_ARCH_X86,UC_MODE_32)
    cpu.mem_map(0x400000,0x200000);cpu.mem_write(0x400000,pe.get_memory_mapped_image())
    cpu.mem_map(0x2000000,0x10000);cpu.mem_map(COUNTS,0x1000)
    for table,base,data in ((0x4b50f0,BUILDING,building),(0x4b3710,FLAGS,flags),(0x4b3dd0,UNDERGROUND,underground)):
        cpu.mem_map(base,0x4000);cpu.mem_write(base,bytes(data))
        for row in range(128):put(cpu,table+row*4,base+row*128)
    put(cpu,0x4b30c8,COUNTS);put(cpu,COUNTS+0x1e8,count,2)
    put(cpu,0x4b3418,level,2);put(cpu,0x4b3fd4,weather,1);put(cpu,0x4b202c,rotation,2)
    put(cpu,STACK,STOP);cpu.reg_write(UC_X86_REG_ESP,STACK)
    thunks=(0x40178a,0x401942,0x401483,0x4023ec,0x402f13)
    allowed=set(thunks)
    if [resolve(pe,entry) for entry in thunks] != [0x45539d,0x44890d,0x40f2a6,0x40f32c,0x40f2cc]:
        raise ValueError('unexpected water call binding')
    for entry in (0x40f2a6,0x40f2cc,0x40f32c,0x44890d):allowed.update(function_instructions(pe,entry))
    instructions=drops=0;roots=[]

    def instruction(machine,address,size,data):
        nonlocal instructions,drops
        instructions+=1
        if not (0x454f2e<=address<0x4552ba or 0x45539d<=address<0x455b65 or address in allowed):
            raise RuntimeError(f'water escaped at {address:08X}')
        if address==0x45539d:
            sp=machine.reg_read(UC_X86_REG_ESP);roots.append([u32(machine,sp+4)&0xffff,u32(machine,sp+8)&0xffff])
        if address==0x40f2cc:
            head=struct.unpack('<H',machine.mem_read(0x4b5508,2))[0]
            tail=struct.unpack('<H',machine.mem_read(0x4b3024,2))[0]
            if (tail+1)&511==head:drops+=1

    def written(machine,access,address,size,value,data):
        if not ((0x2006000<=address and address+size<=0x2009000) or
                (FLAGS<=address and address+size<=FLAGS+16384) or
                (0x4b4068<=address and address+size<=0x4b5068) or
                (address in (0x4b5508,0x4b3024,0x4b3fdc) and size==2) or
                (address in (0x4b50b8,0x4b1fac) and size==4)):
            raise RuntimeError(f'unexpected water write {address:08X}/{size}')

    def read(machine,access,address,size,value,data):
        if (0x4b3dd0<=address<0x4b3fd0) or (UNDERGROUND<=address<UNDERGROUND+16384):
            raise RuntimeError('water unexpectedly read XUND')

    cpu.hook_add(UC_HOOK_CODE,instruction);cpu.hook_add(UC_HOOK_MEM_WRITE,written);cpu.hook_add(UC_HOOK_MEM_READ,read)
    cpu.emu_start(ENTRY,STOP,count=30000000)
    if cpu.reg_read(UC_X86_REG_EIP)!=STOP or cpu.reg_read(UC_X86_REG_ESP)!=STACK+4:
        raise RuntimeError('water exceeded instruction/stack bounds')
    after=bytes(cpu.mem_read(FLAGS,16384))
    supply,metric=u32(cpu,0x4b1fac),u32(cpu,0x4b50b8)
    predicate=struct.unpack('<H',cpu.mem_read(0x4b3fdc,2))[0]
    checksum=2166136261
    for byte in struct.pack('<IIH',supply,metric,predicate)+after:checksum=((checksum^byte)*16777619)&0xffffffff
    return {'name':name,'input_sha256':hashlib.sha256(building+flags+underground+struct.pack('<hBHh',level,weather,rotation,count)).hexdigest(),
            'supply':supply,'native_metric':metric,'capacity_predicate':predicate,'root_order':roots,
            'water_bit_tiles':sum(bool(v&0x10) for v in after),
            'full_tank_tiles':sum(tile==0xeb and bool(v&0x10) for tile,v in zip(building,after)),
            'visited_tiles_remaining':sum(bool(v&8) for v in after),'queue_drops':drops,
            'output_fnv1a':f'{checksum:08X}','instructions':instructions},after


def run(exe,out,names=None):
    names=NAMES if names is None else tuple(names)
    if not names or any(name not in NAMES for name in names):raise ValueError('unknown or empty water fixture selection')
    exe,out=exe.resolve(),out.resolve()
    if not out.is_relative_to(Path('work/m1').resolve()):raise ValueError('water references must stay under work/m1')
    targets=[out/'water.json',*(out/(name+'.xbit.bin') for name in names)]
    if any(path.resolve()==exe or (path.exists() and path.samefile(exe)) for path in targets):raise ValueError('reference cannot overwrite supplied executable')
    data=exe.read_bytes()
    if hashlib.sha256(data).hexdigest()!=HASH:raise ValueError('unsupported original executable SHA-256')
    pe=pefile.PE(data=data);results=[];outputs=[]
    for name in names:
        result,after=capture(pe,name)
        if (result,after)!=capture(pe,name):raise AssertionError('repeated native water differs')
        results.append(result);outputs.append(after);print(json.dumps(result),flush=True)
    report={'exe_sha256':HASH,'entry':f'{ENTRY:08X}','substitutions':[],
            'scope':'complete native water rebuild/storage/queue; XUND reads trap; no Windows integration',
            'packed_output_bytes':16394,'cases':results}
    out.mkdir(parents=True,exist_ok=True)
    for name,data in zip(names,outputs):(out/(name+'.xbit.bin')).write_bytes(data)
    targets[0].write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8')


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--exe',type=Path,required=True);parser.add_argument('--out',type=Path,required=True)
    parser.add_argument('--case',choices=NAMES,action='append')
    args=parser.parse_args();run(args.exe,args.out,args.case)
