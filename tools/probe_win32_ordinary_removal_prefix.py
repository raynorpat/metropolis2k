"""Actual0044B256..exclusive0044B2FE removal prefix plus actual004353DD.

Cached original type/resolved coordinates enter a mid-function frame. Frontend
requests are explicit adapters; no wrapper animation, footprint, terrain or
redraw executes. No original lookup tables are exported.
"""
import argparse,hashlib,json,struct
from pathlib import Path
import pefile
from unicorn import UC_HOOK_CODE,UC_HOOK_MEM_WRITE,UC_HOOK_MEM_READ
from unicorn.x86_const import UC_X86_REG_EAX,UC_X86_REG_EBX,UC_X86_REG_ECX,UC_X86_REG_EDX,UC_X86_REG_ESI,UC_X86_REG_EDI,UC_X86_REG_EBP,UC_X86_REG_ESP,UC_X86_REG_EIP
from probe_win32_dispatch import HASH,put,u32,resolve
from probe_win32_census_history import machine
from probe_win32_growth_access import fnv
from probe_win32_terrain import interval

START,END,STACK,FRAME,FRONT,TEXT,MIC=0x44b256,0x44b2fe,0x2008000,0x2008100,0x2003000,0x3000000,0x3010000
CASES=2336
MASKS=(0,0xffffffff,1,2,4,8,0x12345678,0x80000000)
SECTORS=(0,1,0xffff,0x8000,0x1234,0x7fff,0xfffe,0x5555)

