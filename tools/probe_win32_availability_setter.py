"""Original004353DD feature setter, with ordered frontend requests/mask snapshots."""
import argparse
import hashlib
import json
from pathlib import Path
import struct
import pefile
from unicorn import UC_HOOK_CODE,UC_HOOK_MEM_WRITE
from unicorn.x86_const import (UC_X86_REG_EBP,UC_X86_REG_EBX,UC_X86_REG_ESI,
    UC_X86_REG_EDI,UC_X86_REG_ECX,UC_X86_REG_EIP,UC_X86_REG_ESP)
from probe_win32_census_history import machine,fnv
from probe_win32_dispatch import HASH,put,u32,resolve
from probe_win32_terrain import interval

START,END,STACK,STOP,FRAME=0x4353dd,0x435466,0x2008000,0x200f000,0x2003000
FEATURES=tuple(range(64))+(-32768,-257,-256,-255,-32,-28,-1,32767)
GENERIC_COUNT=len(FEATURES)*16
CASE_COUNT=GENERIC_COUNT+144


def fixture(case):
    if case<GENERIC_COUNT:
        feature=FEATURES[case//16];pattern=(case//4)%4;enabled=(0,1,0xffffffff,0x80000000)[case%4];milestone=6;groups=1
    else:
        j=case-GENERIC_COUNT;feature=4;enabled=j%2;pattern=(j//2)%4;groups=(0,1,0xffff)[(j//8)%3];milestone=(0,5,6,0xffff,0x8000,0x7fff)[j//24]
    mask=(0,0xffffffff,1<<(feature&31),0x12345678)[pattern]
    return dict(feature=feature,enabled=enabled,mask=mask,milestone=milestone,groups=groups)


def execute(pe,case):
    f=fixture(case);cpu=machine(pe);put(cpu,0x4b6a8c,FRAME);put(cpu,0x4d18b4,f['mask'])
    put(cpu,0x4b3c10,f['milestone'],2);put(cpu,0x4b672c,f['groups'],2)
    put(cpu,STACK,STOP);put(cpu,STACK+4,0xa5a50000|(f['feature']&65535));put(cpu,STACK+8,f['enabled'])
    preserved=((UC_X86_REG_EBP,0x13572468),(UC_X86_REG_EBX,0x24681357),(UC_X86_REG_ESI,0x12344321),(UC_X86_REG_EDI,0x76543210))
    for r,v in preserved:cpu.reg_write(r,v)
    cpu.reg_write(UC_X86_REG_ESP,STACK);allowed=interval(pe,START,END)
    for thunk,target in ((0x4020db,0x406d68),(0x40169f,0x406d3c),(0x4012f8,0x406d93)):
        if resolve(pe,thunk)!=target:raise ValueError('availability setter thunk')
        allowed.add(thunk)
    visited=set();events=[]
    def instruction(m,a,n,data):
        if a in (0x406d68,0x406d3c,0x406d93):
            sp=m.reg_read(UC_X86_REG_ESP);ret=u32(m,sp)
            if m.reg_read(UC_X86_REG_ECX)!=FRAME:raise RuntimeError('availability setter frontend object')
            if a==0x406d68:
                if ret!=0x435435 or u32(m,sp+4)!=21:raise RuntimeError('availability selection request')
                kind,adjust=0,8
            elif a==0x406d3c:
                if ret!=0x435455 or u32(m,sp+4)!=5:raise RuntimeError('availability mark request')
                kind,adjust=1,8
            else:
                if ret not in (0x43543c,0x435462):raise RuntimeError('availability menu request')
                kind,adjust=2,4
            events.append([kind,u32(m,0x4d18b4)]);m.reg_write(UC_X86_REG_ESP,sp+adjust);m.reg_write(UC_X86_REG_EIP,ret);return
        if a not in allowed:raise RuntimeError(f'availability setter escape {a:08X}')
        visited.add((a,n))
    def written(m,access,a,n,value,data):
        if not((STACK-0x200<=a and a+n<=STACK)or(a==0x4d18b4 and n==4)):raise RuntimeError(f'availability setter write {a:08X}/{n}')
    cpu.hook_add(UC_HOOK_CODE,instruction);cpu.hook_add(UC_HOOK_MEM_WRITE,written);cpu.emu_start(START,STOP,count=10000)
    if(cpu.reg_read(UC_X86_REG_EIP)!=STOP or cpu.reg_read(UC_X86_REG_ESP)!=STACK+4 or
        any(cpu.reg_read(r)!=v for r,v in preserved)or len(events)>4):raise RuntimeError('availability setter return/frame/events')
    output=bytes(cpu.mem_read(0x4d18b4,4))+struct.pack('<B',len(events))
    output+=b''.join(struct.pack('<BI',*e)for e in events+[[0,0]]*(4-len(events)))
    if len(output)!=25:raise RuntimeError('availability setter packing')
    return dict(case=case,input_sha256=hashlib.sha256(json.dumps(f,sort_keys=True).encode()).hexdigest(),output_fnv1a=fnv(output),events=events),output,visited


def run(exe,out):
    exe,out=exe.resolve(),out.resolve();root=Path('work/m1').resolve();targets=[out/'availability-setter.json',out/'availability-setter.bin']
    if not out.is_relative_to(root):raise ValueError('references must stay under work/m1')
    if any(p.resolve()==exe or(p.exists()and p.samefile(exe))for p in targets):raise ValueError('cannot overwrite executable')
    if any(not p.resolve().is_relative_to(root)or p.is_symlink()or(p.exists()and p.stat().st_nlink!=1)for p in targets):raise ValueError('reference targets must be unaliased under work/m1')
    payload=exe.read_bytes()
    if hashlib.sha256(payload).hexdigest()!=HASH:raise ValueError('unsupported executable SHA-256')
    pe=pefile.PE(data=payload);results=[];outputs=[];visited=set()
    for case in range(CASE_COUNT):
        result,output,instructions=execute(pe,case)
        if(result,output,instructions)!=execute(pe,case):raise AssertionError('native setter repeat differs')
        results.append(result);outputs.append(output);visited.update(instructions)
    groups=[fnv(b''.join(outputs[i:i+16]))for i in range(0,CASE_COUNT,16)]
    out.mkdir(parents=True,exist_ok=True);targets[1].write_bytes(b''.join(outputs))
    targets[0].write_text(json.dumps(dict(exe_sha256=HASH,scope='complete004353DD through RET00435465',
        environment_adapters=['00406D68 selected-tool/frontend reset request21','00406D3C toolbar mark5 request','00406D93 menu request'],
        packing='final mask5u32,eventCountu8,four(kindu8,mask5u32) event slots;25 bytes',unique_instructions=len(visited),
        group_fnv1a=groups,cases=results),indent=2)+'\n',encoding='utf-8')
    print(f'{len(results)} repeated native setter cases; {len(visited)} instructions; FNV{fnv(b"".join(outputs))}')


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--exe',type=Path,required=True);p.add_argument('--out',type=Path,required=True)
    a=p.parse_args();run(a.exe,a.out)
