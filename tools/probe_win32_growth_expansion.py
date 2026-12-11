"""Native0042C26A candidate,0042C151 split and0042B8C7 expansion.

The predicate is pure. Mutating cases execute actual renewal, count-aware writes
and CRT; only TLS supplies a pointer. Requested fields retain16-bit bits.
"""
import argparse,hashlib,json,struct
from pathlib import Path
import pefile,capstone
from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE,UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX,UC_X86_REG_EIP,UC_X86_REG_ESP
from probe_win32_dispatch import HASH,put,u32,resolve
from probe_win32_terrain import setup,BUILD as MBUILD,FLAGS,ZONES as MZONE,COUNTS,SECTORS
from probe_win32_growth_access import fnv

STACK,STOP=0x2008000,0x200f000
BUILD,ZONE,ALTM=0x3000000,0x3010000,0x3020000
MALT,TLS=0x3050000,0x2001000
SEEDS=(0,2,3,4,6,7)


def expansion_fixture(profile,corners):
    f=dict(kind=0,x=17,y=29,cls=1,zone=3,height=(profile*7+5)&31,rotation=profile//64%4,seed=SEEDS[profile%6])
    build=bytearray([255]*16384);flags=bytes((i*19+profile*41)&255 for i in range(16384));zones=bytearray([0xa0]*16384);alt=[0xe01f]*16384
    def tile(x,y,b=0,z=3,a=None):
        if 0<=x<128 and 0<=y<128:
            if a is None:a=0x8000|f['height']
            i=x*128+y;build[i],zones[i],alt[i]=b,z,a
    def old_block(x,y,b):
        for dx in range(2):
            for dy in range(2):tile(x+dx,y-dy,b)
        for i,(dx,dy)in enumerate(((0,-1),(1,-1),(1,0),(0,0))):
            px,py=x+dx,y+dy
            if 0<=px<128 and 0<=py<128:zones[px*128+py]=3|(corners[f['rotation']*4+i]&255)
    if profile<256:
        tile(17,29,255,0xf7)
        for bit,(dx,dy)in enumerate(((1,0),(1,1),(0,1),(1,-1),(0,-1),(-1,1),(-1,0),(-1,-1))):
            if profile&(1<<bit):tile(17+dx,29+dy)
    elif profile<384:
        j=profile-256;edges=(-1,0,1,2,124,125,126,127);f.update(x=edges[j%8],y=edges[j//8%8],cls=0 if j<64 else 2)
    elif profile<512:
        j=profile-384;f.update(kind=1)
        if profile<448:f['rotation']=(0,1,2,3,4,0x8000,0xffff,0x1234)[j//4%8]
        else:
            edges=(0,1,2,17,29,125,126,127);f.update(x=edges[j%8],y=edges[j//8%8])
        tile(f['x'],f['y'],0x90,3|(0x10<<(j%4)))
    elif profile<832:
        f['cls']=3
        if profile<704:
            j=profile-512;choice=j//48;corner=j//12%4;road=(0x22,0x23,0x24,0x25,0x26,0x27,0x28,0x29,0x2a,0x2b,0x2c,0xff)[j%12]
        elif profile<768:choice=(profile-704)%4;corner=0;road=0x23
        else:
            j=profile-768;edges=(0,1,2,17,124,125,126,127);f.update(x=edges[j%8],y=edges[j//8]);choice=0;corner=0;road=0x23
        x,y=f['x']-(choice&1),f['y']+choice//2
        tile(f['x'],f['y'],255,7)
        ring=((0,0),(0,-1),(0,-2),(1,-2),(2,-2),(2,-1),(2,0),(1,0))
        for dx,dy in ring:tile(x+dx,y+dy)
        if profile>=704:
            old_block(x,y,0x90)
            if profile<768 and profile%2:old_block(x+1,y-1,0x94)
        if profile>=768:
            if x>0 and y<=126:corner,road=0,0x23
            elif x<125 and y<127:corner,road=3,0x26
            elif x>0 and y>2:corner,road=1,0x24
            else:corner,road=2,0x25
        dx,dy=((-1,1),(-1,-3),(3,-3),(3,1))[corner];tile(x+dx,y+dy,road,0,0)
    elif profile<848:
        f.update(x=-1,y=128,cls=(-1,4,5,32767)[(profile-832)//4])
    else:
        x,y=f['x'],f['y']
        ring=((0,0),(0,-1),(0,-2),(1,-2),(2,-2),(2,-1),(2,0),(1,0))
        if profile<864:
            f['cls']=3;mask=profile-848
            for px in range(x-1,x+3):
                for py in range(y-2,y+2):tile(px,py)
            for bit,(dx,dy,b)in enumerate(((3,-3,0x25),(-2,-3,0x24),(3,2,0x26),(-2,2,0x23))):
                if mask&(1<<bit):tile(x+dx,y+dy,b,0,0)
        else:
            j=profile-864
            if profile<880 and j<8:
                tile(x,y,255,0xf7)
                for dx,dy in ((1,0),(0,1),(1,1)):tile(x+dx,y+dy)
                px,py=x+1,y
                if j==0:tile(px,py,0x8b)
                elif j==1:tile(px,py,0x8c)
                elif j==2:tile(px,py,0,3,0x8000|((f['height']+1)&31))
                elif j==3:tile(px,py,0,4)
                elif j==4:tile(px,py,0,0xf3)
                elif j==5:tile(px,py,0,3,0xfc00|f['height'])
                elif j==6:f['zone']=0x103
                else:
                    f['zone']=1
                    for dx,dy in ((1,0),(0,1),(1,1)):tile(x+dx,y+dy,0,1)
            else:
                f['cls']=3;tile(x,y,255,7)
                for dx,dy in ring:tile(x+dx,y+dy)
                tile(x-1,y+1,0x23,0,0)
                if profile<880:
                    sub=j-8;old_block(x,y,0xad);px,py=x,y-1
                    if sub==1:build[px*128+py]=0xae
                    elif sub==2:alt[px*128+py]=0x8000|((f['height']+1)&31)
                    elif sub==3:zones[px*128+py]=(zones[px*128+py]&0xf0)|4
                    elif sub==4:zones[px*128+py]=0xe3
                    elif sub==5:alt[px*128+py]=0xfc00|f['height']
                    elif sub==6:f['zone']=0x103
                    elif sub==7:
                        f['zone']=1
                        for px in range(x,x+3):
                            for py in range(y-2,y+1):zones[px*128+py]=(zones[px*128+py]&0xf0)|1
                elif profile<1072:
                    j=profile-880;slot=j//24;marker=j//6%4;f.update(rotation=slot%4,seed=SEEDS[j%6])
                    dx,dy=ring[slot];tile(x+dx,y+dy,0x90,3|(0x10<<marker))
                else:
                    j=profile-1072;f.update(rotation=j//6,seed=SEEDS[j%6])
                    tile(x,y,0x90,3|(0x10<<f['rotation']))
                    tile(x+2,y-2,0x94,3|(0x10<<((f['rotation']+2)&3)))
    f['planes']=(bytes(build),flags,bytes(zones),struct.pack('<16384H',*alt))
    return f


def capture_expansion(pe,profile,fill,corners):
    f=expansion_fixture(profile,corners);build,flags,zones,alt=f['planes'];cpu=setup(pe,build,flags,zones)
    cpu.mem_map(MALT,32768);cpu.mem_write(MALT,alt)
    for row in range(128):put(cpu,0x4b3a10+row*4,MALT+row*256)
    put(cpu,0x4b202c,f['rotation'],2);put(cpu,TLS+20,f['seed']);cpu.mem_write(STACK-0x2000,bytes([fill])*0x2000)
    for i,v in enumerate((STOP,f['x'],f['y'],f['cls'],f['zone'])):put(cpu,STACK+i*4,v&0xffffffff)
    cpu.reg_write(UC_X86_REG_ESP,STACK)
    expansion=(0x42b8c7,0x42be34);split=(0x42c151,0x42c232);renew=(0x42b1fd,0x42b559)
    ranges=[split,renew,(0x435488,0x4356c8),(0x479d15,0x479d37)]
    if f['kind']==0:ranges+=[expansion,(0x42c26a,0x42c358)]
    thunks=set();decoder=capstone.Cs(capstone.CS_ARCH_X86,capstone.CS_MODE_32)
    for lo,hi in ([expansion]if f['kind']==0 else [])+[split,renew]:
        for ins in decoder.disasm(pe.get_data(lo-0x400000,hi-lo),lo):
            if ins.mnemonic=='call':
                target=int(ins.op_str,16)
                if resolve(pe,target)not in (0x42c26a,0x42c151,0x42b1fd,0x435488,0x479d15):raise ValueError('unexpected expansion callee')
                if not any(a<=target<b for a,b in ranges):thunks.add(target)
    visited=set();draws=0;checks=[];splits=[];renewals=[]
    def instruction(m,a,n,data):
        nonlocal draws
        if a==STOP:m.emu_stop();return
        if a==0x47f4ab:
            sp=m.reg_read(UC_X86_REG_ESP);ret=u32(m,sp);m.reg_write(UC_X86_REG_EAX,TLS);m.reg_write(UC_X86_REG_ESP,sp+4);m.reg_write(UC_X86_REG_EIP,ret);return
        if not(a in thunks or any(lo<=a<hi for lo,hi in ranges)):raise RuntimeError(f'expansion code escaped at{a:08X}')
        visited.add(a)
        if a==0x479d15:draws+=1
        if a in (0x42c26a,0x42c151,0x42b1fd):
            sp=m.reg_read(UC_X86_REG_ESP);values=tuple(u32(m,sp+i*4)&65535 for i in range(1,6 if a==0x42c26a else 3 if a==0x42c151 else 5))
            (checks if a==0x42c26a else splits if a==0x42c151 else renewals).append(values)
    def written(m,access,a,n,v,data):
        if not any(lo<=a and a+n<=hi for lo,hi in ((STACK-0x2000,STACK),(STACK+4,STACK+6),(STACK+8,STACK+10),(MBUILD,MBUILD+16384),(FLAGS,FLAGS+16384),(MZONE,MZONE+16384),(COUNTS,COUNTS+512),(SECTORS,SECTORS+32),(TLS+20,TLS+24))):raise RuntimeError(f'expansion write escaped at{a:08X}/{n}')
    cpu.hook_add(UC_HOOK_CODE,instruction);cpu.hook_add(UC_HOOK_MEM_WRITE,written)
    cpu.emu_start(split[0]if f['kind']==1 else expansion[0],STOP,count=50000)
    if cpu.reg_read(UC_X86_REG_EIP)!=STOP or cpu.reg_read(UC_X86_REG_ESP)!=STACK+4:raise RuntimeError('incomplete expansion')
    if bytes(cpu.mem_read(MALT,32768))!=alt:raise RuntimeError('altitude mutated')
    packet=b''.join(bytes(cpu.mem_read(a,n))for a,n in ((MBUILD,16384),(FLAGS,16384),(MZONE,16384),(COUNTS,512),(SECTORS,32),(TLS+20,4)))
    return dict(profile=profile,hash=fnv(packet),draws=draws,checks=checks,splits=splits,renewals=renewals),packet,visited


def candidate_fixture(profile):
    f=dict(x=17,y=29,id=profile%256,alt=0xa5ad,actual_zone=0xa3,height=13,zone=3,ceiling=(0x8c,0xae,256)[profile//256%3])
    if 768<=profile<1024:
        j=profile-768;f.update(id=j*37&255,alt=j*913&65535,actual_zone=j*11&255,ceiling=256)
        f['height']=f['alt']&31;f['zone']=f['actual_zone']&15
        if j%8==1:f['height']+=32
        elif j%8==2:f['height']-=32
        elif j%8==3:f['zone']+=16
        elif j%8==4:f['zone']+=256
        elif j%8==5:f['zone']|=0x8000
        elif j%8==6:f['height']+=1
        elif j%8==7:f['zone']=(f['zone']+1)&15
    elif profile>=1024:
        edges=(-32768,-1,0,1,126,127,128,32767);j=profile-1024
        f.update(id=0x70,alt=0xf01f,actual_zone=0x87,height=31,zone=7,ceiling=0x8c)
        if profile<1088:f.update(x=edges[j%8],y=edges[j//8])
        else:f['ceiling']=(-32768,-1,0,1,112,113,255,256,32767,140,174,100,50,2,3,4)[profile-1088]
    return f


def capture_candidates(pe):
    cpu=Uc(UC_ARCH_X86,UC_MODE_32);cpu.mem_map(0x400000,0x200000);cpu.mem_write(0x400000,pe.get_memory_mapped_image())
    cpu.mem_map(0x2000000,0x10000)
    for base,size in ((BUILD,16384),(ZONE,16384),(ALTM,32768)):cpu.mem_map(base,size)
    cpu.mem_write(BUILD,bytes([255])*16384);cpu.mem_write(ZONE,bytes([15])*16384);cpu.mem_write(ALTM,struct.pack('<H',31)*16384)
    for table,base,stride in ((0x4b50f0,BUILD,128),(0x4b2df0,ZONE,128),(0x4b3a10,ALTM,256)):
        for row in range(128):put(cpu,table+row*4,base+row*stride)
    visited=set()
    def instruction(m,a,n,data):
        if a==STOP:m.emu_stop();return
        if not 0x42c26a<=a<0x42c358:raise RuntimeError(f'candidate escaped at{a:08X}')
        visited.add(a)
    def written(m,access,a,n,v,data):
        if not STACK-256<=a<=STACK-n:raise RuntimeError(f'candidate write at{a:08X}/{n}')
    cpu.hook_add(UC_HOOK_CODE,instruction);cpu.hook_add(UC_HOOK_MEM_WRITE,written)
    rows=[]
    for profile in range(1104):
        f=candidate_fixture(profile);valid=0<=f['x']<128 and 0<=f['y']<128;index=f['x']*128+f['y']if valid else None
        if valid:
            put(cpu,BUILD+index,f['id'],1);put(cpu,ZONE+index,f['actual_zone'],1);put(cpu,ALTM+index*2,f['alt'],2)
        baseline=None
        for fill in (0,0x5a,0xa5,0xff):
            cpu.mem_write(STACK-256,bytes([fill])*256)
            for i,v in enumerate((STOP,f['x'],f['y'],f['height'],f['zone'],f['ceiling'])):put(cpu,STACK+i*4,v&0xffffffff)
            cpu.reg_write(UC_X86_REG_ESP,STACK);cpu.reg_write(UC_X86_REG_EAX,0xdeadbeef);cpu.emu_start(0x42c26a,STOP,count=200)
            if cpu.reg_read(UC_X86_REG_EIP)!=STOP or cpu.reg_read(UC_X86_REG_ESP)!=STACK+4:raise RuntimeError('incomplete candidate')
            result=cpu.reg_read(UC_X86_REG_EAX)
            if result not in (0,1)or baseline is not None and result!=baseline:raise RuntimeError('undefined candidate output')
            baseline=result
        rows.append(dict(profile=profile,accepted=bool(baseline)))
        if valid:put(cpu,BUILD+index,255,1);put(cpu,ZONE+index,15,1);put(cpu,ALTM+index*2,31,2)
    return rows,visited


def run(exe,out):
    exe,out=exe.resolve(),out.resolve();root=Path('work/m1').resolve();targets=[out/'growth-expansion.json',out/'growth_expansion_expected.h']
    if not out.is_relative_to(root)or any(not p.resolve().is_relative_to(root)or p.is_symlink()or(p.exists()and p.stat().st_nlink!=1)or p==exe or(p.exists()and p.samefile(exe))for p in targets):raise ValueError('unaliased output must stay under work/m1')
    raw=exe.read_bytes()
    if hashlib.sha256(raw).hexdigest()!=HASH:raise ValueError('unsupported executable SHA256')
    pe=pefile.PE(data=raw);rows,visited=capture_candidates(pe);mutations=[]
    corners=struct.unpack('<16H',pe.get_data(0xc3f08,32))
    for profile in range(1096):
        baseline=None
        for fill in (0,0x5a,0xa5,0xff):
            row,packet,seen=capture_expansion(pe,profile,fill,corners);visited.update(seen)
            if baseline is not None and (row,packet)!=baseline:raise RuntimeError(f'undefined expansion at profile{profile}')
            baseline=(row,packet)
        mutations.append(row)
    out.mkdir(parents=True,exist_ok=True);targets[0].write_text(json.dumps(dict(exe_sha256=HASH,scope=__doc__,candidates=rows,mutations=mutations,unique_instructions=len(visited)),indent=2)+'\n',encoding='utf-8')
    h='// Generated by probe_win32_growth_expansion.py; actual original expansion.\n#pragma once\n'
    h+='inline constexpr bool growthCandidateExpected[]={'+','.join(str(r['accepted']).lower()for r in rows)+'};\n'
    h+='struct GrowthExpansionExpected{unsigned hash,draws;};\ninline constexpr GrowthExpansionExpected growthExpansionExpected[]={'+','.join('{'+f'0x{r["hash"]:08X}u,{r["draws"]}'+'}'for r in mutations)+'};\n';targets[1].write_text(h,encoding='utf-8')
    print(f'{len(rows)} candidates,{len(mutations)} mutation profiles,four fills,{len(visited)} instructions')


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--exe',type=Path,required=True);p.add_argument('--out',type=Path,required=True);a=p.parse_args();run(a.exe,a.out)
