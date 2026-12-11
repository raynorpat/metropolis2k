"""Complete original0040F806 reward-site reservation with explicit dialog input.

Only message-box results and camera centering are adapted. Native Game-LCG,
search, eligibility, reservation, count edits and state transitions execute.
"""
import argparse
import hashlib
import json
from pathlib import Path
import struct
import pefile
from unicorn import UC_HOOK_CODE,UC_HOOK_MEM_WRITE
from unicorn.x86_const import (UC_X86_REG_EAX,UC_X86_REG_EBP,UC_X86_REG_EBX,
    UC_X86_REG_ESI,UC_X86_REG_EDI,UC_X86_REG_EIP,UC_X86_REG_ESP)
from probe_win32_census_history import machine,words,fnv
from probe_win32_dispatch import HASH,put,u32,resolve
from probe_win32_terrain import interval,counters
from probe_win32_power import function_instructions
from probe_win32_monthly_callback import demo,DEMO_HASH

START,END,STOP,STACK=0x40f806,0x40fcd1,0x200f000,0x2008000
BUILD,FLAGS,ZONES,TERRAIN,UNDER,ALTM=(0x3000000+i*0x10000 for i in range(6))
COUNTS,SECTORS=0x3060000,0x3061000
CASE_COUNT=168
FILLS=(0,0x5a,0xa5,0xff)
PACKET_SIZE=16944


def fixture(case):
    profile,seed=divmod(case,8);decision=7 if profile==15 else 0 if profile==16 else 6
    if profile==19:seed+=16 # Includes overlapping fallback sites in native seed16.
    building=bytearray([6])*16384;flags=bytearray(16384);zones=bytearray(16384)
    terrain=bytearray(16384);underground=bytearray(16384);altm=[10]*16384
    for i in range(16384):
        x,y=divmod(i,128)
        if profile==1:altm[i]=11 if (x+y)%4==0 else 10
        elif profile==2:altm[i]=10+(x+y)%2
        if profile in (3,9,10,18,19,20):terrain[i]=0 if x%6<4 and y%6<4 else 1
        if profile==18:altm[i]=10 if terrain[i]==0 else 11
        if profile==20:underground[i]=1 if(x+y)%7==0 else 0
        if profile==4:building[i]=13
        elif profile==5:flags[i]=4
        elif profile==6:zones[i]=1
        elif profile==7:underground[i]=1
        elif profile==8:underground[i]=1 if(x+y)%7==0 else 0
        elif profile==9:zones[i]=0xa8
        elif profile==10:zones[i]=7
        elif profile==11:flags[i]=128;zones[i]=0xf0;altm[i]=0xffea
        elif profile==12:building[i]=(x*3+y*7)%13
        elif profile==13:building[i]=12
        elif profile==14:building[i]=5
    if profile==17:
        data,_=demo();building,flags,zones,terrain,underground=(bytearray(data[k])for k in ('XBLD','XBIT','XZON','XTER','XUND'))
        altm=list(struct.unpack('>16384H',data['ALTM']))
    return dict(profile=profile,seed=seed,decision=decision,special=0xa5),building,flags,zones,terrain,underground,altm


