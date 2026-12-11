"""Execute complete native combined statistics0045AD35, with original tables.

No calls, table values, coverage writes, random outputs or intermediate maps
are substituted. Explicit prior layers and full scratch seed are fixture inputs.
"""
import argparse
import hashlib
import json
from pathlib import Path
import struct

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EIP, UC_X86_REG_ESP

from probe_win32_dispatch import HASH, put, resolve
from probe_win32_power import function_instructions

ENTRY, STOP, STACK = 0x45ad35, 0x200f000, 0x2008000
SCRATCH, ACCOUNTS = 0x3100000, 0x3110000
PLANES = (('XBLD',0x4b50f0,128),('XZON',0x4b2df0,128),('XBIT',0x4b3710,128),
          ('XTER',0x4b2b58,128),('XTRF',0x4b3540,64),('XPLT',0x4b3428,64),
          ('XVAL',0x4b3ca8,64),('XCRM',0x4b30d8,64),('XPLC',0x4b2030,32),
          ('XFIR',0x4b3678,32),('XPOP',0x4b3048,32),('XROG',0x4b3c28,32))
OUTPUTS = ('XBIT','XPLT','XVAL','XCRM','XPLC','XFIR','XPOP','XROG')
SCALARS = ((0x4b5510,4),(0x4b3040,4),(0x4b4054,4),(0x4b4058,2),(0x4b405c,2),(0x4b1fb4,2))
VARIANTS = tuple(range(37))


def fnv(data):
    result=2166136261
    for value in data:result=((result^value)*16777619)&0xffffffff
    return f'{result:08X}'


def fixture(variant):
    if variant==36:
        from cityfile import parse_city,rle_decode
        city=Path('work/win95/DEMOCITY.SC2');payload=city.read_bytes()
        if hashlib.sha256(payload).hexdigest()!='9c4c6e3698c6c3754c8add96bceb9514f6ae03da77475b07d6c27ab59fe42da4':
            raise ValueError('unsupported demo city SHA-256')
        _,chunks=parse_city(city);decoded={}
        for chunk in chunks:
            offset=chunk['offset']+8;raw=payload[offset:offset+chunk['size']]
            decoded[chunk['id']]=raw if chunk['stored']=='raw' else rle_decode(raw)
        words=struct.unpack('>1200I',decoded['MISC'])
        signed16=lambda v:struct.unpack('<h',struct.pack('<H',v&65535))[0]
        signed32=lambda v:struct.unpack('<i',struct.pack('<I',v))[0]
        config=struct.pack('<IhHiih',words[1000],signed16(words[1037]),words[1043]&65535,
            signed32(words[615]),signed32(words[642]),signed16(words[1039]))
        return {name:bytearray(decoded[name]) for name,_,_ in PLANES},bytes(32768),config
    if variant>=8:
        base=0 if variant in (24,25) else 5 if variant in (16,26,27,28,33) else 1
        planes,seed,packed=fixture(base)
        config=list(struct.unpack('<IhHiih',packed))
        if variant in (8,9,10,11):config[0]={8:0x80000,9:0x800,10:0x10,11:4}[variant]
        elif variant==12:config[1]=1
        elif variant==13:config[2]=0
        elif variant==14:config[3]=0
        elif variant==15:config[4]=0
        elif variant==16:
            for i,tile in enumerate(planes['XBLD']):
                if tile==0xd2:planes['XBIT'][i]&=0xbf
        elif variant==17:
            for i,tile in enumerate(planes['XBLD']):
                if tile==0xd3:planes['XZON'][i]&=0x7f
        elif variant in (18,19,20,21,23):
            name={18:'XTRF',19:'XPLT',20:'XCRM',21:'XPOP',23:'XROG'}[variant]
            planes[name][:]=bytes(len(planes[name]))
        elif variant==22:
            planes['XPLC'][:]=bytes(1024);planes['XFIR'][:]=bytes(1024)
        elif variant in (24,25):planes['XTRF' if variant==24 else 'XPLT'][5*64+7]=255
        elif variant==26:planes['XBIT'][19*128+25]|=4
        elif variant==27:planes['XBIT'][18*128+24]|=0x10
        elif variant==28:planes['XTER'][19*128+25]=1
        elif variant in (29,30,31,32):
            for i in range(16384):planes['XZON'][i]=(planes['XZON'][i]&0xf0)|{29:5,30:6,31:3,32:1}[variant]
        elif variant==33:
            planes['XZON'][18*128+24]=0;planes['XZON'][19*128+25]=3
        elif variant==34:
            for i in range(16384):planes['XBLD'][i]=(planes['XBLD'][i]+1)&255
        elif variant==35:seed=bytes(32768)
        else:raise ValueError('unknown fixture')
        return planes,seed,struct.pack('<IhHiih',*config)
    planes={name:bytearray(width*width) for name,_,width in PLANES}
    for p,(name,_,width) in enumerate(PLANES):
        if variant in (1,2,3,4,7):
            for x in range(width):
                for y in range(width):planes[name][x*width+y]=(x*13+y*7+p*29)&255
    if variant in (5,6):
        for name in ('XPLC','XFIR','XPOP','XROG'):planes[name][:]=bytes([255])*1024
        # Adjacent powered/unpowered stations, strict source borders, all zone classes.
        for x,y,tile,bits,zone in [(1,1,0xd2,0x40,0x80),(2,2,0xd2,0,0x80),
                (126,126,0xd3,0x40,0x80),(0,64,0xd2,0x40,0x80),(127,64,0xd3,0x40,0x80)]:
            i=x*128+y;planes['XBLD'][i]=tile;planes['XBIT'][i]=bits;planes['XZON'][i]=zone
        for zone in range(1,8):
            x,y=10+zone*8,18+zone*6;i=x*128+y
            planes['XBLD'][i]=0x70+zone*3;planes['XZON'][i]=zone
        planes['XBLD'][64*128+64]=5
    # All full scratch cells matter: even those outside the final64x64 write view.
    seed=b''.join(struct.pack('<H',(i*73+variant*32760)&65535) for i in range(16384))
    policy=0x80814 if variant in (2,7) else 0
    modifier=-32762 if variant==4 else 32767 if variant==3 else 0
    predicate=0xffff if variant==3 else 1
    police=0 if variant==6 else 0x7fffffff if variant==3 else -1 if variant==7 else 33
    fire=0 if variant==6 else -0x80000000 if variant==3 else -100 if variant==7 else 66
    strength=-32768 if variant==3 else -1
    config=struct.pack('<IhHiih',policy,modifier,predicate,police,fire,strength)
    return planes,seed,config


