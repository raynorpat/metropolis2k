"""Complete original00442FDF entity overlay and reached sprite helpers.

Graphics inputs are synthetic by default; --original-rules retains the pinned
PE rule segments while keeping explicit synthetic sprite metrics. Original
numeric callees and RNGs execute continuously. Only CRT TLS and final pixel/
shadow requests are adapted.
"""
import argparse
import hashlib
import json
from pathlib import Path
import struct
import pefile
from unicorn import UC_HOOK_CODE,UC_HOOK_MEM_WRITE
from unicorn.x86_const import (UC_X86_REG_EAX,UC_X86_REG_EBP,UC_X86_REG_EBX,
    UC_X86_REG_ESI,UC_X86_REG_EDI,UC_X86_REG_ECX,UC_X86_REG_ESP,UC_X86_REG_EIP)
from probe_win32_census_history import machine,words,fnv
from probe_win32_dispatch import HASH,put,u32,resolve
from probe_win32_power import function_instructions

START,STACK,STOP,TLS,VIEW=0x442fdf,0x2008000,0x200f000,0x2001000,0x2002000
BUILD,FLAGS,TEXT,ALTM,METRICS,THINGS,TERRAIN=(0x3000000+i*0x10000 for i in range(7))
FILLS=(0,0x5a,0xa5,0xff)
CASE_COUNT=333
RANGES=((0x442fdf,0x443746),(0x44406d,0x4448e9),(0x46f51f,0x46f554))
ROOTS={0x44342d,0x443541,0x44406d,0x444677,0x44477c,0x46f51f,0x477937,0x471b67,0x471e2a}


def tables(kind,variant,zoom):
    minimum=[0]*17
    if variant==3:minimum[kind]=zoom+1
    geometry=[(-17,23),(31,-41),(-13,19),(7,-11),(-29,37),(43,-47),(-5,17),(-23,31)]
    return [(0x4cff10,struct.pack('<17h',*[200+i*7 for i in range(17)])),
        (0x4cff38,struct.pack('<17h',*minimum)),(0x4cffa8,bytes((i*3)%11 for i in range(8))),
        (0x4cffb0,words([(0,1,0xffff,0x12340002)[i%4]for i in range(8)])),
        (0x4cffd0,bytes(i*2 for i in range(4))),(0x4cffd8,words([0,1,0x8000,0xabcdef02])),
        (0x4cffe8,bytes([4,2,1])),(0x4cffec,bytes([8,4,2])),
        (0x4cfff0,bytes(50 if i%4==0 else i%24 for i in range(25))),
        (0x4d0010,bytes((i*3)%24 for i in range(8))),
        (0x4d0018,bytes((i*5)%17 for i in range(24))),
        (0x4d0030,bytes((i*3)%4 for i in range(24))),
        (0x4d0048,bytes((i*7)%31 for i in range(24))),
        (0x4d0060,struct.pack('<24h',*[i*7-80 for i in range(24)]))]+[
        (0x4d00e8+i*4,struct.pack('<2h',*pair))for i,pair in enumerate(geometry)]


