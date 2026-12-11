"""Actual00429D26 zone0 road/rail/small-bridge wear through0042AC67.

Feedback128, CRT and count-aware writes execute unchanged. Only active-view
and CRT TLS pointer lookups are adapted. Highway removal and special callbacks
are not represented by this supported-path fixture.
"""
import argparse,hashlib,json,struct
from pathlib import Path
import pefile
from unicorn import UC_HOOK_CODE,UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX,UC_X86_REG_EBP,UC_X86_REG_EIP,UC_X86_REG_ESP
from probe_win32_dispatch import HASH,put,u32,resolve
from probe_win32_terrain import setup,BUILD,FLAGS,ZONES,COUNTS,SECTORS
from probe_win32_growth_access import fnv

STACK,STOP,TLS,ACCOUNTS=0x2008000,0x200f000,0x2001000,0x3050000
IDS=tuple(range(0x1d,0x51))+tuple(range(0x5d,0x6a))+tuple(range(0x6c,0x70))
CASES=1248


def road(b):return 0x1d<=b<=0x2b or 0x3f<=b<=0x46 or b in (0x4b,0x4c) or 0x5d<=b<=0x60
def rail(b):return 0x2c<=b<=0x3e or 0x45<=b<=0x48 or b in (0x4d,0x4e) or 0x6c<=b<=0x6f


