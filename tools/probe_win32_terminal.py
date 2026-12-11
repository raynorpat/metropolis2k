"""Complete original0040FE6C ending callback, explicit sound-disabled environment.

Native flags, SEH, CString lifetime and original sound wrapper execute. Only
resource-text loading and modal frontend dialog roots are adapted. No RNG or
model writes are supplied by an adapter.
"""
import argparse
import hashlib
import json
from pathlib import Path
import struct
import pefile
from unicorn import UC_HOOK_CODE,UC_HOOK_MEM_WRITE
from unicorn.x86_const import (UC_X86_REG_EAX,UC_X86_REG_EBP,UC_X86_REG_EBX,UC_X86_REG_ESI,
    UC_X86_REG_EDI,UC_X86_REG_ECX,UC_X86_REG_EIP,UC_X86_REG_ESP)
from probe_win32_census_history import machine,fnv
from probe_win32_dispatch import HASH,put,u32,resolve
from probe_win32_terrain import interval
from probe_win32_power import function_instructions

START,END,STACK,STOP,OBJECT=0x40fe6c,0x40ff95,0x2008000,0x200f000,0x2002000
OWNERS=(0x4b3944,0x4b6b70,0x4b6d90,0x4b6bb8,0x4d27d0)
CODES=(0,1,2,3,-1,-32768,32767,4)
FILLS=(0,0x5a,0xa5,0xff)
CASE_COUNT=64


