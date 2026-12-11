"""Plant route through0044A2B1, real origin/CRT/dirty/tile writers.

Graphics, entry entity dirty (inactive slot), postlude tile dirty and redraw are
explicit boundaries with separate references. Waits inject specified post-wait
snapshots; this proves wrapper cached/live lifetimes, not timer-handler parity.
Synthetic footprint/metric tables are supplied consistently to native and C++.
"""
import argparse, hashlib, json, struct
from pathlib import Path
import pefile
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_EAX,UC_X86_REG_ECX,UC_X86_REG_EIP,UC_X86_REG_ESP
from probe_win32_dispatch import HASH,put,u32,resolve
from probe_win32_census_history import words,fnv
from probe_win32_terrain import setup,interval,BUILD,FLAGS,ZONES,COUNTS,SECTORS,WRITE,WRITE_END
from probe_win32_power import function_instructions

TLS,VIEW,ACTIVE,STACK,STOP=0x2001000,0x2002000,0x2003000,0x2008000,0x200f000
TEXT,TERRAIN,ALTM,METRICS=(0x3050000+i*0x10000 for i in range(4))


def execute(pe,case,fill):
    zoom=case%3;animated=(case//3)%2;water=(case//6)%2;building=0xc9+case//12 if case<84 else 0xfe
    grid=bytearray(16384)
    for dx in range(4):
        for dy in range(4):grid[(17+dx)*128+29-dy]=building
    flags=bytearray(16384);flags[17*128+29]=4 if water else 0
    cpu=setup(pe,grid,flags,bytearray(16384))
    for address in (TEXT,TERRAIN,ALTM,METRICS):cpu.mem_map(address,0x10000)
    for pointers,base,stride in ((0x4b3200,TEXT,128),(0x4b2b58,TERRAIN,128),(0x4b3a10,ALTM,256)):
        cpu.mem_write(pointers,words([base+i*stride for i in range(128)]))
    cpu.mem_write(ALTM,struct.pack('<H',3|(9<<5))*16384)
    cpu.mem_write(0x4d0548,struct.pack('<h',4)*144);cpu.mem_write(0x4c3f08,struct.pack('<H',0xf0)*16)
    for i in range(1500):put(cpu,METRICS+i*8+4,8,2)
    cpu.mem_write(COUNTS,bytes(512));put(cpu,COUNTS+building*2,16,2)
    cpu.mem_write(SECTORS,bytes(32));cpu.mem_write(STACK-0x2000,bytes([fill])*0x2000)
    for a,v,n in ((0x4b3db8,METRICS,4),(TLS+20,11,4),(VIEW+0x140,zoom,2),
        (ACTIVE+0x140,0,2),(ACTIVE+0x142,1,4),(0x4b3918,100,2),(0x4b391c,200,2),
        (0x4b341c,0,2),(0x4b2dd4,0,2),(0x4d7d48,STOP+16,4)):
        put(cpu,a,v,n)
    cpu.mem_write(0x4b3948,struct.pack('<4i',0,-1000,0,0))
    cpu.mem_write(STACK,words([STOP,17,29,animated]));cpu.reg_write(UC_X86_REG_ESP,STACK);cpu.reg_write(UC_X86_REG_ECX,VIEW)
    allowed=interval(pe,0x44a2b1,0x44bc2d)|interval(pe,0x44c340,0x44c664)|interval(pe,WRITE,WRITE_END)|function_instructions(pe,0x479d15)|function_instructions(pe,0x44c28c)
    boundaries={0x466050:0,0x443c05:0,0x429c65:0,0x471b67:0,0x477937:0,
        0x40af21:8,0x429d06:0,STOP+16:4,0x41ea6f:4,0x44c72d:0,0x42e439:0,0x42dcfb:0}
    frames=[];requests=[];dirty_calls=[];visited=set();sounds=0;draws=0;redraws=0
    def instruction(m,a,n,d):
        nonlocal requests,sounds,draws,redraws
        if 0x401000<=a<0x403000:
            target=resolve(pe,a)
            if target not in boundaries and target not in (WRITE,0x44c340,0x44c28c):raise RuntimeError(f'plant thunk escape {a:08X}')
            visited.add(a);return
        if a==0x479d15:draws+=1
        if a==0x47f4ab:
            sp=m.reg_read(UC_X86_REG_ESP)
            if u32(m,sp)!=0x479d1a:raise RuntimeError('unexpected TLS caller')
            m.reg_write(UC_X86_REG_EAX,TLS);m.reg_write(UC_X86_REG_ESP,sp+4);m.reg_write(UC_X86_REG_EIP,0x479d1a);return
        if a in boundaries:
            sp=m.reg_read(UC_X86_REG_ESP);result=0
            if a==0x466050:result=0x12345678
            elif a==0x477937:result=ACTIVE
            elif a==0x443c05:
                if u32(m,sp+4)&65535:raise RuntimeError('unexpected entry entity')
            elif a==0x471b67:requests.append(tuple(u32(m,sp+i)&65535 for i in (4,8,12,16)))
            elif a==0x41ea6f:
                if u32(m,sp+4)!=504:raise RuntimeError('unexpected sound')
                sounds+=1
            elif a==0x44c72d:
                if u32(m,sp+4)!=100:raise RuntimeError('unexpected wait')
                packet=b''.join(struct.pack('<4H',*r) for r in requests)
                frames.append(dict(request_fnv1a=fnv(packet),crt=u32(m,TLS+20),dirty=list(struct.unpack('<4i',m.mem_read(0x4b3948,16)))))
                requests=[];index=len(frames)
                # Explicit post-wait owner snapshot, not a replacement timer.
                put(m,TLS+20,u32(m,TLS+20)^(0x12345678+index),4)
                put(m,ACTIVE+0x140,index%3,2);put(m,ACTIVE+0x142,index%2,4)
                put(m,VIEW+0x140,(zoom+index)%3,2)
                put(m,0x4b3918,1000+index,2);put(m,0x4b391c,2000+index,2)
                put(m,0x4b394c,-700-index,4)
            elif a==0x42e439:dirty_calls.append(tuple(struct.unpack('<h',m.mem_read(sp+i,2))[0] for i in (4,8)))
            elif a==0x42dcfb:redraws+=1
            m.reg_write(UC_X86_REG_EAX,result);m.reg_write(UC_X86_REG_ESP,sp+4+boundaries[a]);m.reg_write(UC_X86_REG_EIP,u32(m,sp));return
        if a not in allowed:raise RuntimeError(f'plant instruction escape {a:08X}')
        visited.add(a)
    cpu.hook_add(UC_HOOK_CODE,instruction);cpu.emu_start(0x44a2b1,STOP,count=100000)
    if cpu.reg_read(UC_X86_REG_EIP)!=STOP or redraws!=1 or len(frames)!=(4 if animated else 0):raise RuntimeError('incomplete plant removal')
    return dict(case=case,frames=frames,draws=draws,sounds=sounds,crt=u32(cpu,TLS+20),
        build_fnv1a=fnv(cpu.mem_read(BUILD,16384)),dirty_calls=dirty_calls),visited


def run(exe,out):
    exe,out=exe.resolve(),out.resolve();target=out/'plant-removal.json';header=out/'plant_removal_expected.h'
    if not out.is_relative_to(Path('work/m1').resolve())or any(p.is_symlink()or(p.exists()and p.stat().st_nlink!=1)for p in (target,header)):raise ValueError('unaliased output must stay under work/m1')
    if any(p==exe or(p.exists()and p.samefile(exe))for p in (target,header)):raise ValueError('source overwrite')
    raw=exe.read_bytes()
    if hashlib.sha256(raw).hexdigest()!=HASH:raise ValueError('unsupported executable SHA256')
    pe=pefile.PE(data=raw);rows=[];visited=set()
    for case in range(96):
        baseline=None
        for fill in (0,0x5a,0xa5,0xff):
            row,seen=execute(pe,case,fill);again,_=execute(pe,case,fill)
            if row!=again or(baseline is not None and row!=baseline):raise RuntimeError('unstable plant wrapper')
            baseline=row;visited.update(seen)
        rows.append(baseline)
    out.mkdir(parents=True,exist_ok=True);target.write_text(json.dumps(dict(exe_sha256=HASH,scope=__doc__,cases=rows,unique_instructions=len(visited)),indent=2)+'\n',encoding='utf-8')
    header.write_text(header_text(rows),encoding='utf-8')
    print(f'{len(rows)} plant profiles, four fills plus repeat; {len(visited)} instructions')


def header_text(rows):
    lines=['// Generated by probe_win32_plant_removal.py; synthetic resource rules.',
        '#pragma once','struct PlantFrameExpected { unsigned requests,crt; int dirty[4]; };',
        'struct PlantExpected { unsigned crt,build,draws,sounds; PlantFrameExpected frames[4]; };',
        'inline constexpr PlantExpected plantExpected[] = {']
    for r in rows:
        frames=['{0x'+f['request_fnv1a']+'u,'+str(f['crt'])+'u,{'+','.join(map(str,f['dirty']))+'}}'for f in r['frames']]
        lines.append('    {'+str(r['crt'])+'u,0x'+r['build_fnv1a']+'u,'+str(r['draws'])+','+str(r['sounds'])+',{'+','.join(frames)+'}},')
    return '\n'.join(lines+['};',''])


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--exe',type=Path,required=True);p.add_argument('--out',type=Path,required=True);a=p.parse_args();run(a.exe,a.out)