def capture(pe,variant,passes=1):
    planes,seed,config=fixture(variant)
    policy,modifier,predicate,police,fire,strength=struct.unpack('<IhHiih',config)
    cpu=Uc(UC_ARCH_X86,UC_MODE_32)
    cpu.mem_map(0x400000,0x200000);cpu.mem_write(0x400000,pe.get_memory_mapped_image())
    cpu.mem_map(0x2000000,0x10000);cpu.mem_map(SCRATCH,0x8000);cpu.mem_write(SCRATCH,seed)
    cpu.mem_map(ACCOUNTS,0x1000);put(cpu,0x4b50cc,ACCOUNTS)
    put(cpu,ACCOUNTS+0x294,police);put(cpu,ACCOUNTS+0x304,fire)
    mapped={}
    for n,(name,table,width) in enumerate(PLANES):
        base=0x3000000+n*0x10000;mapped[name]=base
        cpu.mem_map(base,(width*width+4095)&~4095);cpu.mem_write(base,bytes(planes[name]))
        for row in range(width):put(cpu,table+row*4,base+row*width)
    for row in range(128):put(cpu,0x4b52f8+row*4,SCRATCH+row*256)
    put(cpu,0x4b3640,policy);put(cpu,0x4b2028,modifier,2);put(cpu,0x4b3fdc,predicate,2);put(cpu,0x4b2ddc,strength,2)
    for address,size in SCALARS:put(cpu,address,0xdeadbeef,size)
    put(cpu,STACK,STOP);cpu.reg_write(UC_X86_REG_ESP,STACK)
    bindings={0x401942:0x44890d,0x4011a4:0x45be68,0x401b86:0x45be03}
    if not all(resolve(pe,a)==b for a,b in bindings.items()):raise ValueError('unexpected call binding')
    allowed=set(bindings)
    for entry in (0x44890d,0x45be03):allowed.update(function_instructions(pe,entry))
    instructions=station_calls=0
    writable=[(SCRATCH,SCRATCH+0x8000)]+[(mapped[n],mapped[n]+len(planes[n])) for n in OUTPUTS]

    def instruction(machine,address,size,data):
        nonlocal instructions,station_calls
        instructions+=1
        if not (0x45ad35<=address<0x45baa7 or 0x45be68<=address<0x45c134 or address in allowed):
            raise RuntimeError(f'statistics escaped at {address:08X}')
        if address==0x45be68:station_calls+=1

    def written(machine,access,address,size,value,data):
        if not ((0x2006000<=address and address+size<=0x2009000) or
                any(a<=address and address+size<=b for a,b in writable) or (address,size) in SCALARS):
            raise RuntimeError(f'unexpected statistics write {address:08X}/{size}')

    cpu.hook_add(UC_HOOK_CODE,instruction);cpu.hook_add(UC_HOOK_MEM_WRITE,written)
    for _ in range(passes):
        put(cpu,STACK,STOP);cpu.reg_write(UC_X86_REG_ESP,STACK)
        cpu.emu_start(ENTRY,STOP,count=20000000)
        if cpu.reg_read(UC_X86_REG_EIP)!=STOP or cpu.reg_read(UC_X86_REG_ESP)!=STACK+4:
            raise RuntimeError('statistics instruction/stack limit')
    output=b''.join(bytes(cpu.mem_read(a,n)) for a,n in SCALARS)+bytes(cpu.mem_read(SCRATCH,32768))
    outputs={name:bytes(cpu.mem_read(mapped[name],len(planes[name]))) for name in OUTPUTS}
    output+=b''.join(outputs.values())
    for name in set(planes)-set(OUTPUTS):
        if bytes(cpu.mem_read(mapped[name],len(planes[name])))!=planes[name]:raise AssertionError('read-only input mutated')
    return {'variant':variant,'input_sha256':hashlib.sha256(b''.join(planes.values())+seed+config).hexdigest(),
            'output_fnv1a':fnv(output),'plane_fnv1a':{name:fnv(data) for name,data in outputs.items()},
            'scalars':{f'{a:08X}':int.from_bytes(cpu.mem_read(a,n),'little') for a,n in SCALARS},
            'station_calls':station_calls,'instructions':instructions},output


