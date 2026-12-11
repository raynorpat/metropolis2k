"""Original0041E9FA(this,0), including music predicate and actual CRT draws.

Only CRT TLS access and the external IsIconic result are supplied environment
adapters. No callback, selection, option gate or CRT arithmetic is substituted.
"""
import argparse
import hashlib
import itertools
import json
from pathlib import Path
import struct

import pefile
from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX,UC_X86_REG_ECX,UC_X86_REG_EIP,UC_X86_REG_ESP
from probe_win32_census_history import machine, fnv
from probe_win32_dispatch import HASH,put,u32,resolve
from probe_win32_power import function_instructions

APP,OBJECT,FRAME,TLS=0x4b6a70,0x2002000,0x2003000,0x2001000
STACK,STOP,ICONIC=0x2008000,0x200f000,0x200f100
SPEEDS=(-32768,-1,0,1,2,3,4,5,32767)
STATES=(0,1,0xffffffff)
SEEDS=(0,1,0xffffffff,0x80000000,12345,0xf01bf641,
       14785,10199,2634,341,13374,10111,7132,253,11522,21468,1664,694,
       10640,7661,4398,2105,11081,9866,1223)


def execute(pe,speed,status,seed,enabled,suppressed,minimized):
    cpu=machine(pe)
    put(cpu,APP+0x304,speed,2);put(cpu,APP+0x144,OBJECT);put(cpu,OBJECT+0x42,status)
    put(cpu,0x4b6c4c,enabled);put(cpu,0x4b3914,suppressed)
    put(cpu,0x4b6a8c,FRAME);put(cpu,FRAME+0x1c,0x1234)
    put(cpu,TLS+20,seed);put(cpu,STACK,STOP);put(cpu,STACK+4,0)
    cpu.reg_write(UC_X86_REG_ECX,APP);cpu.reg_write(UC_X86_REG_ESP,STACK)
    imports=[s.address for d in pe.DIRECTORY_ENTRY_IMPORT for s in d.imports if s.name==b'IsIconic']
    if len(imports)!=1:raise ValueError('expected one IsIconic import')
    put(cpu,imports[0],ICONIC)
    allowed=set()
    for entry in (0x41e9fa,0x470439,0x41eae9,0x46ff3a,0x479d15):
        allowed.update(function_instructions(pe,entry))
    thunks=(0x401460,0x4024a0,0x40144c)
    if [resolve(pe,a) for a in thunks]!=[0x470439,0x41eae9,0x46ff3a]:raise ValueError('callback thunk binding')
    allowed.update(thunks)
    draws=iconic_calls=0;selected=[];visited=set()

    def instruction(m,a,n,data):
        nonlocal draws,iconic_calls
        if a in (0x47f4ab,ICONIC):
            sp=m.reg_read(UC_X86_REG_ESP);target=u32(m,sp)
            if a==ICONIC:
                if u32(m,sp+4)!=0x1234:raise RuntimeError('unexpected IsIconic input')
                iconic_calls+=1
            m.reg_write(UC_X86_REG_EAX,TLS if a==0x47f4ab else minimized)
            m.reg_write(UC_X86_REG_ESP,sp+(4 if a==0x47f4ab else 8))
            m.reg_write(UC_X86_REG_EIP,target);return
        if a not in allowed:raise RuntimeError(f'callback escaped {a:08X}')
        visited.add((a,n))
        if a==0x479d15:draws+=1
        if a==0x41eae9:selected.append(u32(m,m.reg_read(UC_X86_REG_ESP)+4))

    def written(m,access,a,n,value,data):
        if not ((STACK-0x400<=a and a+n<=STACK+8) or (a==TLS+20 and n==4)):
            raise RuntimeError(f'callback write {a:08X}/{n}')

    cpu.hook_add(UC_HOOK_CODE,instruction);cpu.hook_add(UC_HOOK_MEM_WRITE,written)
    cpu.emu_start(0x41e9fa,STOP,count=10000)
    if cpu.reg_read(UC_X86_REG_EIP)!=STOP or cpu.reg_read(UC_X86_REG_ESP)!=STACK+8:
        raise RuntimeError('callback bounds')
    if any(x>18 for x in selected):raise RuntimeError('unexpected random music selector')
    returned=cpu.reg_read(UC_X86_REG_EAX)
    output=bytes(cpu.mem_read(TLS+20,4))+bytes(cpu.mem_read(OBJECT+0x42,4))+struct.pack('<I',returned)
    result=dict(speed=speed,status=status,seed=seed,enabled=enabled,suppressed=suppressed,
                minimized=minimized,draws=draws,selected=selected,iconic_calls=iconic_calls,
                seed_after=u32(cpu,TLS+20),returned_eax=returned,output_fnv1a=fnv(output))
    return result,output,visited


def run(exe,out):
    exe,out=exe.resolve(),out.resolve();root=Path('work/m1').resolve()
    if not out.is_relative_to(root):raise ValueError('references must stay under work/m1')
    target=out/'music-callback.json'
    if target.resolve()==exe or (target.exists() and target.samefile(exe)):raise ValueError('cannot overwrite executable')
    if not target.resolve().is_relative_to(root) or target.is_symlink() or (target.exists() and target.stat().st_nlink!=1):
        raise ValueError('reference target must be unaliased under work/m1')
    payload=exe.read_bytes()
    if hashlib.sha256(payload).hexdigest()!=HASH:raise ValueError('unsupported executable SHA-256')
    pe=pefile.PE(data=payload);results=[];outputs=[];numeric=[];visited=set();by_input={}
    for args in itertools.product(SPEEDS,STATES,SEEDS,(0,1),(0,1),(0,1)):
        result,output,instructions=execute(pe,*args)
        if (result,output,instructions)!=execute(pe,*args):raise AssertionError('native repeat differs')
        key=args[:3]
        if key in by_input and by_input[key]!=output:raise AssertionError('presentation options changed callback result')
        by_input[key]=output
        if args[3:]==(0,0,0):numeric.append(output)
        results.append(result);outputs.append(output);visited.update(instructions)
    report=dict(exe_sha256=HASH,scope='complete0041E9FA(this,0) and reached original callees',
        environment_adapters=['0047F4AB returns private CRT TLS pointer','IsIconic supplied external result'],
        packing='each case CRTstateu32,playbackstateu32,returnedEAXu32, little endian; product speed,status,seed,enabled,suppressed,minimized',
        unique_instructions=len(visited),combined_fnv1a=fnv(b''.join(outputs)),numeric_fnv1a=fnv(b''.join(numeric)),cases=results)
    out.mkdir(parents=True,exist_ok=True);target.write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8')
    print(f'{len(results)} repeated cases, {len(visited)} instructions, FNV{report["combined_fnv1a"]}; draw counts {sorted(set(x["draws"] for x in results))}')


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--exe',type=Path,required=True);p.add_argument('--out',type=Path,required=True)
    a=p.parse_args();run(a.exe,a.out)