def fixture(case):
    if case<256:building=case;text=case*37&255;kind=0xd7;shift=case
    elif case<1280:
        q=case-256;building=0xd7;text=q//4;v=q%4;kind=(0xd7,0,0xd6,0xd7)[v];shift=(0,15,16,255)[v]
    elif case<2304:
        q=case-1280;building=0xd7;text=(51,60,61,200)[q//256];kind=0xd7;shift=q%256
    else:
        q=case-2304;building=(0xf3,0xd0,0xdb,0xff)[q//8];text=255;kind=0;shift=0
    return dict(building=building,text=text,kind=kind,shift=shift,mask=MASKS[case%8],sector=SECTORS[case%8],
        x=17 if building==0xd7 else(-32768 if case%2 else 32767),y=29 if building==0xd7 else(128 if case%2 else -1))

def execute(pe,case,fill,allowed):
    f=fixture(case);cpu=machine(pe);cpu.mem_map(TEXT,0x10000);cpu.mem_map(MIC,0x1000)
    cpu.mem_write(0x4b3200,struct.pack('<128I',*[TEXT+x*128 for x in range(128)]));put(cpu,0x4b3fec,MIC)
    put(cpu,TEXT+29*128+17,200,1);put(cpu,TEXT+17*128+29,f['text'],1);cpu.mem_write(MIC,bytes([0xa5])*1200)
    if 51<=f['text']<=200:put(cpu,MIC+(f['text']-51)*8,f['kind'],1);put(cpu,MIC+(f['text']-51)*8+3,31,1);put(cpu,MIC+(f['text']-51)*8+4,f['shift'],1);put(cpu,MIC+(f['text']-51)*8+5,0,1)
    put(cpu,0x4b6a8c,FRONT);put(cpu,0x4d18b4,f['mask']);put(cpu,0x4b50e0,f['sector'],2)
    put(cpu,0x4b3c10,0xffff,2);put(cpu,0x4b672c,0,2)
    cpu.mem_write(STACK-0x200,bytes([fill])*0x400)
    for off,value in((-0x10,f['building']),(-8,f['x']),(-6,f['y'])):put(cpu,FRAME+off,value,2)
    for i,r in enumerate((UC_X86_REG_EAX,UC_X86_REG_EBX,UC_X86_REG_ECX,UC_X86_REG_EDX,UC_X86_REG_ESI,UC_X86_REG_EDI)):cpu.reg_write(r,(0x12345678+i*0x11111111)^(fill*0x1010101))
    cpu.reg_write(UC_X86_REG_EBP,FRAME);cpu.reg_write(UC_X86_REG_ESP,STACK);events=[];seen=set();adjusted=False;writes=[];reads=[]
    def instruction(m,a,n,data):
        if a in(0x406d3c,0x406d93):
            sp=m.reg_read(UC_X86_REG_ESP);ret=u32(m,sp)
            if m.reg_read(UC_X86_REG_ECX)!=FRONT:raise RuntimeError('prefix frontend owner')
            if a==0x406d3c:
                if ret!=0x435455 or u32(m,sp+4)!=5:raise RuntimeError('prefix mark binding')
                kind,delta=1,8
            else:
                if ret!=0x435462:raise RuntimeError('prefix menu binding')
                kind,delta=2,4
            events.append((kind,u32(m,0x4d18b4)));m.reg_write(UC_X86_REG_ESP,sp+delta);m.reg_write(UC_X86_REG_EIP,ret);return
        if a not in allowed:raise RuntimeError(f'prefix instruction escape {a:08X}')
        seen.add(a)
    def written(m,access,a,n,value,data):
        nonlocal adjusted
        if a==0x4b50e0 and n==2:adjusted=True;writes.append((a,n,value&65535))
        elif a==0x4d18b4 and n==4:writes.append((a,n,value&0xffffffff))
        elif not(STACK-0x200<=a and a+n<=STACK):raise RuntimeError(f'prefix write escape {a:08X}/{n}')
    def read(m,access,a,n,value,data):
        if TEXT<=a<TEXT+0x10000 or MIC<=a<MIC+0x1000:
            if not((TEXT<=a and a+n<=TEXT+16384)or(MIC<=a and a+n<=MIC+1200)):raise RuntimeError('prefix unowned metadata read')
            reads.append((a,n))
        elif not((STACK-0x200<=a and a+n<=STACK)or(a,n)in((FRAME-0x10,2),(FRAME-8,2),(FRAME-6,2),
            (0x4b50e0,2),(0x4b3200+17*4,4),(0x4b3fec,4),(0x4d18b4,4),(0x4b6a8c,4),(0x4b3c10,2),(0x4b672c,2))):
            raise RuntimeError(f'prefix read escape {a:08X}/{n}')
    cpu.hook_add(UC_HOOK_MEM_READ,read)
    cpu.hook_add(UC_HOOK_CODE,instruction);cpu.hook_add(UC_HOOK_MEM_WRITE,written);cpu.emu_start(START,END,count=1000)
    if cpu.reg_read(UC_X86_REG_EIP)!=END or cpu.reg_read(UC_X86_REG_ESP)!=STACK or cpu.reg_read(UC_X86_REG_EBP)!=FRAME:raise RuntimeError('prefix block frame')
    expected_reads=[]
    if f['building']==0xd7:
        expected_reads.append((TEXT+17*128+29,1))
        if 51<=f['text']<=200:
            r=MIC+(f['text']-51)*8;expected_reads.append((r,1))
            if f['kind']==0xd7:expected_reads.append((r+4,1))
    if reads!=expected_reads:raise RuntimeError('prefix reached metadata order')
    special=0x4353dd in seen
    if special!=(f['building']in(0xf3,0xd0,0xdb,0xff)):raise RuntimeError('prefix setter selection')
    packet=bytes(cpu.mem_read(0x4d18b4,4))+bytes(cpu.mem_read(0x4b50e0,2))+bytes((special,len(events)))
    packet+=b''.join(struct.pack('<BI',*e)for e in events+[(0,0)]*(4-len(events)))+bytes((adjusted,))
    if len(packet)!=29:raise RuntimeError('prefix packing')
    return dict(case=case,hash=fnv(packet),events=events,writes=writes,reads=reads),packet,seen

def context(pe):
    allowed=interval(pe,START,END)|interval(pe,0x4353dd,0x435466)
    for thunk,target in((0x401640,0x4353dd),(0x40169f,0x406d3c),(0x4012f8,0x406d93)):
        if resolve(pe,thunk)!=target:raise ValueError('prefix thunk binding')
        allowed.add(thunk)
    return allowed

def run(exe,out):
    exe,out=exe.resolve(),out.resolve();root=Path('work/m1').resolve();targets=[out/'ordinary-removal-prefix.json',out/'ordinary-removal-prefix.bin',out/'ordinary_removal_prefix_expected.h']
    if not out.is_relative_to(root)or any(not p.resolve().is_relative_to(root)or p.is_symlink()or(p.exists()and p.stat().st_nlink!=1)or p==exe or(p.exists()and p.samefile(exe))for p in targets):raise ValueError('unaliased outputs must stay under work/m1')
    raw=exe.read_bytes()
    if hashlib.sha256(raw).hexdigest()!=HASH:raise ValueError('unsupported executable')
    pe=pefile.PE(data=raw);allowed=context(pe);rows=[];packets=[];seen=set()
    for case in range(CASES):
        baseline=None
        for fill in(0,0x5a,0xa5,0xff):
            row,packet,visited=execute(pe,case,fill,allowed);seen.update(visited)
            if baseline is not None and baseline!=(row,packet):raise RuntimeError('prefix fill dependence')
            baseline=row,packet
        rows.append(row);packets.append(packet)
    groups=[fnv(b''.join(packets[i:i+16]))for i in range(0,CASES,16)]
    out.mkdir(parents=True,exist_ok=True);targets[0].write_text(json.dumps(dict(exe_sha256=HASH,scope=__doc__,unique_instructions=len(seen),group_hashes=groups,cases=rows),indent=2)+'\n',encoding='utf-8');targets[1].write_bytes(b''.join(packets))
    targets[2].write_text('// Actual0044B256..exclusive0044B2FE plus004353DD.\n#pragma once\ninline constexpr unsigned ordinaryRemovalPrefixExpected[]={\n'+'\n'.join(hex(v)+'u,'for v in groups)+'\n};\n',encoding='utf-8')
    print(f'{CASES} prefix cases, four fills, {len(seen)} instructions, {len(b"".join(packets))} bytes')

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--exe',type=Path,required=True);p.add_argument('--out',type=Path,required=True);a=p.parse_args();run(a.exe,a.out)
