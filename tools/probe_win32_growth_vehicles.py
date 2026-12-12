"""Actual00429D26 zone0 ED/F8 admission and all train/ferry numeric children."""
import argparse,hashlib,json,struct
from pathlib import Path
import pefile
from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE,UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX,UC_X86_REG_EBX,UC_X86_REG_ESI,UC_X86_REG_EDI,UC_X86_REG_EBP,UC_X86_REG_ESP,UC_X86_REG_EIP
from probe_win32_entity_transport import BUILD,TEXT,UNDER,FLAGS,THINGS,RANGES,original_rules,rules
from probe_win32_dispatch import HASH,put,u32,resolve
from probe_win32_growth_access import fnv

STACK,STOP,COUNTS,ZONES,VIEW=0x2008000,0x200f000,0x3050000,0x3060000,0x2002000
PAIRS=((0,0),(3,0),(4,0),(7,1),(8,1),(9,0),(10,1),(19,2),(20,4),(23,5),(24,5),(35,3),(36,3),(44,4),(45,4),(32767,6),(32767,5),(32767,32767),(-1,-1),(-3,-1),(-4,-1),(-5,-2),(-8,-2),(-9,-2),(-10,-2),(-11,-2),(-35,-4),(-36,-4),(-32768,-32768),(32767,-1),(4,0),(36,3))
SEEDS=(1,1,2,0x4000,0x8000,0xc000,64,0x2000)
CASES=1040

def fixture(profile,native=None):
    synthetic=(512<=profile<1024) or profile>=1032;j=profile%512 if profile<1024 else 17 if (profile-1024)%8<4 else 353;kind=j//256;case=j//8%32;variant=j%8;r=rules(True) if synthetic else native
    if r is None:raise ValueError('caller original rules required')
    count,current=PAIRS[case];building=0xed if kind==0 else 0xf8
    cx,cy=(32,48) if profile<1024 else (17,29) if profile%2==0 else (2,124)
    power=(0 if variant==0 else 0x40) if profile<1024 else (0x04,0xbf,0x44,0xff)[profile%4]
    build=bytearray(16384);text=bytearray(16384);under=bytes(16384);flags=bytearray(16384);zones=bytes([0xa0 if variant==7 else 0]*16384)
    def tile(x,y,b=0,t=0,bits=0):
        if 0<=x<128 and 0<=y<128:i=x*128+y;build[i]=b;text[i]=t;flags[i]=bits
    if kind==0:
        for d in range(4):
            x,y=cx+r['tx'][d],cy+r['ty'][d]
            if variant!=6:
                for direction in range(4):tile(x+r['rx'][direction],y+r['ry'][direction],0x2c)
            tile(x,y,0x2c,t=201 if variant==7 else 0)
    else:
        for d in range(4):tile(cx+r['fx'][d],cy+r['fy'][d],t=201 if variant==7 else 0,bits=4)
    tile(cx,cy,building,bits=power)
    things=bytearray((i*37+profile*11)&255 for i in range(480))
    for i in range(40):things[i*12]=1
    holes=(3,3,0,2,1,39,3,39)[variant] if profile<1024 else 39 if kind else 3
    for i in range(1,holes+1):things[i*12]=0
    counts=[(i*257+profile*3)&65535 for i in range(256)];counts[building]=count&65535;counts[0xf8 if kind==0 else 0xed]=(-12345)&65535
    return dict(x=cx,y=cy,power=power,kind=kind,case=case,variant=variant,synthetic=synthetic,rules=r,building=building,game=(0,1,2,0xffffffff)[profile%4],feedback=SEEDS[variant],ferries=(current&65535) if kind else 0x5678,trains=(current&65535) if not kind else 0x6789,
        build=bytes(build),text=bytes(text),under=under,flags=bytes(flags),zones=zones,things=bytes(things),counts=struct.pack('<256H',*counts))

