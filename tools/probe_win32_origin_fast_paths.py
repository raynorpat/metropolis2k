"""Actual0044C340 rotation/corner-free exits with synthetic size-table inputs.

No calls or computations substituted. All zone/corner/rotation reads reject;
these paths return before any such access. Outgoing signed16 size is not a
validated footprint size. Four literal-repeat fills and full frame guards.
"""
import argparse,hashlib,json,struct
from pathlib import Path
import pefile
from unicorn import UC_HOOK_CODE,UC_HOOK_MEM_READ,UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX,UC_X86_REG_EBX,UC_X86_REG_ESI,UC_X86_REG_EDI,UC_X86_REG_EBP,UC_X86_REG_ESP,UC_X86_REG_EIP
from probe_win32_dispatch import HASH,put
from probe_win32_census_history import machine
from probe_win32_growth_access import fnv
from probe_win32_terrain import interval
START,END,STACK,STOP,ARGS=0x44c340,0x44c664,0x2008000,0x200f000,0x2001000
SIZES=(-1,0,1,5)
ROTATIONS=(65535,4,32768,3)
COORDS=((127,127),(0,0),(63,62),(17,29))
CASES=1024

def execute(pe,case,fill,allowed):
    family,tile=divmod(case,256);size=SIZES[family];x,y=COORDS[family];cpu=machine(pe)
    cpu.mem_write(0x4d0548,struct.pack('<144h',*[(-1-i if family==0 else size)for i in range(144)]));cpu.mem_write(0x4c3f08,bytes([0xf0])*32)
    put(cpu,0x4b202c,ROTATIONS[family],2);put(cpu,ARGS,x,2);put(cpu,ARGS+2,y,2)
    cpu.mem_write(STACK-0x200,bytes([fill])*0x200)
    cpu.mem_write(STACK,struct.pack('<4I',STOP,ARGS,ARGS+2,(fill*0x101<<16)|tile));cpu.reg_write(UC_X86_REG_ESP,STACK)
    saved=(UC_X86_REG_EBP,UC_X86_REG_EBX,UC_X86_REG_ESI,UC_X86_REG_EDI);canaries=[(0x12345678+i*0x11111111)^(fill*0x1010101)for i in range(4)]
    for r,v in zip(saved,canaries):cpu.reg_write(r,v)
    seen=set();reads=[];writes=[]
    def instruction(m,a,n,data):
        if a not in allowed:raise RuntimeError(f'origin fast code escape {a:08X}')
        seen.add(a)
    def read(m,access,a,n,value,data):
        if not((STACK-16<=a and a+n<=STACK+16)or(ARGS<=a and a+n<=ARGS+4)or(0x4d0548<=a and a+n<=0x4d0668)):
            raise RuntimeError(f'origin fast reached forbidden read {a:08X}/{n}')
        if 0x4d0548<=a<0x4d0668:reads.append((a,n))
    def written(m,access,a,n,value,data):
        if ARGS<=a and a+n<=ARGS+4:writes.append((a,n,value&((1<<(n*8))-1)))
        elif not(STACK-16<=a and a+n<=STACK):raise RuntimeError('origin fast write escape')
    cpu.hook_add(UC_HOOK_CODE,instruction);cpu.hook_add(UC_HOOK_MEM_READ,read);cpu.hook_add(UC_HOOK_MEM_WRITE,written);cpu.emu_start(START,STOP,count=1000)
    if cpu.reg_read(UC_X86_REG_EIP)!=STOP or cpu.reg_read(UC_X86_REG_ESP)!=STACK+4 or any(cpu.reg_read(r)!=v for r,v in zip(saved,canaries)):raise RuntimeError('origin fast return frame')
    if reads!=([(0x4d0548+(tile-0x70)*2,2)]if tile>=0x70 else[]):raise RuntimeError('origin fast table binding')
    transport=(0x49<=tile<=0x50 or 0x61<=tile<=0x6b)
    expected_writes=[(ARGS,1,x&0xfe),(ARGS+2,2,(y&0xfffe)+1)]if transport else[]
    if writes!=expected_writes:raise RuntimeError('origin fast coordinate write order/width')
    packet=struct.pack('<H',cpu.reg_read(UC_X86_REG_EAX)&65535)+bytes(cpu.mem_read(ARGS,4))
    return dict(case=case,output=list(struct.unpack('<3h',packet)),hash=fnv(packet),table_reads=reads,writes=writes),packet,seen

def run(exe,out):
    exe,out=exe.resolve(),out.resolve();root=Path('work/m1').resolve();targets=[out/'origin-fast-paths.json',out/'origin-fast-paths.bin',out/'origin_fast_paths_expected.h']
    if not out.is_relative_to(root)or any(not p.resolve().is_relative_to(root)or p.is_symlink()or(p.exists()and p.stat().st_nlink!=1)or p==exe or(p.exists()and p.samefile(exe))for p in targets):raise ValueError('unaliased outputs must stay under work/m1')
    raw=exe.read_bytes()
    if hashlib.sha256(raw).hexdigest()!=HASH:raise ValueError('unsupported executable')
    pe=pefile.PE(data=raw);allowed=interval(pe,START,END);rows=[];packets=[];seen=set()
    for case in range(CASES):
        baseline=None
        for fill in(0,0x5a,0xa5,0xff):
            row,packet,visited=execute(pe,case,fill,allowed);seen.update(visited)
            if baseline is not None and baseline!=(row,packet):raise RuntimeError('origin fast fill dependence')
            baseline=row,packet
        rows.append(row);packets.append(packet)
    groups=[fnv(b''.join(packets[i:i+256]))for i in range(0,CASES,256)]
    out.mkdir(parents=True,exist_ok=True);targets[0].write_text(json.dumps(dict(exe_sha256=HASH,scope=__doc__,group_hashes=groups,unique_instructions=len(seen),cases=rows),indent=2)+'\n',encoding='utf-8');targets[1].write_bytes(b''.join(packets))
    targets[2].write_text('// Actual0044C340 corner/rotation-free exits; synthetic size table.\n#pragma once\ninline constexpr unsigned originFastPathsExpected[]={'+','.join(hex(n)+'u'for n in groups)+'};\n',encoding='utf-8')
    print(f'{CASES} origin fast paths, four fills, {len(seen)} instructions')

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--exe',type=Path,required=True);p.add_argument('--out',type=Path,required=True);a=p.parse_args();run(a.exe,a.out)
