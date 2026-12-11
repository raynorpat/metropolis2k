"""Original00451974 special-marker sprite selection and CRT compatibility.

Executes through return, including cold blocks after the first RET. Only CRT
TLS and the pixel-render leaf are adapted; SetRect/UnionRect use host USER32.
This is one reached redraw helper, not complete phase23 or live paint parity.
"""
import argparse
import ctypes
from ctypes import wintypes
import hashlib
import json
from pathlib import Path
import struct
import pefile
from unicorn import UC_HOOK_CODE,UC_HOOK_MEM_WRITE
from unicorn.x86_const import (UC_X86_REG_EAX,UC_X86_REG_EBP,UC_X86_REG_EBX,
    UC_X86_REG_ESI,UC_X86_REG_EDI,UC_X86_REG_ESP,UC_X86_REG_EIP)
from probe_win32_census_history import machine,words,fnv
from probe_win32_dispatch import HASH,put,u32,resolve
from probe_win32_terrain import interval
from probe_win32_power import function_instructions

START,END,STACK,STOP=0x451974,0x451b61,0x2008000,0x200f000
TLS,VIEW,SETRECT,UNIONRECT=0x2001000,0x2002000,0x200f100,0x200f200
FLAGS,ALTM,METRICS=0x3000000,0x3010000,0x3020000
DIRTY=0x4b3948
FILLS=(0,0x5a,0xa5,0xff)
CASE_COUNT=180


