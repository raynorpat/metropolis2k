"""Original0042B1FD renewal,0042BF8F abandonment and0042B630 F7 conversion.

Actual nested mutations, count-aware tile writer and CRT execute. Only CRT TLS
supplies a pointer. Maps, counts and streams are explicit fixture inputs; no
population, eligibility, collision or redraw behavior is inferred here.
"""
import argparse,hashlib,json,struct
from pathlib import Path
import capstone,pefile
from unicorn import UC_HOOK_CODE,UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX,UC_X86_REG_EIP,UC_X86_REG_ESP
from probe_win32_dispatch import HASH,put,u32,resolve
from probe_win32_terrain import setup,counters,BUILD,FLAGS,ZONES,COUNTS,SECTORS
from probe_win32_growth_access import fnv

STACK,STOP,TLS,VALUE=0x2008000,0x200f000,0x2001000,0x3050000
SEEDS=(0,3,4,7)
EDGES=(-1,0,1,2,124,125,126,127)


def fixture(profile):
    f=dict(kind=0,x=17,y=29,cls=1,sector=0,split=0,rotation=(profile//4)%4,seed=SEEDS[profile%4])
    if profile<320:f.update(cls=profile//4%4+1,sector=profile//16%5,rotation=profile//80)
    elif profile<576:
        j=profile-320;f.update(x=EDGES[j%8],y=EDGES[j//8%8],cls=j//64+1,sector=2)
    elif profile<832:
        j=profile-576;f.update(kind=1,cls=j//4%4+1,split=(0,1,0x80000000,0xffffffff)[j//16%4],rotation=j//64)
    elif profile<960:
        j=profile-832;f.update(kind=2,x=EDGES[j%8],y=EDGES[j//8%8])
    elif profile<976:f.update(kind=2,rotation=(profile-960)//4)
    elif profile<1008:f.update(value=(0,63,64,127,128,191,192,255)[(profile-976)//4])
    elif profile<1072:
        j=profile-1008;f.update(kind=1,x=EDGES[j%8],y=EDGES[j//8],cls=4,split=1)
    elif profile<1080:f.update(kind=1,cls=(-32768,-1,0,5,32767,0,5,-1)[profile-1072])
    elif profile<1096:
        j=profile-1080;f.update(kind=1,cls=(2,4)[j//8],split=1,seed=(2,6)[j%2],rotation=j//2%4)
    else:
        j=profile-1096;x,y=((1,126),(126,1),(65,95),(127,127))[j//4];f.update(x=x,y=y,value=64 if j//4%2==0 else 128)
    building=bytes((i*37+profile*13)&255 for i in range(16384))
    flags=bytes((i*19+profile*41)&255 for i in range(16384))
    zone_mode=profile//4%4
    zones=bytes(0xf7 if zone_mode==0 else 0xa1 if zone_mode==1 else 0x83 if zone_mode==2 else ((i*11+profile)&255)for i in range(16384))
    value=bytearray((i*73+profile*17)&63 for i in range(4096))
    if 0<=f['x']<128 and 0<=f['y']<128:value[(f['x']//2)*64+f['y']//2]=f.get('value',profile*31&255)
    f['planes']=(building,flags,zones,bytes(value))
    return f


def execute(pe,profile,fill):
    f=fixture(profile);building,flags,zones,value=f['planes'];cpu=setup(pe,building,flags,zones)
    cpu.mem_map(VALUE,0x1000);cpu.mem_write(VALUE,value)
    for row in range(64):put(cpu,0x4b3ca8+row*4,VALUE+row*64)
    put(cpu,0x4b202c,f['rotation'],2);put(cpu,TLS+20,f['seed'])
    cpu.mem_write(STACK-0x1000,bytes([fill])*0x1000)
    args=(f['x'],f['y'],f['cls'],f['sector'] if f['kind']==0 else f['split'])
    for i,v in enumerate((STOP,*args)):put(cpu,STACK+i*4,v&0xffffffff)
    cpu.reg_write(UC_X86_REG_ESP,STACK)
    roots=((0x42b1fd,0x42b559),(0x42bf8f,0x42c0f7),(0x42b630,0x42b843))
    ranges=[roots[f['kind']],(0x435488,0x4356c8)]
    if f['kind']==1:ranges.append(roots[0])
    if f['kind']!=2:ranges.append((0x479d15,0x479d37))
    decoder=capstone.Cs(capstone.CS_ARCH_X86,capstone.CS_MODE_32);thunks=set()
    for lo,hi in ranges[:1]+([roots[0]]if f['kind']==1 else []):
        for ins in decoder.disasm(pe.get_data(lo-0x400000,hi-lo),lo):
            if ins.mnemonic=='call':
                target=int(ins.op_str,16)
                if resolve(pe,target)not in (0x435488,0x479d15,0x42b1fd):raise ValueError('unexpected mutation callee')
                if target not in (0x435488,0x479d15,0x42b1fd):thunks.add(target)
    visited=set();draws=0;tile_calls=[]
    def instruction(m,a,n,data):
        nonlocal draws
        if a==STOP:m.emu_stop();return
        if a==0x47f4ab:
            sp=m.reg_read(UC_X86_REG_ESP);ret=u32(m,sp);m.reg_write(UC_X86_REG_EAX,TLS);m.reg_write(UC_X86_REG_ESP,sp+4);m.reg_write(UC_X86_REG_EIP,ret);return
        if not(a in thunks or any(lo<=a<hi for lo,hi in ranges)):raise RuntimeError(f'mutation code escaped at{a:08X}')
        visited.add(a)
        if a==0x479d15:draws+=1
        if a==0x435488:
            sp=m.reg_read(UC_X86_REG_ESP);tile_calls.append(tuple(u32(m,sp+i)&65535 for i in (4,8,12)))
    def written(m,access,a,n,v,data):
        if not any(lo<=a and a+n<=hi for lo,hi in ((STACK-0x1000,STACK),(STACK+4,STACK+6),(STACK+8,STACK+10),(BUILD,BUILD+16384),(FLAGS,FLAGS+16384),(ZONES,ZONES+16384),(COUNTS,COUNTS+512),(SECTORS,SECTORS+32),(TLS+20,TLS+24))):raise RuntimeError(f'mutation write escaped at{a:08X}/{n}')
    cpu.hook_add(UC_HOOK_CODE,instruction);cpu.hook_add(UC_HOOK_MEM_WRITE,written)
    cpu.emu_start(roots[f['kind']][0],STOP,count=50000)
    if cpu.reg_read(UC_X86_REG_EIP)!=STOP or cpu.reg_read(UC_X86_REG_ESP)!=STACK+4:raise RuntimeError('mutation did not return')
    if bytes(cpu.mem_read(VALUE,4096))!=value:raise RuntimeError('land value mutated')
    packet=b''.join(bytes(cpu.mem_read(a,n))for a,n in ((BUILD,16384),(FLAGS,16384),(ZONES,16384),(COUNTS,512),(SECTORS,32),(TLS+20,4)))
    return dict(profile=profile,hash=fnv(packet),draws=draws,tile_calls=tile_calls),visited


def run(exe,out):
    exe,out=exe.resolve(),out.resolve();root=Path('work/m1').resolve();targets=[out/'growth-buildings.json',out/'growth_buildings_expected.h']
    if not out.is_relative_to(root)or any(not p.resolve().is_relative_to(root)or p.is_symlink()or(p.exists()and p.stat().st_nlink!=1)or p==exe or(p.exists()and p.samefile(exe))for p in targets):raise ValueError('unaliased output must stay under work/m1')
    raw=exe.read_bytes()
    if hashlib.sha256(raw).hexdigest()!=HASH:raise ValueError('unsupported executable SHA256')
    pe=pefile.PE(data=raw);rows=[];visited=set()
    for profile in range(1112):
        baseline=None
        for fill in (0,0x5a,0xa5,0xff):
            row,seen=execute(pe,profile,fill);visited.update(seen)
            if baseline is not None and row!=baseline:raise RuntimeError(f'undefined mutation at profile{profile}')
            baseline=row
        rows.append(row)
    out.mkdir(parents=True,exist_ok=True);targets[0].write_text(json.dumps(dict(exe_sha256=HASH,scope=__doc__,cases=rows,unique_instructions=len(visited)),indent=2)+'\n',encoding='utf-8')
    h='// Generated by probe_win32_growth_buildings.py; original nested mutation.\n#pragma once\nstruct GrowthBuildingsExpected{unsigned hash,draws;};\n'
    h+='inline constexpr GrowthBuildingsExpected growthBuildingsExpected[]={'+','.join('{'+f'0x{r["hash"]:08X}u,{r["draws"]}'+'}'for r in rows)+'};\n';targets[1].write_text(h,encoding='utf-8')
    print(f'{len(rows)} profiles,four fills,{len(visited)} instructions,{sum(len(r["tile_calls"])for r in rows)} actual tile-writer calls')


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--exe',type=Path,required=True);p.add_argument('--out',type=Path,required=True);a=p.parse_args();run(a.exe,a.out)