def fixture(case):
    code,pattern=CODES[case//8],case%8
    state=[0]*5 if pattern==0 else [1,1,2,0,0]if pattern==1 else [0xffffffff]*5 if pattern==2 else [((pattern*0x1234567+i*0x1020304)^0xa5a5a5a5)&0xffffffff for i in range(5)]
    return dict(code=code,state=state)


def read_state(cpu):return [u32(cpu,a)for a in OWNERS]


def execute(pe,case,fill,extension=None):
    f=fixture(case)if extension is None else extension.fixture(case)
    cpu=machine(pe);cpu.mem_map(0,0x1000);put(cpu,0,0xffffffff)
    for a,v in zip(OWNERS,f['state']):put(cpu,a,v)
    put(cpu,0x4b6bb4,OBJECT);put(cpu,0x4b6c50,0) # Explicit original sound-disabled predicate.
    cpu.mem_write(STACK-0x800,bytes([fill])*0x800);put(cpu,STACK,STOP);put(cpu,STACK+4,0xa5a50000|(f['code']&65535))
    preserved=((UC_X86_REG_EBP,0x13572468),(UC_X86_REG_EBX,0x24681357),(UC_X86_REG_ESI,0x12344321),(UC_X86_REG_EDI,0x76543210))
    for r,v in preserved:cpu.reg_write(r,v)
    cpu.reg_write(UC_X86_REG_ESP,STACK);allowed=interval(pe,START,END)
    for entry in (0x41ea6f,0x46fb3a,0x48f485,0x48f459,0x48f50d,0x48f46b,0x40ff9f):allowed.update(function_instructions(pe,entry))
    for thunk,target in ((0x401091,0x41ea6f),(0x401d61,0x46fb3a),(0x4028e7,0x423d05)):
        if resolve(pe,thunk)!=target:raise ValueError('terminal thunk binding')
        allowed.add(thunk)
    if extension is not None:extension.setup(cpu,f);allowed.update(extension.allowed(pe))
    events=[];visited=set();text=None;callback_sp=None;stop_requested=False
    def event(m,kind,resource,message=0):
        item=[kind,resource,message,*read_state(m)];events.append(item)
        if extension is not None:extension.event(item)
    def instruction(m,a,n,data):
        nonlocal text,callback_sp
        if extension is not None:extension.instruction(m,a)
        if a==START:text=None;callback_sp=m.reg_read(UC_X86_REG_ESP)
        if a in(0x48fcb0,0x423d05):
            sp=m.reg_read(UC_X86_REG_ESP);ret=u32(m,sp);string=callback_sp-0x1c
            if a==0x48fcb0:
                resource=u32(m,sp+4)
                if(m.reg_read(UC_X86_REG_ECX)!=string or u32(m,string)!=0x4d2c20 or
                    (ret,resource)not in((0x40fed3,0x11e),(0x40fefc,0x11d),(0x40ff37,0x11f))):raise RuntimeError('terminal text request')
                text=resource;event(m,1,resource);m.reg_write(UC_X86_REG_EAX,1);adjust=8
            else:
                dialog=u32(m,sp+4)
                if(u32(m,sp+8)!=string or u32(m,sp+12)!=0 or
                    (ret,dialog,text)not in((0x40ff47,0x193,0x11e),(0x40ff0c,0x80,0x11d),(0x40ff47,0x196,0x11f))):raise RuntimeError('terminal modal request')
                event(m,2,dialog,text);adjust=4
            m.reg_write(UC_X86_REG_ESP,sp+adjust);m.reg_write(UC_X86_REG_EIP,ret);return
        if a not in allowed:raise RuntimeError(f'terminal escape {a:08X}')
        visited.add((a,n))
        if a==0x41ea6f:
            sp=m.reg_read(UC_X86_REG_ESP);ret=u32(m,sp);resource=u32(m,sp+4)
            if(m.reg_read(UC_X86_REG_ECX)!=0x4b6a70 or (ret,resource)not in((0x40fec6,0x200),(0x40feef,0x201),(0x40ff2a,0x200))):raise RuntimeError('terminal sound request')
            event(m,0,resource)
    def written(m,access,a,n,value,data):
        nonlocal stop_requested
        extra=extension is not None and any(lo<=a and a+n<=hi for lo,hi in extension.write_ranges)
        if not((STACK-0x800<=a and a+n<=STACK)or(a==0 and n==4)or(a in OWNERS and n==4)or extra):raise RuntimeError(f'terminal write {a:08X}/{n}')
        if a==0x4b6b70:stop_requested=True
        if extension is not None:extension.written(a)
    entry,stop,returned_sp=(START,STOP,STACK+4)if extension is None else(extension.start,extension.stop,STACK)
    cpu.hook_add(UC_HOOK_CODE,instruction);cpu.hook_add(UC_HOOK_MEM_WRITE,written);cpu.emu_start(entry,stop,count=10000)
    expected_regs=preserved if extension is None else extension.final_registers(preserved)
    if(cpu.reg_read(UC_X86_REG_EIP)!=stop or cpu.reg_read(UC_X86_REG_ESP)!=returned_sp or any(cpu.reg_read(r)!=v for r,v in expected_regs)
        or u32(cpu,0)!=0xffffffff or len(events)not in((0,3)if extension is None else(0,3,6))):raise RuntimeError('terminal return/frame/SEH/events')
    if extension is None:
        output=struct.pack('<5IB',*read_state(cpu),len(events))
        output+=b''.join(struct.pack('<BHH5I',*e)for e in events+[[0]*8]*(3-len(events)))+struct.pack('<B',stop_requested)
        if len(output)!=97:raise RuntimeError('terminal packing')
    else:output=extension.output(cpu)
    result=dict(case=case,fill=f'{fill:02X}',input_sha256=hashlib.sha256(json.dumps(f,sort_keys=True).encode()).hexdigest(),
        output_fnv1a=fnv(output),events=events,stop_requested=stop_requested)
    if extension is not None:
        result.update(extension.result());result['input_sha256']=hashlib.sha256(bytes.fromhex(result['input_sha256'])+extension.input_packet).hexdigest()
    return result,output,visited


def run(exe,out):
    exe,out=exe.resolve(),out.resolve();root=Path('work/m1').resolve();targets=[out/'terminal.json',out/'terminal.bin']
    if not out.is_relative_to(root):raise ValueError('references must stay under work/m1')
    if any(p.resolve()==exe or(p.exists()and p.samefile(exe))for p in targets):raise ValueError('cannot overwrite executable')
    if any(not p.resolve().is_relative_to(root)or p.is_symlink()or(p.exists()and p.stat().st_nlink!=1)for p in targets):raise ValueError('reference targets must be unaliased under work/m1')
    payload=exe.read_bytes()
    if hashlib.sha256(payload).hexdigest()!=HASH:raise ValueError('unsupported executable SHA-256')
    pe=pefile.PE(data=payload);results=[];outputs=[];visited=set();baseline={}
    for case in range(CASE_COUNT):
        for fill in FILLS:
            result,output,instructions=execute(pe,case,fill)
            if(result,output,instructions)!=execute(pe,case,fill):raise AssertionError('native terminal repeat differs')
            if case in baseline and baseline[case]!=output:raise AssertionError('terminal depends on frame fill')
            baseline[case]=output;results.append(result);outputs.append(output);visited.update(instructions)
    out.mkdir(parents=True,exist_ok=True);targets[1].write_bytes(b''.join(outputs))
    targets[0].write_text(json.dumps(dict(exe_sha256=HASH,scope='complete0040FE6C through RET0040FF94; real sound wrapper/disabled player and CString lifetime',
        environment='sound-enabled global004B6C50=0; private music object pointer; mapped FS:0 SEH',
        environment_adapters=['0048FCB0 records text resource and returns success, preserving empty CString','00423D05 records modal resource/text request'],
        packing='five runtime DWORDs20,count1,three(kind1/resource2/text2/visible-runtime20) event slots75,stop-request1;97 bytes',
        unique_instructions=len(visited),combined_fnv1a=fnv(b''.join(outputs)),cases=results),indent=2)+'\n',encoding='utf-8')
    print(f'{len(results)} repeated terminal cases; {len(visited)} instructions; FNV{fnv(b"".join(outputs))}')


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--exe',type=Path,required=True);p.add_argument('--out',type=Path,required=True)
    a=p.parse_args();run(a.exe,a.out)