def fixture(case):
    variant=case%4
    result=dict(marker=0xfb+(case//24 if case<120 else (case-120)//4),zoom=(case//8)%3,water=(case//4)%2,
        x=(0,127,3,119)[variant],y=(0,127,119,3)[variant],altitude=(variant*0x1234+0x3ff)&65535,
        origin=((0,0),(32760,-32760),(-32768,32767),(32000,32000))[variant],
        seed=(0,1,0xffffffff,0x80000000)[variant],
        dirty=((0,0,0,0),(-10000,-10000,10000,10000),(-32768,-32768,-32760,-32760),(32760,32760,32767,32767))[variant],metrics_mode=-1 if case<120 else variant)
    if case>=120:result['water']=0
    if case>=140:
        result.update(marker=0xfb,zoom=case%3,metrics_mode=-1 if case<144 else 0,dirty=((10,10,-10,-10),(-2147483648,-2147483648,2147483647,2147483647),(1,1,1,2),(10,-10,-10,10))[variant])
    if case>=148:
        result.update(marker=0xfd+(case-148)//8,zoom=case%3,metrics_mode=-1,seed=(3,9,2,1,11,0,21,4)[(case-148)%8],dirty=((0,0,0,0),(-10000,-10000,10000,10000),(-32768,-32768,-32760,-32760),(32760,32760,32767,32767))[variant])
    result['flags']=4*result.pop('water')
    if case>=172:
        result.update(marker=(0xfd,0xfd,0xfb,0xfb,0xfe,0xfe,0xff,0xff)[case-172],flags=(0xfb,0xff,0xfb,0xff,0x80,0x84,0x80,0x84)[case-172])
    return result


def execute(pe,case,fill):
    f=fixture(case);cpu=machine(pe)
    for a,n in((FLAGS,16384),(ALTM,32768),(METRICS,16384)):cpu.mem_map(a,n)
    dimensions=((0,0),(0,65535),(65535,0),(65535,65535))
    metrics=b''.join(struct.pack('<IHH',0,*((1+i%83,1+i%97)if f['metrics_mode']<0 else dimensions[f['metrics_mode']]))for i in range(1500))
    cpu.mem_write(METRICS,metrics)
    for pointer,base,stride in((0x4b3710,FLAGS,128),(0x4b3a10,ALTM,256)):
        cpu.mem_write(pointer,words([base+i*stride for i in range(128)]))
    index=f['x']*128+f['y'];put(cpu,FLAGS+index,f['flags'],1);put(cpu,ALTM+index*2,f['altitude'],2)
    put(cpu,0x4ce6f4,VIEW);put(cpu,VIEW+0x140,f['zoom'],2);put(cpu,0x4b3db8,METRICS)
    for a,v in zip((0x4b3918,0x4b391c),f['origin']):put(cpu,a,v&65535,2)
    cpu.mem_write(DIRTY,struct.pack('<4i',*f['dirty']));put(cpu,TLS+20,f['seed'])
    put(cpu,0x4d7cd0,SETRECT);put(cpu,0x4d7ccc,UNIONRECT)
    cpu.mem_write(STACK-0x800,bytes([fill])*0x800);put(cpu,STACK,STOP)
    for offset,value in((4,f['x']),(8,f['y']),(12,f['marker'])):put(cpu,STACK+offset,0xa5a50000|value)
    input_packet=b''.join(bytes(cpu.mem_read(a,2))for a in(STACK+4,STACK+8,STACK+12,VIEW+0x140,0x4b3918,0x4b391c))
    input_packet+=bytes(cpu.mem_read(FLAGS+index,1))+bytes(cpu.mem_read(ALTM+index*2,2))+bytes(cpu.mem_read(TLS+20,4))+bytes(cpu.mem_read(DIRTY,16))
    native_metrics=bytes(cpu.mem_read(METRICS,1500*8));input_packet+=b''.join(native_metrics[i+4:i+8]for i in range(0,len(native_metrics),8))
    if len(input_packet)!=6035:raise RuntimeError('marker input packing')
    cpu.reg_write(UC_X86_REG_ESP,STACK)
    preserved=((UC_X86_REG_EBP,0x13572468),(UC_X86_REG_EBX,0x24681357),(UC_X86_REG_ESI,0x12344321),(UC_X86_REG_EDI,0x76543210))
    for r,v in preserved:cpu.reg_write(r,v)
    allowed=interval(pe,START,END)|function_instructions(pe,0x477937)|function_instructions(pe,0x479d15)
    for thunk,target in((0x402725,0x477937),(0x401370,0x471b67)):
        if resolve(pe,thunk)!=target:raise ValueError('marker thunk binding')
        allowed.add(thunk)
    requests=[];draws=0;visited=set();rect_calls=[]
    user32=ctypes.WinDLL('user32',use_last_error=True)
    user32.SetRect.argtypes=[ctypes.POINTER(wintypes.RECT)]+[ctypes.c_int]*4;user32.SetRect.restype=wintypes.BOOL
    user32.UnionRect.argtypes=[ctypes.POINTER(wintypes.RECT)]*3;user32.UnionRect.restype=wintypes.BOOL
    def instruction(m,a,n,data):
        nonlocal draws
        if a in(0x47f4ab,0x471b67,SETRECT,UNIONRECT):
            sp=m.reg_read(UC_X86_REG_ESP);ret=u32(m,sp);adjust=4;returned=0
            if a==0x47f4ab:
                if ret!=0x479d1a:raise RuntimeError('marker CRT TLS call')
                returned=TLS
            elif a==0x471b67:
                if ret!=0x451add or requests:raise RuntimeError('marker pixel request')
                args=[u32(m,sp+i)for i in(4,8,12,16,20)]
                args=[(v&65535)-65536 if v&32768 else v&65535 for v in args]
                if not(0<=args[0]<1500 and args[3]in(0,1)and args[4]==0):raise RuntimeError('marker sprite arguments')
                requests.append(args)
            elif a==SETRECT:
                if ret!=0x451b08 or u32(m,sp+4)!=STACK-0x1c or rect_calls:raise RuntimeError('marker SetRect frame')
                args=struct.unpack('<4i',m.mem_read(sp+8,16));rect=wintypes.RECT()
                returned=user32.SetRect(ctypes.byref(rect),*args);m.mem_write(STACK-0x1c,bytes(rect));rect_calls.append('SetRect');adjust=24
            else:
                if ret!=0x451b1c or [u32(m,sp+i)for i in(4,8,12)]!=[DIRTY,STACK-0x1c,DIRTY]or rect_calls!=['SetRect']:raise RuntimeError('marker UnionRect frame')
                first=wintypes.RECT.from_buffer_copy(bytes(m.mem_read(STACK-0x1c,16)));second=wintypes.RECT.from_buffer_copy(bytes(m.mem_read(DIRTY,16)))
                returned=user32.UnionRect(ctypes.byref(second),ctypes.byref(first),ctypes.byref(second));m.mem_write(DIRTY,bytes(second));rect_calls.append('UnionRect');adjust=16
            m.reg_write(UC_X86_REG_EAX,returned);m.reg_write(UC_X86_REG_ESP,sp+adjust);m.reg_write(UC_X86_REG_EIP,ret);return
        if a not in allowed:raise RuntimeError(f'marker escape {a:08X}')
        visited.add((a,n))
        if a==0x479d15:draws+=1
    def written(m,access,a,n,value,data):
        if not((STACK-0x800<=a and a+n<=STACK)or(a==TLS+20 and n==4)):raise RuntimeError(f'marker write {a:08X}/{n}')
    cpu.hook_add(UC_HOOK_CODE,instruction);cpu.hook_add(UC_HOOK_MEM_WRITE,written);cpu.emu_start(START,STOP,count=10000)
    if(cpu.reg_read(UC_X86_REG_EIP)!=STOP or cpu.reg_read(UC_X86_REG_ESP)!=STACK+4 or any(cpu.reg_read(r)!=v for r,v in preserved)
        or rect_calls!=(['SetRect','UnionRect']if requests else[])):raise RuntimeError('marker return/frame/rectangle calls')
    rectangle=struct.unpack('<4i',cpu.mem_read(DIRTY,16))
    output=struct.pack('<IBB5h4i',u32(cpu,TLS+20),draws,len(requests),*(requests[0]if requests else[0]*5),*rectangle)
    return dict(case=case,fill=f'{fill:02X}',input_sha256=hashlib.sha256(json.dumps(f,sort_keys=True).encode()+metrics).hexdigest(),
        input_fnv1a=fnv(input_packet),output_fnv1a=fnv(output),crt_draws=draws,requests=requests,dirty=rectangle,final_crt=u32(cpu,TLS+20)),output,visited


def run(exe,out):
    exe,out=exe.resolve(),out.resolve();root=Path('work/m1').resolve();targets=[out/'marker-sprite.json',out/'marker-sprite.bin']
    if not out.is_relative_to(root):raise ValueError('references must stay under work/m1')
    if any(p.resolve()==exe or(p.exists()and p.samefile(exe))for p in targets):raise ValueError('cannot overwrite executable')
    if any(not p.resolve().is_relative_to(root)or p.is_symlink()or(p.exists()and p.stat().st_nlink!=1)for p in targets):raise ValueError('reference targets must be unaliased under work/m1')
    payload=exe.read_bytes()
    if hashlib.sha256(payload).hexdigest()!=HASH:raise ValueError('unsupported executable SHA-256')
    pe=pefile.PE(data=payload);results=[];outputs=[];visited=set();baseline={}
    for case in range(CASE_COUNT):
        for fill in FILLS:
            result,output,instructions=execute(pe,case,fill)
            if(result,output,instructions)!=execute(pe,case,fill):raise AssertionError('marker repeat differs')
            if case in baseline and baseline[case]!=output:raise AssertionError('marker depends on stack fill')
            baseline[case]=output;results.append(result);outputs.append(output);visited.update(instructions)
    out.mkdir(parents=True,exist_ok=True);targets[1].write_bytes(b''.join(outputs))
    targets[0].write_text(json.dumps(dict(exe_sha256=HASH,scope='complete00451974 through return including cold tails00451B23..00451B61; valid map coordinates and zoom0..2',
        adapters=['CRT TLS pointer only','00471B67 pixel request, return0; no raster parity','SetRect/UnionRect execute native host USER32 numeric helpers'],
        packing='finalCRT4,draws1,requestCount1,five signed16 sprite arguments10,dirty rectangle16;32 bytes',
        unique_instructions=len(visited),combined_fnv1a=fnv(b''.join(outputs)),cases=results),indent=2)+'\n',encoding='utf-8')
    print(f'{len(results)} repeated marker cases; {len(visited)} instructions; FNV{fnv(b"".join(outputs))}')


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--exe',type=Path,required=True);p.add_argument('--out',type=Path,required=True)
    a=p.parse_args();run(a.exe,a.out)