def execute(pe,case,fill,extension=None):
    f,building,flags,zones,terrain,underground,altm=fixture(case)if extension is None else extension.fixture(pe,case)
    cpu=machine(pe)
    for a in (BUILD,FLAGS,ZONES,TERRAIN,UNDER):cpu.mem_map(a,0x4000)
    cpu.mem_map(ALTM,0x8000);cpu.mem_map(COUNTS,0x1000);cpu.mem_map(SECTORS,0x1000)
    planes=((BUILD,building),(FLAGS,flags),(ZONES,zones),(TERRAIN,terrain),(UNDER,underground),(ALTM,struct.pack('<16384H',*altm)))
    for a,b in planes:cpu.mem_write(a,bytes(b))
    for pointers,base,stride in ((0x4b50f0,BUILD,128),(0x4b3710,FLAGS,128),(0x4b2df0,ZONES,128),
        (0x4b2b58,TERRAIN,128),(0x4b3dd0,UNDER,128),(0x4b3a10,ALTM,256)):
        cpu.mem_write(pointers,words([base+i*stride for i in range(128)]))
    count_bytes,sector_bytes=counters();cpu.mem_write(COUNTS,count_bytes);cpu.mem_write(SECTORS,sector_bytes)
    put(cpu,0x4b30c8,COUNTS);put(cpu,0x4b3534,SECTORS);put(cpu,0x4b6780,f['seed']);put(cpu,0x4b50e4,f['special'],1)
    cpu.mem_write(STACK-0x800,bytes([fill])*0x800);put(cpu,STACK,STOP)
    preserved=((UC_X86_REG_EBP,0x13572468),(UC_X86_REG_EBX,0x24681357),(UC_X86_REG_ESI,0x12344321),(UC_X86_REG_EDI,0x76543210))
    for r,v in preserved:cpu.reg_write(r,v)
    cpu.reg_write(UC_X86_REG_ESP,STACK)
    allowed=interval(pe,START,END)|function_instructions(pe,0x46f4dd)
    for thunk,target in ((0x40115e,0x46f4dd),(0x4019b0,0x4348fc)):
        if resolve(pe,thunk)!=target:raise ValueError('special-area thunk binding')
        allowed.add(thunk)
    if extension is not None:
        extension.setup(cpu,pe,f);allowed.update(extension.allowed(pe))
    visited=set();draws=0;messages=[];effects=[];coordinates=[];writes=0
    def instruction(m,a,n,data):
        nonlocal draws
        if extension is not None and extension.adapter(m,a):return
        if a in (0x49bd69,0x4348fc):
            sp=m.reg_read(UC_X86_REG_ESP);ret=u32(m,sp)
            if a==0x49bd69:
                args=[u32(m,sp+i)for i in (4,8,12)];messages.append(args[0])
                if args[2]!=0xffffffff:raise RuntimeError('special-area dialog context')
                if len(messages)==1:
                    if args[:2]!=[0xf0,4]or ret!=0x40f81d:raise RuntimeError('special-area offer input')
                    returned=f['decision']
                else:
                    if args[0]not in (0xf1,0xf2,0xf4,0x19b)or args[1]!=0 or len(messages)!=2:raise RuntimeError('special-area follow-up dialog')
                    effect=[0,args[0],0];effects.append(effect);returned=1
                    if extension is not None:extension.special_effect(m,effect)
                m.reg_write(UC_X86_REG_EAX,returned);adjust=16
            else:
                x,y=[u32(m,sp+i)&65535 for i in (4,8)]
                if ret not in (0x40fa78,0x40fca2)or not(0<=x<128 and 0<=y<128):raise RuntimeError('special-area camera request')
                effect=[1,x,y];effects.append(effect);adjust=4
                if extension is not None:extension.special_effect(m,effect)
            m.reg_write(UC_X86_REG_ESP,sp+adjust);m.reg_write(UC_X86_REG_EIP,ret);return
        if a not in allowed:raise RuntimeError(f'special-area escape {a:08X}')
        visited.add((a,n))
        if extension is not None:extension.instruction(m,a)
        if a==0x46f4dd:draws+=1
        if a==0x40fbd9:
            frame=m.reg_read(UC_X86_REG_EBP);index=int.from_bytes(m.mem_read(frame-8,2),'little')
            coordinates.append([u32(m,frame-0x54+index*8),u32(m,frame-0x50+index*8)])
    def written(m,access,a,n,value,data):
        nonlocal writes
        ranges=((STACK-0x800,STACK),(ZONES,ZONES+16384),(COUNTS,COUNTS+512),(SECTORS,SECTORS+2),
            (0x4b6780,0x4b6784),(0x4b50e4,0x4b50e5))
        if extension is not None:ranges+=extension.write_ranges
        if not any(lo<=a and a+n<=hi for lo,hi in ranges):raise RuntimeError(f'special-area write {a:08X}/{n}')
        if extension is not None and hasattr(extension,'written'):extension.written(a)
        if ZONES<=a<ZONES+16384:writes+=1
    cpu.hook_add(UC_HOOK_CODE,instruction);cpu.hook_add(UC_HOOK_MEM_WRITE,written)
    entry,stop,returned_sp=(START,STOP,STACK+4)if extension is None else(extension.start,extension.stop,STACK)
    cpu.emu_start(entry,stop,count=1000000)
    expected_regs=extension.final_registers(preserved)if extension is not None and hasattr(extension,'final_registers')else preserved
    if(cpu.reg_read(UC_X86_REG_EIP)!=stop or cpu.reg_read(UC_X86_REG_ESP)!=returned_sp or
        any(cpu.reg_read(r)!=v for r,v in expected_regs)or len(messages)>2 or(extension is None and len(messages)==0)or len(effects)>2):raise RuntimeError('special-area return/frame/effects')
    for a,b in planes:
        if a!=ZONES and bytes(cpu.mem_read(a,len(b)))!=bytes(b):raise RuntimeError('special-area changed read-only plane')
    output=b''.join(bytes(cpu.mem_read(a,n))for a,n in ((ZONES,16384),(COUNTS,512),(SECTORS,32),(0x4b50e4,1),(0x4b6780,4)))
    output+=struct.pack('<B',len(effects))+b''.join(struct.pack('<Bhh',*e)for e in effects+[[0,0,0]]*(2-len(effects)))
    if len(output)!=PACKET_SIZE:raise RuntimeError('special-area packing')
    result=dict(case=case,fill=f'{fill:02X}',input_sha256=hashlib.sha256(json.dumps(f,sort_keys=True).encode()+b''.join(bytes(b)for _,b in planes)+count_bytes+sector_bytes).hexdigest(),
        output_fnv1a=fnv(output),draws=draws,messages=messages,effects=effects,zone_writes=writes,sites=coordinates,
        special=int.from_bytes(cpu.mem_read(0x4b50e4,1),'little'))
    if extension is not None:
        output=extension.output(cpu);result.update(extension.result());result['output_fnv1a']=fnv(output)
        result['input_sha256']=hashlib.sha256(bytes.fromhex(result['input_sha256'])+extension.input_packet).hexdigest()
    return result,output,visited