def fixture(case):
    if case>=291:
        extra=case-291;result=fixture(160 if extra<5 or extra>=10 else 176);result['index']=case%40
        if extra<10:result['building']=(0x3e,0x3f,0x48,0x49,0x4e)[extra%5]
        elif extra<18:result['record'][8]=extra-10
        else:result['route_override']=extra-18
        return result
    if case>=272:
        extra=case-272;original=(263,263,153,153,96,96,99,22,38,54,80,153,240,240,240,240,240,240,97)[extra]
        result=fixture(original);result['index']=case%40
        if extra<2:result['record'][1]=3+extra
        elif extra<4:result['record'][2]=2 if extra==2 else 128
        elif extra<7:result['minimum_override']=(-1,-32768,32767)[extra-4]
        elif extra<10:result['underground']=0
        elif extra==10:result['base_override']=1500
        elif extra==11:result['flash']=0x80000000
        elif extra<18:result['crt']=(2,4,7,6,11,0)[extra-12]
        else:result['base_override']=-5
        return result
    kind,v=divmod(case,16);p=v%4;zoom=v%3;x=(0,127,3,119)[p];y=(0,127,119,3)[p]
    phase=v%8 if kind in(1,2,3)else v%4
    if v==9 and kind in(6,9,16):phase=255
    record=[kind,phase,v&1,(x+1)%128 if v in(3,4)else x,(y+1)%128 if v==5 else y,
        (v*23)&255,(v*17)&255,(255-v*13)&255,v%8 if kind in(10,11)else(v*37)&255,(v*73)&255,0xa5,0x5a]
    building=(0x2c,0x5a,0x5b,0x4e,0x3f,0x40,0x45,0x46,0x2b,0x4f,0x70,0x71,0,0xff,0x5a,0x5b)[v]
    flags=(0,4,0xfb,0xff,2,6,0x80,0x84)[v%8]
    return dict(kind=kind,variant=v,index=case%40,x=x,y=y,zoom=zoom,record=record,building=building,flags=flags,
        altitude=(p*0x1234+0x3ff)&65535,origin=((0,0),(32760,-32760),(-32768,32767),(32000,32000))[p],
        crt=(3,9,0xffffffff,0x80000000)[p],feedback=(0,1,0x8000,0xffff)[p],
        shadow=(0xa5a5a5a5,0,0xffffffff,2)[p],underground=2 if v in(5,6)else 0x80000000 if v==14 else 0,
        train=0 if v==15 else 0x80000000 if v==14 else 2,flash=(0,1,0x8000,0xffffffff)[p],
        terrain=13 if v%3==0 else 1,metrics=0 if v==12 else 65535 if v==13 else -1)


