"""Actual city-open CALL00427364 and complete numeric availability refresh.

Supplies loaded MISC owners. Only toolbar/menu leaves are adapted; earlier
view setup and other open-handler operations are outside this boundary.
"""
import argparse
import hashlib
import json
from pathlib import Path
import struct
import pefile
from unicorn import UC_HOOK_CODE,UC_HOOK_MEM_WRITE
from unicorn.x86_const import (UC_X86_REG_EBP,UC_X86_REG_EBX,UC_X86_REG_ESI,
    UC_X86_REG_EDI,UC_X86_REG_ECX,UC_X86_REG_EIP,UC_X86_REG_ESP,UC_X86_REG_FPCW)
from probe_win32_census_history import machine,words,fnv
from probe_win32_dispatch import HASH,put,u32,resolve
from probe_win32_power import function_instructions
from probe_win32_monthly_callback import demo,DEMO_HASH

START,STOP,STACK,FRAME=0x427364,0x427369,0x2008000,0x2003000
MILESTONES=(5,6,0xffff,0x8000,0x7fff,0)
MASKS=(0,1,16,0x8000,0xffff)
CASE_COUNT=33


def fixture(case):
    f=dict(years=[2100]*17,policy=0,special=0,milestone=MILESTONES[case//5]if case<30 else 6,
        saved_mask=MASKS[case%5]if case<30 else 0)
    f['years'][12]=0
    if case==30:f['years'][12]=2100
    elif case==31:f.update(years=[0]*17,policy=0x20000,special=3)
    elif case==32:
        _,m=demo();signed16=lambda x:(x&65535)-65536 if x&32768 else x&65535
        f.update(years=[signed16(v)for v in m[462:479]],policy=m[1000],special=m[915]&255,
            milestone=m[8]&65535,saved_mask=m[30])
    return f


def execute(pe,case):
    f=fixture(case);cpu=machine(pe);cpu.mem_map(0,0x1000);put(cpu,0,0xffffffff)
    raw=f['saved_mask']&65535;mask=raw if raw<32768 else raw|0xffff0000
    years=struct.pack('<17h',*f['years']);cpu.mem_write(0x4b4030,years)
    cpu.mem_write(0x4d18a0,words([mask if i==5 else 0xa5a5a5a5 for i in range(18)]))
    for a,v in ((0x4b3640,f['policy']),(0x4b6a8c,FRAME)):put(cpu,a,v)
    put(cpu,0x4b50e4,f['special'],1);put(cpu,0x4b3c10,f['milestone'],2)
    put(cpu,0x4d1d18,0x5a5a,2);put(cpu,0x4b672c,0x6b6b,2)
    allowed={START}
    for entry in (0x45a5e2,0x4353dd):allowed.update(function_instructions(pe,entry))
    for thunk,target in ((0x402487,0x45a5e2),(0x401640,0x4353dd),(0x40169f,0x406d3c),(0x4012f8,0x406d93)):
        if resolve(pe,thunk)!=target:raise ValueError('open availability thunk binding')
        allowed.add(thunk)
    if resolve(pe,START+5+struct.unpack('<i',pe.get_data(START-0x400000+1,4))[0])!=0x45a5e2:
        raise ValueError('open availability CALL binding')
    preserved=((UC_X86_REG_EBP,0x13572468),(UC_X86_REG_EBX,0x24681357),(UC_X86_REG_ESI,0x12344321),(UC_X86_REG_EDI,0x76543210))
    for r,v in preserved:cpu.reg_write(r,v)
    cpu.reg_write(UC_X86_REG_ESP,STACK);cpu.reg_write(UC_X86_REG_FPCW,0x027f)
    visited=set();ui=[];entries=0
    def instruction(m,a,n,data):
        nonlocal entries
        if a in (0x406d3c,0x406d93):
            sp=m.reg_read(UC_X86_REG_ESP);ret=u32(m,sp)
            if m.reg_read(UC_X86_REG_ECX)!=FRAME:raise RuntimeError('open availability UI object')
            if a==0x406d3c:
                if ret!=0x435455 or u32(m,sp+4)!=5:raise RuntimeError('open toolbar request')
                ui.append(['toolbar',5]);adjust=8
            else:
                if ret not in (0x435462,0x45a6e5):raise RuntimeError('open menu request')
                ui.append(['menu']);adjust=4
            m.reg_write(UC_X86_REG_ESP,sp+adjust);m.reg_write(UC_X86_REG_EIP,ret);return
        if a not in allowed:raise RuntimeError(f'open availability escape {a:08X}')
        visited.add((a,n))
        if a==0x45a5e2:
            entries+=1
            if m.reg_read(UC_X86_REG_ESP)!=STACK-4 or u32(m,STACK-4)!=STOP:raise RuntimeError('open call frame')
    def written(m,access,a,n,value,data):
        ranges=((STACK-0x800,STACK),(0x4d18a0,0x4d18e8),(0x4d1d18,0x4d1d1a),(0x4b672c,0x4b672e))
        if not any(lo<=a and a+n<=hi for lo,hi in ranges):raise RuntimeError(f'open availability write {a:08X}/{n}')
    cpu.hook_add(UC_HOOK_CODE,instruction);cpu.hook_add(UC_HOOK_MEM_WRITE,written)
    cpu.emu_start(START,STOP,count=10000)
    if(cpu.reg_read(UC_X86_REG_EIP)!=STOP or cpu.reg_read(UC_X86_REG_ESP)!=STACK or entries!=1 or
        any(cpu.reg_read(r)!=v for r,v in preserved)or u32(cpu,0)!=0xffffffff or cpu.reg_read(UC_X86_REG_FPCW)!=0x027f):raise RuntimeError('open availability return/frame/SEH/control word')
    if bytes(cpu.mem_read(0x4b4030,34))!=years:raise RuntimeError('open availability changed years')
    if ui not in ([['menu']],[['menu'],['menu']],[['toolbar',5],['menu'],['menu']]):raise RuntimeError('open presentation order')
    output=b''.join(bytes(cpu.mem_read(a,n))for a,n in ((0x4b4030,34),(0x4d18a0,72),(0x4d1d18,2),(0x4b672c,2)))
    output+=struct.pack('<IB',ui.count(['menu']),['toolbar',5]in ui)
    if len(output)!=115:raise RuntimeError('open availability packing')
    return dict(case=case,input_sha256=hashlib.sha256(json.dumps(f,sort_keys=True).encode()).hexdigest(),output_fnv1a=fnv(output),presentation=ui),output,visited


def run(exe,out):
    exe,out=exe.resolve(),out.resolve();root=Path('work/m1').resolve();targets=[out/'open-availability.json',out/'open-availability.bin']
    if not out.is_relative_to(root):raise ValueError('references must stay under work/m1')
    if any(p.resolve()==exe or(p.exists()and p.samefile(exe))for p in targets):raise ValueError('cannot overwrite executable')
    if any(not p.resolve().is_relative_to(root)or p.is_symlink()or(p.exists()and p.stat().st_nlink!=1)for p in targets):raise ValueError('reference targets must be unaliased under work/m1')
    payload=exe.read_bytes()
    if hashlib.sha256(payload).hexdigest()!=HASH:raise ValueError('unsupported executable SHA-256')
    pe=pefile.PE(data=payload);results=[];outputs=[];visited=set()
    for case in range(CASE_COUNT):
        result,output,instructions=execute(pe,case)
        if(result,output,instructions)!=execute(pe,case):raise AssertionError('native open availability repeat differs')
        results.append(result);outputs.append(output);visited.update(instructions)
    out.mkdir(parents=True,exist_ok=True);targets[1].write_bytes(b''.join(outputs))
    targets[0].write_text(json.dumps(dict(exe_sha256=HASH,demo_sha256=DEMO_HASH,scope='actual open CALL00427364 through return00427369; complete numeric0045A5E2/004353DD',
        environment_adapters=['00406D3C toolbar request','00406D93 menu request'],packing='years34,masks72,additional2,groups2,menus4,toolbar1;115 bytes',
        unique_instructions=len(visited),combined_fnv1a=fnv(b''.join(outputs)),cases=results),indent=2)+'\n',encoding='utf-8')
    print(f'{len(results)} repeated native open refreshes; {len(visited)} instructions; FNV{fnv(b"".join(outputs))}')


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--exe',type=Path,required=True);p.add_argument('--out',type=Path,required=True)
    a=p.parse_args();run(a.exe,a.out)