def fixture(profile):
    variant=profile%16;id=IDS[profile//16] if profile<1104 else (0x49,0x61,0x69)[(profile-1104)//48] if profile<1248 else 0x1d
    f=dict(x=16,y=28,id=id,feedback=2 if variant==0 else 0x8000 if variant==13 else 64 if variant in (1,2,5,14,15) else 0,
           seed=20057 if variant in (9,10) else 30091 if variant==12 else 0,
           rate=(0,100,0,38,39,0x10064,65535,32767,32768,0,1,-32769,-100,0,0,0)[variant],flags=profile//16%16)
    if profile<1104:
        if variant==14:f['x']=17
        elif variant==15:f['y']=29
    else:
        j=profile-1104;f.update(flags=j%16,rate=0,seed=(0,20057,30091)[j//16%3],feedback=0,x=(0,126,16)[j//16%3],y=(0,126,28)[j//16%3])
    build=bytearray((i*17+profile*3)&255 for i in range(16384));flags=bytearray((i*19+profile*41)&255 for i in range(16384));zones=bytearray((i*7+profile)&0xf0 for i in range(16384))
    for bit,(dx,dy) in enumerate(((0,0),(1,0),(0,1),(1,1))):
        i=(f['x']+dx)*128+f['y']+dy;build[i]=(0x1d,0xdd,0xe3,0x70)[bit];zones[i]=0xa7 if bit and profile%3==0 else 0xa0
        flags[i]=(flags[i]&0xfb)|(4 if f['flags']&(1<<bit) else 0)
    build[f['x']*128+f['y']]=id
    f['planes']=tuple(bytes(p) for p in (build,flags,zones));return f


def execute(pe,profile,fill):
    f=fixture(profile);cpu=setup(pe,*f['planes']);cpu.mem_map(ACCOUNTS,0x1000);put(cpu,0x4b50cc,ACCOUNTS)
    for a in range(16):put(cpu,ACCOUNTS+a*112+100,100)
    account=10 if road(f['id']) else 13 if rail(f['id']) else 11
    put(cpu,ACCOUNTS+account*112+100,f['rate']&0xffffffff)
    cpu.mem_write(STACK-0x2000,bytes([fill])*0x2000);put(cpu,TLS+20,f['seed']);put(cpu,0x4b677c,f['feedback'])
    for i,v in enumerate((STOP,f['x'],f['y'])):put(cpu,STACK+i*4,v)
    cpu.reg_write(UC_X86_REG_ESP,STACK);visited=set();crt=feedback=0;writes=[]
    def instruction(m,a,n,data):
        nonlocal crt,feedback
        if a==0x42ac67:m.emu_stop();return
        if a in (0x477937,0x47f4ab):
            sp=m.reg_read(UC_X86_REG_ESP);ret=u32(m,sp);m.reg_write(UC_X86_REG_EAX,TLS if a==0x47f4ab else 0x2002000);m.reg_write(UC_X86_REG_ESP,sp+4);m.reg_write(UC_X86_REG_EIP,ret);return
        if not(a in (0x402725,0x402bb7,0x40175d) or any(lo<=a<hi for lo,hi in ((0x429d26,0x42ac67),(0x435488,0x4356c8),(0x479d15,0x479d37),(0x46f668,0x46f6a0)))):raise RuntimeError(f'wear code escaped {a:08X}')
        visited.add(a)
        if a==0x479d15:crt+=1
        if a==0x46f668:feedback+=1
        if a==0x435488:
            sp=m.reg_read(UC_X86_REG_ESP);writes.append(tuple(u32(m,sp+i*4)&65535 for i in (1,2,3)))
    def written(m,access,a,n,v,data):
        if not any(lo<=a and a+n<=hi for lo,hi in ((STACK-0x2000,STACK),(0x4b08f8,0x4b08fa),(BUILD,BUILD+16384),(FLAGS,FLAGS+16384),(COUNTS,COUNTS+512),(SECTORS,SECTORS+32),(TLS+20,TLS+24),(0x4b677c,0x4b6780))):raise RuntimeError(f'wear write escaped {a:08X}/{n}')
    cpu.hook_add(UC_HOOK_CODE,instruction);cpu.hook_add(UC_HOOK_MEM_WRITE,written);cpu.emu_start(0x429d26,STOP,count=5000)
    if cpu.reg_read(UC_X86_REG_EIP)!=0x42ac67 or cpu.reg_read(UC_X86_REG_ESP)!=STACK-0x34 or cpu.reg_read(UC_X86_REG_EBP)!=STACK-4:raise RuntimeError('wear boundary/frame incomplete')
    if bytes(cpu.mem_read(ZONES,16384))!=f['planes'][2]:raise RuntimeError('zone plane mutated')
    packet=b''.join(bytes(cpu.mem_read(a,n)) for a,n in ((BUILD,16384),(FLAGS,16384),(ZONES,16384),(COUNTS,512),(SECTORS,32),(TLS+20,4),(0x4b677c,4)))
    return dict(profile=profile,hash=fnv(packet),crt=crt,feedback=feedback,writes=writes),packet,visited


def run(exe,out):
    exe,out=exe.resolve(),out.resolve();root=Path('work/m1').resolve();targets=[out/'growth-wear.json',out/'growth_wear_expected.h']
    if not out.is_relative_to(root) or any(not p.resolve().is_relative_to(root) or p.is_symlink() or (p.exists() and p.stat().st_nlink!=1) or p==exe or (p.exists() and p.samefile(exe)) for p in targets):raise ValueError('unaliased outputs must stay under work/m1')
    raw=exe.read_bytes()
    if hashlib.sha256(raw).hexdigest()!=HASH:raise ValueError('unsupported executable SHA256')
    pe=pefile.PE(data=raw);rows=[];visited=set()
    if any(resolve(pe,a)!=b for a,b in ((0x402725,0x477937),(0x402bb7,0x46f668),(0x40175d,0x435488))):raise ValueError('wear thunk binding')
    for profile in range(CASES):
        baseline=None
        for fill in (0,0x5a,0xa5,0xff):
            row,packet,seen=execute(pe,profile,fill);visited.update(seen)
            if baseline is not None and (row,packet)!=baseline:raise RuntimeError(f'extra stack input at {profile}')
            baseline=row,packet
        rows.append(row)
    if len(IDS)!=69 or any(r['feedback']!=1 for r in rows):raise RuntimeError('eligibility coverage changed')
    out.mkdir(parents=True,exist_ok=True);targets[0].write_text(json.dumps(dict(exe_sha256=HASH,scope=__doc__,cases=rows,unique_instructions=len(visited)),indent=2)+'\n',encoding='utf-8')
    header='// Generated by probe_win32_growth_wear.py; actual selected parent paths.\n#pragma once\nstruct GrowthWearExpected{unsigned hash,crt,feedback;};\ninline constexpr GrowthWearExpected growthWearExpected[]={'+','.join('{'+f'0x{r["hash"]:08x}u,{r["crt"]}u,{r["feedback"]}u'+'}' for r in rows)+'};\n'
    targets[1].write_text(header,encoding='utf-8');print(f'{len(rows)} profiles, four literal-packet/writer-call fills, {len(visited)} instructions')


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('--exe',type=Path,required=True);parser.add_argument('--out',type=Path,required=True);args=parser.parse_args();run(args.exe,args.out)