def execute(pe,profile,fill):
    f=fixture(profile,original_rules(pe));cpu=Uc(UC_ARCH_X86,UC_MODE_32);cpu.mem_map(0x400000,0x200000);cpu.mem_write(0x400000,pe.get_memory_mapped_image());cpu.mem_map(0x2000000,0x10000)
    for base,key in ((BUILD,'build'),(TEXT,'text'),(UNDER,'under'),(FLAGS,'flags'),(THINGS,'things'),(ZONES,'zones'),(COUNTS,'counts')):cpu.mem_map(base,0x10000);cpu.mem_write(base,f[key])
    for table,base in ((0x4b50f0,BUILD),(0x4b3200,TEXT),(0x4b3dd0,UNDER),(0x4b3710,FLAGS),(0x4b2df0,ZONES)):
        for i in range(128):put(cpu,table+i*4,base+i*128)
    for a,v,n in ((0x4b3034,THINGS,4),(0x4b30c8,COUNTS,4),(0x4b6780,f['game'],4),(0x4b677c,f['feedback'],4),(0x4d1860,f['ferries'],2),(0x4d1868,f['trains'],2),(0x4b202c,profile%4,2)):put(cpu,a,v,n)
    if f['synthetic']:
        r=f['rules'];cpu.mem_write(0x4d0108,struct.pack('<24h',*(r['fx']+r['fy']+r['tx']+r['ty']+r['sx']+r['sy'])));cpu.mem_write(0x4d01a0,bytes(r['a']+r['b'])+struct.pack('<8h',*(r['rx']+r['ry'])))
    cpu.mem_write(STACK-0x2000,bytes([fill])*0x2000)
    for i,v in enumerate((STOP,f['x'],f['y'])):put(cpu,STACK+i*4,v if i==0 else ((fill*0x101)<<16)|v)
    saved=(UC_X86_REG_EBP,UC_X86_REG_EBX,UC_X86_REG_ESI,UC_X86_REG_EDI);canaries=[(0x13572468+i*0x12121212)^(fill*0x1010101) for i in range(4)]
    for r,v in zip(saved,canaries):cpu.reg_write(r,v)
    cpu.reg_write(UC_X86_REG_ESP,STACK);seen=set();calls=[];gate=None;pending=None;quota=None
    ranges=RANGES+((0x429d26,0x42ac67),(0x46f668,0x46f6a0),(0x46f582,0x46f5a7))
    def instruction(m,a,n,data):
        nonlocal gate,pending,quota
        if a==0x42ac67:m.emu_stop();return
        if pending is not None and a==pending:gate=m.reg_read(UC_X86_REG_EAX)&65535;pending=None
        if a==0x477937:
            sp=m.reg_read(UC_X86_REG_ESP);m.reg_write(UC_X86_REG_EAX,VIEW);m.reg_write(UC_X86_REG_ESP,sp+4);m.reg_write(UC_X86_REG_EIP,u32(m,sp));return
        if 0x401000<=a<0x403000:
            if resolve(pe,a) not in {lo for lo,hi in ranges}|{0x477937}:raise RuntimeError(f'growth vehicle thunk {a:08X}')
        elif not any(lo<=a<hi for lo,hi in ranges):raise RuntimeError(f'growth vehicle escape {a:08X}')
        seen.add(a)
        if a in (0x42a211,0x42a27d):quota=struct.unpack('<h',struct.pack('<H',m.reg_read(UC_X86_REG_EAX)&65535))[0]
        if a in (0x46f668,0x46f582,0x46f51f,0x46f4dd,0x4453d9,0x4455c4,0x4454ab,0x445634,0x442cad,0x447ae8,0x4476ca):calls.append(a)
        if a==0x46f582:pending=u32(m,m.reg_read(UC_X86_REG_ESP))
        if a in (0x4453d9,0x4455c4):
            sp=m.reg_read(UC_X86_REG_ESP)
            if (u32(m,sp+4)&65535,u32(m,sp+8)&65535)!=(f['x'],f['y']):raise RuntimeError('growth vehicle coordinate binding')
    def written(m,access,a,n,value,data):
        spans=((STACK-0x2000,STACK),(0x4b08f8,0x4b08fa),(THINGS,THINGS+480),(TEXT,TEXT+16384),(0x4b6780,0x4b6784),(0x4b677c,0x4b6780),(0x4d1860,0x4d1862),(0x4d1868,0x4d186a))
        if not any(lo<=a and a+n<=hi for lo,hi in spans):raise RuntimeError(f'growth vehicle write {a:08X}/{n}')
    cpu.hook_add(UC_HOOK_CODE,instruction);cpu.hook_add(UC_HOOK_MEM_WRITE,written);cpu.emu_start(0x429d26,STOP,count=30000)
    if cpu.reg_read(UC_X86_REG_EIP)!=0x42ac67 or cpu.reg_read(UC_X86_REG_ESP)!=STACK-0x34 or cpu.reg_read(UC_X86_REG_EBP)!=STACK-4 or pending is not None:raise RuntimeError('growth vehicle parent boundary')
    for value,offset in zip(canaries,(4,0x2c,0x30,0x34)):
        if u32(cpu,STACK-offset)!=value:raise RuntimeError('growth vehicle saved register canary')
    for base,key in ((BUILD,'build'),(FLAGS,'flags'),(UNDER,'under'),(ZONES,'zones'),(COUNTS,'counts')):
        if bytes(cpu.mem_read(base,len(f[key])))!=f[key]:raise RuntimeError('growth vehicle read-only owner changed')
    packet=bytes(cpu.mem_read(THINGS,480))+bytes(cpu.mem_read(TEXT,16384))+bytes(cpu.mem_read(0x4b6780,4))+bytes(cpu.mem_read(0x4b677c,2))+bytes(cpu.mem_read(0x4d1860,2))+bytes(cpu.mem_read(0x4d1868,2))
    return dict(profile=profile,hash=fnv(packet),gate=gate,quota=quota,first=calls.count(0x46f668),second=calls.count(0x46f582),game=calls.count(0x46f4dd),feedback=calls.count(0x46f51f),child=0x4455c4 if 0x4455c4 in calls else 0x4453d9 if 0x4453d9 in calls else 0,calls=calls),packet,seen

