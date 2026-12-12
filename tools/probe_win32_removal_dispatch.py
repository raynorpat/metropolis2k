"""Actual0044A2B1 prefix/selection, stopping before each selected route body.

Only bitmap and active-view getters are graphics adapters. Origin, classifier
and inactive entity entry execute. This is selection evidence, not body/paint
parity. Synthetic sizes0..4, all byte IDs and five zone/bridge-shadow patterns.
"""
import argparse,hashlib,json,struct
from pathlib import Path
import pefile
from unicorn import UC_HOOK_CODE,UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX,UC_X86_REG_EBX,UC_X86_REG_ESI,UC_X86_REG_EDI,UC_X86_REG_EBP,UC_X86_REG_ECX,UC_X86_REG_ESP,UC_X86_REG_EIP
from probe_win32_dispatch import HASH,put,u32,resolve
from probe_win32_census_history import machine,words
from probe_win32_growth_access import fnv
from probe_win32_terrain import interval
START,STOP,STACK,VIEW,ACTIVE,TLS=0x44a2b1,0x200f000,0x2009000,0x2002000,0x2003000,0x2001000
ENTITIES,BUILD,ZONES,FLAGS=0x3000000,0x3010000,0x3020000,0x3030000
CASES=5*5*256

def fixture(case):
    group,tile=divmod(case,256);size,pattern=divmod(group,5)
    return dict(tile=tile,size=size,pattern=pattern,zone=0xf0 if pattern<2 else 0,flags=4 if pattern==1 else 2 if pattern==3 else 0,above=pattern>=3,below=2 if pattern==3 else 0)

def context(pe):return set().union(*(interval(pe,a,b)for a,b in((START,0x44bc2d),(0x44c340,0x44c664),(0x4546c0,0x454916),(0x443c05,0x443f8c))))

def execute(pe,case,fill,allowed):
    f=fixture(case);cpu=machine(pe)
    for base in(ENTITIES,BUILD,ZONES,FLAGS):cpu.mem_map(base,0x10000)
    for table,base in((0x4b50f0,BUILD),(0x4b2df0,ZONES),(0x4b3710,FLAGS)):cpu.mem_write(table,words([base+x*128 for x in range(128)]))
    root=64*128+64;put(cpu,BUILD+root,f['tile'],1);put(cpu,ZONES+root,f['zone'],1);put(cpu,FLAGS+root,f['flags'],1);put(cpu,FLAGS+root+1,f['below'],1)
    if f['above']:put(cpu,BUILD+root-1,0x6a,1)
    cpu.mem_write(0x4d0548,struct.pack('<h',f['size'])*144);cpu.mem_write(0x4c3f08,struct.pack('<H',0xf0)*16)
    for a,v,n in((0x4b3034,ENTITIES,4),(0x4b341c,0,2),(0x4b202c,0,2),(VIEW+0x34,0x1001,4),(VIEW+0x140,0,2),(TLS+20,11,4)):put(cpu,a,v,n)
    cpu.mem_write(0x4b3948,struct.pack('<4i',11,22,33,44))
    for a,v in zip((0x4b3a00,0x4b3c24,0x4b2de4,0x4b3420),(1000,1000,0,0)):put(cpu,a,v,2)
    cpu.mem_write(STACK-0x400,bytes([fill])*0x400);cpu.mem_write(STACK,words([STOP,(fill*0x101<<16)|64,(fill*0x101<<16)|64,0]))
    saved=(UC_X86_REG_EBP,UC_X86_REG_EBX,UC_X86_REG_ESI,UC_X86_REG_EDI);canaries=[(0x13572468+i*0x11111111)^(fill*0x1010101)for i in range(4)]
    for r,v in zip(saved,canaries):cpu.reg_write(r,v)
    cpu.reg_write(UC_X86_REG_ESP,STACK);cpu.reg_write(UC_X86_REG_ECX,VIEW)
    route=None;acquires=entities=origins=classifiers=0;seen=set()
    adapters={0x466050,0x477937};stops={0x44a3bd:1,0x44acea:2,0x44b550:3,0x44b7d8:3,0x44afe9:4}
    def instruction(m,a,n,data):
        nonlocal route,acquires,entities,origins,classifiers
        sp=m.reg_read(UC_X86_REG_ESP)
        if a in stops:route=stops[a];m.emu_stop();return
        if a in adapters:
            ret=u32(m,sp)
            if a==0x466050:
                if ret!=0x44a2c5 or m.reg_read(UC_X86_REG_ECX)!=0x1001:raise RuntimeError('dispatch bitmap binding')
                acquires+=1;result=0x12340100
            else:result=ACTIVE
            m.reg_write(UC_X86_REG_EAX,result);m.reg_write(UC_X86_REG_ESP,sp+4);m.reg_write(UC_X86_REG_EIP,ret);return
        if 0x401000<=a<0x403000:
            if resolve(pe,a)not in allowed|adapters|set(stops):raise RuntimeError('dispatch thunk escape')
        elif a not in allowed:raise RuntimeError(f'dispatch code escape {a:08X}')
        if a==0x443c05:entities+=1
        if a==0x44c340:origins+=1
        if a==0x4546c0:classifiers+=1
        seen.add(a)
    def written(m,access,a,n,value,data):
        if not((STACK-0x400<=a and a+n<=STACK)or(0x4b3948<=a and a+n<=0x4b3958)or any(a==p and n==2 for p in(0x4b3a00,0x4b3c24,0x4b2de4,0x4b3420))):raise RuntimeError(f'dispatch write escape {a:08X}/{n}')
    cpu.hook_add(UC_HOOK_CODE,instruction);cpu.hook_add(UC_HOOK_MEM_WRITE,written);cpu.emu_start(START,STOP,count=10000)
    if f['tile']<6:
        route=0
        if cpu.reg_read(UC_X86_REG_EIP)!=STOP or cpu.reg_read(UC_X86_REG_ESP)!=STACK+16 or any(cpu.reg_read(r)!=v for r,v in zip(saved,canaries)):raise RuntimeError('dispatch noop return frame')
    else:
        if route is None or cpu.reg_read(UC_X86_REG_EBP)!=STACK-4 or cpu.reg_read(UC_X86_REG_ESP)!=STACK-0x80:raise RuntimeError('dispatch selection frame')
        if [u32(cpu,STACK-off)for off in(4,0x78,0x7c,0x80)]!=canaries:raise RuntimeError('dispatch saved frame')
    if acquires!=1 or entities!=int(f['tile']>=6)or origins!=int(f['tile']>=6):raise RuntimeError('dispatch prefix call counts')
    packet=bytes((route,acquires,0))+bytes(cpu.mem_read(0x4b3948,16))+b''.join(bytes(cpu.mem_read(a,2))for a in(0x4b3a00,0x4b3c24,0x4b2de4,0x4b3420))+bytes(cpu.mem_read(TLS+20,4))
    return dict(case=case,route=route,hash=fnv(packet),acquires=acquires,entities=entities,origins=origins,classifiers=classifiers),packet,seen

