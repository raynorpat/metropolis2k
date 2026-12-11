"""Execute complete native00469DBA notice aging/sort without adapted callees."""
import argparse
import hashlib
import json
from pathlib import Path
import struct
import pefile
from unicorn import UC_HOOK_CODE,UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX,UC_X86_REG_EBX,UC_X86_REG_ESI,UC_X86_REG_EDI,UC_X86_REG_EBP,UC_X86_REG_EIP,UC_X86_REG_ESP
from probe_win32_census_history import machine,fnv
from probe_win32_dispatch import HASH,put,u32
from probe_win32_power import function_instructions
from extract_win32_simulation_tables import notice_decay_rates

START,STOP,STACK,QUEUE,RATES=0x469dba,0x200f000,0x2008000,0x3000000,0x3001000
CASE_COUNT=33


def fixture(case):
    f=dict(ids=list(range(9)),priorities=[6,5,4,3,2,1,0,0x8000,0x7fff],rates=[i%7 for i in range(80)],disabled=0)
    if case==1:f['priorities']=[0xffff,0x8000,0x7fff,0,1,2,3,0x8000,0x7fff]
    elif 2<=case<=5:f['rates']=[(0,65535,32768,32767)[case-2]]*80
    elif case==6:f.update(priorities=[10,10,20,0,0,0,0,0x8000,0x7fff],rates=[0]*80)
    elif case==7:f.update(priorities=[10]*9,rates=[0]*80)
    elif case==8:f['disabled']=1
    elif case==9:f.update(disabled=0xffffffff,ids=[0xffff]*9)
    elif case==10:f['ids']=[79,78,77,76,75,74,73,0xffff,0x8000]
    elif case==11:f.update(ids=[0]*9,priorities=[1,0,1,0,1,0,1,0xffff,0x8000],rates=[1]*80)
    elif 12<=case<32:
        f.update(ids=[(case*7+i*13)%80 for i in range(9)],priorities=[(case*1307+i*7201)&65535 for i in range(9)],
                 rates=[(case*67+i*311)&65535 for i in range(80)])
    return f


def execute(pe,case,original=None):
    f=fixture(case)
    if case==32:
        if original is None:raise ValueError('original decay profile requires resource1005')
        f['rates']=list(original)
    cpu=machine(pe);cpu.mem_map(QUEUE,0x1000);cpu.mem_map(RATES,0x1000)
    queue=b''.join(struct.pack('<HH4B',f['ids'][i],f['priorities'][i],50+i,0,1,2)for i in range(9))
    rates=struct.pack('<80H',*f['rates']);cpu.mem_write(QUEUE,queue);cpu.mem_write(RATES,rates)
    put(cpu,0x4b2dc0,QUEUE);put(cpu,0x4b6220,RATES);put(cpu,0x4b6b74,f['disabled']);put(cpu,STACK,STOP)
    preserved=((UC_X86_REG_EBP,0x13572468),(UC_X86_REG_EBX,0x24681357),(UC_X86_REG_ESI,0x12344321),(UC_X86_REG_EDI,0x76543210))
    for reg,value in preserved:cpu.reg_write(reg,value)
    cpu.reg_write(UC_X86_REG_ESP,STACK);allowed=function_instructions(pe,START);visited=set();lookups=[]
    def instruction(m,a,n,data):
        if a not in allowed:raise RuntimeError(f'notice aging escape {a:08X}')
        visited.add((a,n))
        if a==0x469de6:
            index=m.reg_read(UC_X86_REG_EAX)
            if index>=80:raise ValueError('unverified signed notice decay index')
            lookups.append(index)
    def written(m,access,a,n,value,data):
        if not((STACK-0x200<=a and a+n<=STACK)or(QUEUE<=a and a+n<=QUEUE+56)):raise RuntimeError(f'notice aging write {a:08X}/{n}')
    cpu.hook_add(UC_HOOK_CODE,instruction);cpu.hook_add(UC_HOOK_MEM_WRITE,written)
    cpu.emu_start(START,STOP,count=10000)
    if(cpu.reg_read(UC_X86_REG_EIP)!=STOP or cpu.reg_read(UC_X86_REG_ESP)!=STACK+4 or
       any(cpu.reg_read(reg)!=value for reg,value in preserved)or len(lookups)!=(0 if f['disabled'] else 7)):
        raise RuntimeError('notice aging endpoint/register/lookup count')
    output=bytes(cpu.mem_read(QUEUE,72))
    if output[56:]!=queue[56:]:raise RuntimeError('notice aging touched saved slots7/8')
    return dict(case=case,input_sha256=hashlib.sha256(json.dumps(f,sort_keys=True).encode()+queue+rates).hexdigest(),
        output_fnv1a=fnv(output),lookup_ids=lookups),output,visited


def run(exe,out):
    exe,out=exe.resolve(),out.resolve();root=Path('work/m1').resolve()
    if not out.is_relative_to(root):raise ValueError('references must stay under work/m1')
    targets=[out/'notice-aging.json',out/'notice-aging.bin']
    if any(p.resolve()==exe or(p.exists()and p.samefile(exe))for p in targets):raise ValueError('cannot overwrite executable')
    if any(not p.resolve().is_relative_to(root)or p.is_symlink()or(p.exists()and p.stat().st_nlink!=1)for p in targets):raise ValueError('reference targets must be unaliased under work/m1')
    payload=exe.read_bytes()
    if hashlib.sha256(payload).hexdigest()!=HASH:raise ValueError('unsupported executable SHA-256')
    original,metadata=notice_decay_rates(exe.parent)
    if original is None:raise ValueError('original decay resource unavailable')
    pe=pefile.PE(data=payload);results=[];outputs=[];visited=set()
    for case in range(CASE_COUNT):
        result,output,instructions=execute(pe,case,original)
        if(result,output,instructions)!=execute(pe,case,original):raise AssertionError('native notice aging repeat differs')
        results.append(result);outputs.append(output);visited.update(instructions)
    out.mkdir(parents=True,exist_ok=True);targets[1].write_bytes(b''.join(outputs))
    targets[0].write_text(json.dumps(dict(exe_sha256=HASH,scope='complete00469DBA..00469E90',environment_adapters=[],
        packing='nine native8-byte notice records;72 bytes per case',original_decay_metadata=metadata,unique_instructions=len(visited),cases=results),indent=2)+'\n',encoding='utf-8')
    print(f'{len(results)} repeated notice-aging cases, {len(visited)} instructions; original resource, signed priorities and inactive slots verified')


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--exe',type=Path,required=True);p.add_argument('--out',type=Path,required=True)
    a=p.parse_args();run(a.exe,a.out)