def execute(pe,case,fill,original_rules=False):
    f=fixture(case);cpu=machine(pe)
    for base,size in((BUILD,16384),(FLAGS,16384),(TEXT,16384),(ALTM,32768),(METRICS,16384),(THINGS,4096),(TERRAIN,16384)):cpu.mem_map(base,size)
    for pointer,base,stride in((0x4b50f0,BUILD,128),(0x4b3710,FLAGS,128),(0x4b3200,TEXT,128),(0x4b3a10,ALTM,256),(0x4b2b58,TERRAIN,128)):
        cpu.mem_write(pointer,words([base+i*stride for i in range(128)]))
    index=f['x']*128+f['y'];marker=0xc9+f['index']
    for a,v,n in((BUILD+index,f['building'],1),(FLAGS+index,f['flags'],1),(TEXT+index,marker,1),(TERRAIN+index,f['terrain'],1),(ALTM+index*2,f['altitude'],2),
        (0x4b3034,THINGS,4),(0x4b3db8,METRICS,4),(0x4ce6f4,VIEW,4),(VIEW+0x140,f['zoom'],2),
        (TLS+20,f['crt'],4),(0x4b677c,f['feedback'],4),(0x4b13c0,f['shadow'],4),
        (0x4d1cd8,f['underground'],4),(0x4d1ce0,f['train'],4),(0x4cff6c,f['flash'],4)):
        put(cpu,a,v,n)
    for a,v in zip((0x4b3918,0x4b391c),f['origin']):put(cpu,a,v&65535,2)
    cpu.mem_write(THINGS+f['index']*12,bytes(f['record']))
    segments=tables(f['kind'],f['variant'],f['zoom'])
    for key,position in(('base_override',0),('minimum_override',1)):
        if key in f:
            values=list(struct.unpack('<17h',segments[position][1]));values[f['kind']]=f[key];segments[position]=(segments[position][0],struct.pack('<17h',*values))
    if 'route_override'in f:
        position=next(i for i,(a,_)in enumerate(segments)if a==0x4cfff0);values=bytearray(segments[position][1]);values[0]=f['route_override'];segments[position]=(0x4cfff0,bytes(values))
    if original_rules:segments=[(a,pe.get_data(a-0x400000,len(b)))for a,b in segments]
    for a,b in segments:cpu.mem_write(a,b)
    metric_count=2000 if original_rules else 1500
    metrics=b''.join(struct.pack('<IHH',0,1+i%83 if f['metrics']<0 else f['metrics'],1+i%97 if f['metrics']<0 else f['metrics'])for i in range(metric_count))
    cpu.mem_write(METRICS,metrics);cpu.mem_write(STACK-0x1000,bytes([fill])*0x1000);put(cpu,STACK,STOP)
    for off,v in((4,f['x']),(8,f['y']),(12,f['index'])):put(cpu,STACK+off,0xa5a50000|v)
    cpu.reg_write(UC_X86_REG_ECX,VIEW);cpu.reg_write(UC_X86_REG_ESP,STACK)
    preserved=((UC_X86_REG_EBP,0x13572468),(UC_X86_REG_EBX,0x24681357),(UC_X86_REG_ESI,0x12344321),(UC_X86_REG_EDI,0x76543210))
    for r,v in preserved:cpu.reg_write(r,v)
    packet=b''.join(bytes(cpu.mem_read(a,2))for a in(STACK+4,STACK+8,STACK+12,VIEW+0x140,0x4b3918,0x4b391c))
    packet+=bytes(cpu.mem_read(BUILD+index,1))+bytes(cpu.mem_read(FLAGS+index,1))+bytes(cpu.mem_read(TEXT+index,1))+bytes(cpu.mem_read(TERRAIN+index,1))+bytes(cpu.mem_read(ALTM+index*2,2))
    packet+=bytes(cpu.mem_read(THINGS+f['index']*12,12))
    packet+=b''.join(bytes(cpu.mem_read(a,4))for a in(TLS+20,0x4b677c,0x4b13c0,0x4d1cd8,0x4d1ce0,0x4cff6c))
    packet+=b''.join(bytes(cpu.mem_read(a,len(b)))for a,b in segments)+b''.join(metrics[i+4:i+8]for i in range(0,len(metrics),8))
    if len(packet)!=373+metric_count*4:raise RuntimeError(f'entity input packing {len(packet)}')
    allowed=function_instructions(pe,0x477937)|function_instructions(pe,0x479d15);requests=[];visited=set();crt=feedback=0
    def in_range(a):return any(lo<=a<hi for lo,hi in RANGES)
    def instruction(m,a,n,data):
        nonlocal crt,feedback
        if a==0x47f4ab:
            sp=m.reg_read(UC_X86_REG_ESP)
            if u32(m,sp)!=0x479d1a:raise RuntimeError('entity TLS return')
            m.reg_write(UC_X86_REG_EAX,TLS);m.reg_write(UC_X86_REG_ESP,sp+4);m.reg_write(UC_X86_REG_EIP,0x479d1a);return
        if a in(0x471b67,0x471e2a):
            sp=m.reg_read(UC_X86_REG_ESP);ret=u32(m,sp);call=bytes(m.mem_read(ret-5,5))
            if call[0]!=0xe8 or not in_range(ret-5):raise RuntimeError('entity pixel callsite')
            target=ret+int.from_bytes(call[1:],'little',signed=True)
            if 0x401000<=target<0x403000:target=resolve(pe,target)
            if target!=a:raise RuntimeError('entity pixel thunk')
            args=[u32(m,sp+i)&65535 for i in(4,8,12,16)]
            if a==0x471b67:
                if u32(m,sp+20)!=0:raise RuntimeError('entity draw direction')
            if args[0]>=32768 or len(requests)>=30:raise RuntimeError('entity sprite bounds')
            requests.append([0 if a==0x471b67 else 1,*args,0])
            m.reg_write(UC_X86_REG_EAX,0);m.reg_write(UC_X86_REG_ESP,sp+4);m.reg_write(UC_X86_REG_EIP,ret);return
        if not(in_range(a)or a in allowed or(0x401000<=a<0x403000 and resolve(pe,a)in ROOTS)):
            raise RuntimeError(f'entity escape {a:08X}')
        visited.add((a,n))
        if a==0x479d15:crt+=1
        if a==0x46f51f:feedback+=1
    def written(m,access,a,n,value,data):
        if not((STACK-0x1000<=a and a+n<=STACK)or(a in(TLS+20,0x4b677c,0x4b13c0)and n==4)or(a==TEXT+index and n==1)):
            raise RuntimeError(f'entity write {a:08X}/{n}')
    cpu.hook_add(UC_HOOK_CODE,instruction);cpu.hook_add(UC_HOOK_MEM_WRITE,written)
    try:cpu.emu_start(START,STOP,count=100000)
    except Exception as exc:raise RuntimeError(f'entity case{case} PC{cpu.reg_read(UC_X86_REG_EIP):08X}: {exc}')from exc
    if(cpu.reg_read(UC_X86_REG_EIP)!=STOP or cpu.reg_read(UC_X86_REG_ESP)!=STACK+16 or any(cpu.reg_read(r)!=v for r,v in preserved)):
        raise RuntimeError('entity return/frame')
    output=struct.pack('<3I4B',u32(cpu,TLS+20),u32(cpu,0x4b677c),u32(cpu,0x4b13c0),bytes(cpu.mem_read(TEXT+index,1))[0],crt,feedback,len(requests))
    output+=b''.join(struct.pack('<B5H',*r)for r in requests+[[0]*6]*(30-len(requests)))
    if len(output)!=346:raise RuntimeError('entity output packing')
    return dict(case=case,fill=f'{fill:02X}',input_sha256=hashlib.sha256(packet).hexdigest(),input_fnv1a=fnv(packet),
        output_fnv1a=fnv(output),requests=requests,crt_draws=crt,feedback_draws=feedback,marker=output[12]),output,visited