def run(exe,out):
    exe,out=exe.resolve(),out.resolve();root=Path('work/m1').resolve();targets=[out/'removal-dispatch.json',out/'removal-dispatch.bin',out/'removal_dispatch_expected.h']
    if not out.is_relative_to(root)or any(not p.resolve().is_relative_to(root)or p.is_symlink()or(p.exists()and p.stat().st_nlink!=1)or p==exe or(p.exists()and p.samefile(exe))for p in targets):raise ValueError('unaliased outputs must stay under work/m1')
    raw=exe.read_bytes()
    if hashlib.sha256(raw).hexdigest()!=HASH:raise ValueError('unsupported executable')
    pe=pefile.PE(data=raw);allowed=context(pe);rows=[];packets=[];seen=set()
    for case in range(CASES):
        baseline=None
        for fill in(0,0x5a,0xa5,0xff):
            row,packet,visited=execute(pe,case,fill,allowed);seen.update(visited)
            if baseline is not None and baseline!=(row,packet):raise RuntimeError('dispatch fill dependence')
            baseline=row,packet
        rows.append(row);packets.append(packet)
        if case%1280==1279:print('Captured',case+1,'selections',flush=True)
    groups=[fnv(b''.join(packets[i:i+256]))for i in range(0,CASES,256)]
    out.mkdir(parents=True,exist_ok=True);targets[0].write_text(json.dumps(dict(exe_sha256=HASH,scope=__doc__,unique_instructions=len(seen),group_hashes=groups,cases=rows),indent=2)+'\n',encoding='utf-8');targets[1].write_bytes(b''.join(packets))
    targets[2].write_text('// Actual0044A2B1 prefix/route selection.\n#pragma once\ninline constexpr unsigned removalDispatchExpected[]={'+','.join(hex(n)+'u'for n in groups)+'};\n',encoding='utf-8')
    print(f'{CASES} route selections, four fills, {len(seen)} instructions')

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--exe',type=Path,required=True);p.add_argument('--out',type=Path,required=True);a=p.parse_args();run(a.exe,a.out)
