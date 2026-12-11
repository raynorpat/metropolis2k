"""Structural original0042D4E5 view selection; ALL callees are explicit boundaries.

This captures resource gating and branch priority, not GDI/callback simulation.
"""
import argparse,hashlib,json,struct
from pathlib import Path
import pefile
from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE,UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX,UC_X86_REG_ECX,UC_X86_REG_ESP,UC_X86_REG_EIP
from probe_win32_dispatch import HASH,put,u32,resolve
from probe_win32_census_history import fnv
from probe_win32_power import function_instructions

START,STACK,STOP,VIEW,DC,VTABLE=0x42d4e5,0x2008000,0x200f000,0x2001000,0x2002000,0x2003000
ICONIC,COLOR,FILL=0x200f100,0x200f200,0x200f300
PATHS={0x431d76:1,0x430fc2:2,0x42fc8c:3,0x42ed02:4,0x42f64f:5}
CALLEES={0x4328ed:0,0x466050:0,0x466112:0,0x466121:0,0x429c65:0,0x466069:0,
    0x4660c0:4,0x429d06:0,0x40af21:8,0x40fe03:0,0x466065:0,ICONIC:4,COLOR:4,FILL:28,**{a:0 for a in PATHS}}
FILLS=(0,0x5a,0xa5,0xff)


def fixture(case):
    bits,z=divmod(case,4)
    return dict(backing=bool(bits&1),bitmap=bool(bits&2),initialized=bool(bits&4),iconic=0x80000000 if bits&8 else 0,
        statistics=0xffffffff if bits&16 else 0,mode=-1 if bits&32 else 0,underground=2 if bits&64 else 0,zoom=(0,1,2,-1)[z])


def execute(pe,image,case,fill):
    f=fixture(case);cpu=Uc(UC_ARCH_X86,UC_MODE_32);cpu.mem_map(0x400000,0x200000);cpu.mem_write(0x400000,image)
    cpu.mem_map(0x2000000,0x10000);cpu.mem_write(STACK-0x1000,bytes([fill])*0x1000)
    for a,v,n in((VIEW+0x34,DC if f['backing']else 0,4),(VIEW+0x40,1 if f['bitmap']else 0,4),
        (VIEW+0x140,f['zoom'],2),(0x4cf4ac,f['statistics'],4),(0x4b3004,f['mode'],2),(0x4b3006,0xa5a5,2),(0x4d1cd8,f['underground'],4),
        (0x4b202c,0,2),(0x4d7d0c,ICONIC,4),(DC,VTABLE,4),(VTABLE+0x34,COLOR,4),(VTABLE+0x68,FILL,4)):
        put(cpu,a,v,n)
    cpu.mem_write(VIEW+0x130,struct.pack('<4i',0,0,640,480));put(cpu,STACK,STOP)
    cpu.reg_write(UC_X86_REG_ECX,VIEW);cpu.reg_write(UC_X86_REG_ESP,STACK)
    allowed=function_instructions(pe,START);resolutions={};selected=0;initializations=0;visited=set()
    def instruction(m,a,n,d):
        nonlocal selected,initializations
        if 0x401000<=a<0x403000:
            if a not in resolutions:resolutions[a]=resolve(pe,a)
            if resolutions[a]not in CALLEES:raise RuntimeError('unexpected selector thunk')
            visited.add((a,n));return
        if a in CALLEES:
            sp=m.reg_read(UC_X86_REG_ESP);ret=u32(m,sp);result=0
            if a==0x4328ed:
                initializations+=1;result=int(f['initialized'])
                if result:put(m,VIEW+0x34,DC);put(m,VIEW+0x40,1)
            elif a==0x466069:result=DC
            elif a==ICONIC:result=f['iconic']
            elif a in PATHS:
                if selected:raise RuntimeError('multiple selected view paths')
                selected=PATHS[a]
            m.reg_write(UC_X86_REG_EAX,result);m.reg_write(UC_X86_REG_ESP,sp+4+CALLEES[a]);m.reg_write(UC_X86_REG_EIP,ret);return
        if a not in allowed:raise RuntimeError(f'selector escape {a:08X}')
        visited.add((a,n))
    def written(m,access,a,n,value,d):
        if not((STACK-0x1000<=a and a+n<=STACK)or(0x4b0908<=a and a+n<=0x4b0918)or
            (a in(0x4cf650,0x4b0900)and n==4)or(a in(0x4b0918,0x4d2690)and n==2)):
            raise RuntimeError(f'selector write {a:08X}/{n}')
    cpu.hook_add(UC_HOOK_CODE,instruction);cpu.hook_add(UC_HOOK_MEM_WRITE,written)
    cpu.emu_start(START,STOP,count=10000)
    if cpu.reg_read(UC_X86_REG_EIP)!=STOP or cpu.reg_read(UC_X86_REG_ESP)!=STACK+4:raise RuntimeError('selector completion/frame')
    output=bytes((selected,initializations))
    inputs=struct.pack('<3BIIhIh',f['backing'],f['bitmap'],f['initialized'],f['iconic'],f['statistics'],f['mode'],f['underground'],f['zoom'])
    return dict(case=case,path=selected,initializations=initializations,input_fnv1a=fnv(inputs),output_fnv1a=fnv(output)),output,visited


def run(exe,out):
    exe,out=exe.resolve(),out.resolve();root=Path('work/m1').resolve();targets=[out/'view-selection.json',out/'view-selection.bin']
    if not out.is_relative_to(root)or any(not p.resolve().is_relative_to(root)or p.is_symlink()or(p.exists()and p.stat().st_nlink!=1)for p in targets):raise ValueError('unaliased outputs must stay under work/m1')
    if any(p==exe or(p.exists()and p.samefile(exe))for p in targets):raise ValueError('source overwrite')
    raw=exe.read_bytes()
    if hashlib.sha256(raw).hexdigest()!=HASH:raise ValueError('unsupported PE SHA256')
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();rows=[];packets=[];visited=set();inputs=b'';unique=b''
    for case in range(512):
        baseline=None;f=fixture(case);inputs+=struct.pack('<3BIIhIh',f['backing'],f['bitmap'],f['initialized'],f['iconic'],f['statistics'],f['mode'],f['underground'],f['zoom'])
        for fill in FILLS:
            row,packet,seen=execute(pe,image,case,fill);again,repeated,_=execute(pe,image,case,fill)
            if row!=again or packet!=repeated or(baseline is not None and baseline!=packet):raise RuntimeError('unstable selector')
            baseline=packet;rows.append(dict(row,fill=fill));packets.append(packet);visited.update(seen)
        unique+=baseline
    out.mkdir(parents=True,exist_ok=True);targets[1].write_bytes(b''.join(packets))
    targets[0].write_text(json.dumps(dict(exe_sha256=HASH,scope=__doc__,path_codes={'none':0,'small':1,'medium':2,'large':3,'underground':4,'statistics':5},
        packing='selected path u8, initialization-call count u8',unique_input_fnv1a=fnv(inputs),unique_output_fnv1a=fnv(unique),
        cases=rows,unique_instructions=len(visited),combined_fnv1a=fnv(b''.join(packets))),indent=2)+'\n',encoding='utf-8')
    print(f'{len(rows)} repeated view-selection cases; {len(visited)} instructions; FNV{fnv(b"".join(packets))}; unique in/out {fnv(inputs)}/{fnv(unique)}')

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--exe',type=Path,required=True);p.add_argument('--out',type=Path,required=True)
    a=p.parse_args();run(a.exe,a.out)