def run(exe,out,original_rules=False):
    exe,out=exe.resolve(),out.resolve();root=Path('work/m1').resolve();targets=[out/'entity-sprite.json',out/'entity-sprite.bin']
    if not out.is_relative_to(root):raise ValueError('references must stay under work/m1')
    if any(p.resolve()==exe or(p.exists()and p.samefile(exe))for p in targets):raise ValueError('cannot overwrite executable')
    if any(not p.resolve().is_relative_to(root)or p.is_symlink()or(p.exists()and p.stat().st_nlink!=1)for p in targets):raise ValueError('reference targets must be unaliased under work/m1')
    payload=exe.read_bytes()
    if hashlib.sha256(payload).hexdigest()!=HASH:raise ValueError('unsupported executable SHA-256')
    pe=pefile.PE(data=payload);results=[];outputs=[];visited=set();baseline={}
    for case in range(CASE_COUNT):
        for fill in FILLS:
            result,output,instructions=execute(pe,case,fill,original_rules)
            if(result,output,instructions)!=execute(pe,case,fill,original_rules):raise AssertionError('entity repeat differs')
            if case in baseline and baseline[case]!=output:raise AssertionError('entity depends on fill')
            baseline[case]=output;results.append(result);outputs.append(output);visited.update(instructions)
    out.mkdir(parents=True,exist_ok=True);targets[1].write_bytes(b''.join(outputs))
    targets[0].write_text(json.dumps(dict(exe_sha256=HASH,rule_source='pinned original PE'if original_rules else 'synthetic fixtures',metric_count=2000 if original_rules else 1500,scope='complete00442FDF plus all reached0044342D/00443541/0044406D/00444677/0044477C numeric helpers; types0..16 valid coordinates zoom0..2',
        environment=('pinned original rule tables; synthetic sprite metrics'if original_rules else 'explicit synthetic graphics tables and sprite metrics')+'; CRT TLS and final sprite/shadow backend requests only',
        packing='CRT4,feedback4,shadow4,marker1,CRTcount1,feedbackCount1,requestCount1,thirty11-byte(kind1,five low16 args10) slots;346bytes',
        unique_instructions=len(visited),combined_fnv1a=fnv(b''.join(outputs)),cases=results),indent=2)+'\n',encoding='utf-8')
    print(f'{len(results)} repeated entity cases; {len(visited)} instructions; FNV{fnv(b"".join(outputs))}')


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--exe',type=Path,required=True);p.add_argument('--out',type=Path,required=True)
    p.add_argument('--original-rules',action='store_true');a=p.parse_args();run(a.exe,a.out,a.original_rules)
