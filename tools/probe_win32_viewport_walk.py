"""Capture original surface viewport walks; tile drawing is an explicit boundary.

This proves outer visit order/clipping only, not marker visibility or phase23.
"""
import argparse
import hashlib
import json
from pathlib import Path
import struct
import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_ESP
from probe_win32_census_history import fnv
from probe_win32_dispatch import HASH, put, resolve, u32
from probe_win32_power import function_instructions

ROOTS=(0x431d76,0x430fc2,0x42fc8c)
TILES=(0x431ec7,0x431120,0x4303b7)
STACK,STOP=0x2008000,0x200f000
FILLS=(0,0x5a,0xa5,0xff)
PROFILES=((0,0,(-10000,-10000,10000,10000)),(320,-100,(0,0,640,480)),
    (-32768,32767,(-100,10,100,20)),(32767,-32768,(32767,0,32767,0)),
    (0,0,(0,0,0,0)),(0,0,(100,0,-100,0)),
    (32767,32767,(-100000,-100000,100000,100000)),
    (-32768,-32768,(-100000,-100000,100000,100000)),
    (0,0,(-2147483648,-2147483648,2147483647,2147483647)))


def execute(pe,image,zoom,profile,fill):
    cpu=Uc(UC_ARCH_X86,UC_MODE_32);cpu.mem_map(0x400000,0x200000);cpu.mem_write(0x400000,image)
    cpu.mem_map(0x2000000,0x10000);cpu.mem_write(STACK-0x1000,bytes([fill])*0x2000)
    ox,oy,bounds=PROFILES[profile]
    for a,v in zip((0x4b0908,0x4b090c,0x4b0910,0x4b0914),bounds):put(cpu,a,v)
    put(cpu,0x4b3918,ox,2);put(cpu,0x4b391c,oy,2)
    put(cpu,STACK,STOP);cpu.reg_write(UC_X86_REG_ESP,STACK)
    allowed=function_instructions(pe,ROOTS[zoom]);visits=[];visited=set();noop=0
    def instruction(m,a,n,d):
        nonlocal noop
        target=resolve(pe,a)
        if target in (0x477937,TILES[zoom],0x44890d):
            sp=m.reg_read(UC_X86_REG_ESP)
            if target==TILES[zoom]:
                sx,sy,x,y=struct.unpack('<4I',m.mem_read(sp+4,16))
                if x>=128 or y>=128:raise RuntimeError('tile outside map')
                visits.append((sx&65535,sy&65535,x,y))
            elif target==0x44890d:noop+=1
            m.reg_write(UC_X86_REG_EAX,0)
            m.reg_write(UC_X86_REG_EIP,u32(m,sp));m.reg_write(UC_X86_REG_ESP,sp+4)
            return
        if a not in allowed:raise RuntimeError(f'viewport escape {a:08X}')
        visited.add((a,n))
    def written(m,access,a,n,value,d):
        if not(STACK-0x1000<=a and a+n<=STACK+0x1000) and not(0x4b0908<=a and a+n<=0x4b0918):
            raise RuntimeError(f'viewport write {a:08X}/{n}')
    cpu.hook_add(UC_HOOK_CODE,instruction);cpu.hook_add(UC_HOOK_MEM_WRITE,written)
    cpu.emu_start(ROOTS[zoom],STOP,count=1000000)
    if cpu.reg_read(UC_X86_REG_EIP)!=STOP or cpu.reg_read(UC_X86_REG_ESP)!=STACK+4:raise RuntimeError('viewport completion')
    packet=bytes(cpu.mem_read(0x4b0908,16))+struct.pack('<II',len(visits),noop)+b''.join(struct.pack('<HHBB',*v)for v in visits)
    return dict(zoom=zoom,profile=profile,visits=len(visits),noop_calls=noop,output_fnv1a=fnv(packet)),packet,visited


def run(exe,out):
    exe,out=exe.resolve(),out.resolve()
    if not out.is_relative_to(Path('work/m1').resolve()):raise ValueError('output must stay under work/m1')
    raw=exe.read_bytes()
    if hashlib.sha256(raw).hexdigest()!=HASH:raise ValueError('unsupported PE SHA256')
    targets=[out/'viewport-walk.json',out/'viewport-walk.bin']
    if any(not p.resolve().is_relative_to(Path('work/m1').resolve()) for p in targets):raise ValueError('output target escapes work/m1')
    if any(p==exe or(p.exists()and p.samefile(exe))for p in targets):raise ValueError('source overwrite')
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();rows=[];packets=[];instructions=set()
    for z in range(3):
        for p in range(len(PROFILES)):
            baseline=None
            for fill in FILLS:
                row,packet,seen=execute(pe,image,z,p,fill)
                repeat,again,_=execute(pe,image,z,p,fill)
                if row!=repeat or packet!=again or(baseline is not None and packet!=baseline):raise RuntimeError('unstable viewport capture')
                baseline=packet;rows.append(dict(row,fill=fill));packets.append(packet);instructions.update(seen)
    out.mkdir(parents=True,exist_ok=True);targets[1].write_bytes(b''.join(packets))
    targets[0].write_text(json.dumps(dict(exe_sha256=HASH,scope=__doc__,profiles=PROFILES,
        adapters='current-view getter returns0 (unused); tile functions record four arguments without execution; medium no-op returns',
        packing='adjusted clip4*i32, visit count u32, no-op count u32, visits(sx u16,sy u16,x u8,y u8)',
        cases=rows,unique_instructions=len(instructions),combined_fnv1a=fnv(b''.join(packets))),indent=2)+'\n',encoding='utf-8')
    print(f'{len(rows)} repeated viewport cases; {len(instructions)} instructions; FNV{fnv(b"".join(packets))}')

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--exe',type=Path,required=True);p.add_argument('--out',type=Path,required=True)
    a=p.parse_args();run(a.exe,a.out)