def run(exe,out,variants=None,passes=1):
    if passes not in (1,2):raise ValueError("passes must be1 or2")
    variants=VARIANTS if variants is None else tuple(variants)
    if not variants or any(i not in VARIANTS for i in variants):raise ValueError("unknown fixture selection")
    exe,out=exe.resolve(),out.resolve()
    if not out.is_relative_to(Path('work/m1').resolve()):raise ValueError('references must stay under work/m1')
    targets=[out/'statistics.json',*(out/f'{i}.bin' for i in variants)]
    if any(p.resolve()==exe or (p.exists() and p.samefile(exe)) for p in targets):raise ValueError('cannot overwrite executable')
    payload=exe.read_bytes()
    if hashlib.sha256(payload).hexdigest()!=HASH:raise ValueError('unsupported executable SHA-256')
    pe=pefile.PE(data=payload);results=[];outputs=[]
    for variant in variants:
        result,output=capture(pe,variant,passes)
        if (result,output)!=capture(pe,variant,passes):raise AssertionError('native repeat differs')
        results.append(result);outputs.append(output);print(json.dumps(result),flush=True)
    out.mkdir(parents=True,exist_ok=True)
    for target,data in zip(targets[1:],outputs):target.write_bytes(data)
    report={'exe_sha256':HASH,'entry':f'{ENTRY:08X}','substitutions':[],
            'input_packing':'PLANES order then full scratch then <IhHiih> policy,pollution modifier,water predicate,police rate,fire rate,police modifier',
            'scalar_packing':[[f'{a:08X}',n] for a,n in SCALARS],
            'output_packing':['scalars in listed order','scratch32768',*OUTPUTS],
            'scope':'complete native statistics, coverage, tables and scratch lifecycle; no session/ticks',
            'passes':passes,'cases':results}
    targets[0].write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8')


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--exe',type=Path,required=True);parser.add_argument('--out',type=Path,required=True)
    parser.add_argument('--case',type=int,choices=VARIANTS,action='append')
    parser.add_argument('--passes',type=int,choices=(1,2),default=1)
    args=parser.parse_args();run(args.exe,args.out,args.case,args.passes)