def run(exe,out):
    exe,out=exe.resolve(),out.resolve();root=Path('work/m1').resolve();targets=[out/'special-area.json',out/'special-area.bin']
    if not out.is_relative_to(root):raise ValueError('references must stay under work/m1')
    if any(p.resolve()==exe or(p.exists()and p.samefile(exe))for p in targets):raise ValueError('cannot overwrite executable')
    if any(not p.resolve().is_relative_to(root)or p.is_symlink()or(p.exists()and p.stat().st_nlink!=1)for p in targets):raise ValueError('reference targets must be unaliased under work/m1')
    payload=exe.read_bytes()
    if hashlib.sha256(payload).hexdigest()!=HASH:raise ValueError('unsupported executable SHA-256')
    pe=pefile.PE(data=payload);results=[];outputs=[];visited=set();baseline={}
    for case in range(CASE_COUNT):
        for fill in FILLS:
            result,output,instructions=execute(pe,case,fill)
            if(result,output,instructions)!=execute(pe,case,fill):raise AssertionError('native special-area repeat differs')
            if case in baseline and baseline[case]!=output:raise AssertionError('special-area depends on frame fill')
            baseline[case]=output;results.append(result);outputs.append(output);visited.update(instructions)
    out.mkdir(parents=True,exist_ok=True);targets[1].write_bytes(b''.join(outputs))
    targets[0].write_text(json.dumps(dict(exe_sha256=HASH,demo_sha256=DEMO_HASH,scope='complete0040F806 through RET0040FCD0 with original Game-LCG',
        environment_adapters=['0049BD69 explicit message-box result; later alerts recorded','004348FC camera-centering request'],
        packing='XZON16384,building counts512,sector counts32,special1,Game4,effectCount1,two5-byte effect slots(kind/id-or-x/y);16944 bytes',
        unique_instructions=len(visited),cases=results),indent=2)+'\n',encoding='utf-8')
    print(f'{len(results)} repeated special-area cases; {len(visited)} instructions; FNV{fnv(b"".join(outputs))}; states{sorted(set(r["special"]for r in results))}')


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--exe',type=Path,required=True);p.add_argument('--out',type=Path,required=True)
    a=p.parse_args();run(a.exe,a.out)