def run(exe,out):
    exe,out=exe.resolve(),out.resolve();root=Path('work/m1').resolve();targets=[out/'growth-vehicles.json',out/'growth-vehicles.bin',out/'growth_vehicles_expected.h']
    if not out.is_relative_to(root) or any(not p.resolve().is_relative_to(root) or p.is_symlink() or (p.exists() and p.stat().st_nlink!=1) or p==exe or (p.exists() and p.samefile(exe)) for p in targets):raise ValueError('unaliased outputs must stay under work/m1')
    raw=exe.read_bytes()
    if hashlib.sha256(raw).hexdigest()!=HASH:raise ValueError('unsupported executable')
    pe=pefile.PE(data=raw);rows=[];packets=[];seen=set()
    for profile in range(CASES):
        baseline=None
        for fill in (0,0x5a,0xa5,0xff):
            row,packet,visited=execute(pe,profile,fill);seen.update(visited)
            if baseline is not None and baseline!=(row,packet):raise RuntimeError(f'growth vehicle fill dependence {profile}')
            baseline=row,packet
        rows.append(row);packets.append(packet)
        if profile%128==127:print('Captured',profile+1,'growth vehicle profiles',flush=True)
    native_rules=original_rules(pe)
    if any(r['first']!=1 or r['second']!=bool(fixture(r['profile'],native_rules)['power']&0x40) for r in rows):raise RuntimeError('growth vehicle gate ordering')
    if {r['gate'] for r in rows}!={None,0,1,2,3}:raise RuntimeError('growth vehicle second gate coverage')
    if {r['child'] for r in rows}!={0,0x4453d9,0x4455c4}:raise RuntimeError('growth vehicle child coverage')
    if not {-8192,8191,-3640,3640}<={r['quota'] for r in rows if r['quota'] is not None}:raise RuntimeError('exact signed quota extremes missing')
    for r,packet in zip(rows[1024:],packets[1024:]):
        f=fixture(r['profile'],native_rules)
        if bool(r['child'])!=bool(f['power']&0x40):raise RuntimeError('asymmetric coordinate/mixed-power discriminator')
        if r['child'] and struct.unpack_from('<H',packet,16870 if f['kind'] else 16872)[0]!=(7 if f['kind'] else 1):raise RuntimeError('alternate-coordinate birth discriminator')
    out.mkdir(parents=True,exist_ok=True);targets[0].write_text(json.dumps(dict(exe_sha256=HASH,scope=__doc__,cases=rows,unique_instructions=len(seen)),indent=2)+'\n',encoding='utf-8');targets[1].write_bytes(b''.join(packets))
    h='// Actual growth ED/F8 with numeric children; probe_win32_growth_vehicles.py.\n#pragma once\nstruct GrowthVehiclesExpected{unsigned hash,first,second,game,feedback,child;int gate,quota;};\ninline constexpr GrowthVehiclesExpected growthVehiclesExpected[]={\n'
    h+='\n'.join('{'+f'{hex(r["hash"])}u,{r["first"]},{r["second"]},{r["game"]},{r["feedback"]},{hex(r["child"])},{r["gate"] if r["gate"] is not None else -1},{r["quota"] if r["quota"] is not None else 32768}'+'},' for r in rows)+'\n};\n';targets[2].write_text(h,encoding='utf-8');print(f'{CASES} profiles, four fills, {len(seen)} instructions')

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--exe',type=Path,required=True);p.add_argument('--out',type=Path,required=True);a=p.parse_args();run(a.exe,a.out)
