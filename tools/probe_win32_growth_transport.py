"""Full00448E20 transport traversal with actual point stack helpers and CRT.

The caller supplies the single uninitialized root-cost byte[EBP-624]. Other
stack fills must not affect gameplay outputs. Queue memory/indices are bounded
ephemeral scratch, not part of the gameplay snapshot. Only CRT TLS is adapted.
"""
import argparse, hashlib, json, struct
from pathlib import Path
import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EBP, UC_X86_REG_EIP, UC_X86_REG_ESP
from probe_win32_dispatch import HASH, put, u32
from probe_win32_growth_access import fnv

STACK, STOP, TLS = 0x2008000, 0x200f000, 0x2001000
BUILD, ZONE, TEXT, UNDER, ALTM, TRAFFIC = (0x3000000+i*0x10000 for i in range(6))


def fixture(profile):
    shape=profile%20 if profile<160 else 18 if profile>=400 else 1; variant=profile//20 if profile<160 else 2
    f=dict(x=32,y=32,zone=1,load=(0,1,2,4)[variant%4],limit=100,
           seed=(0,1,11,0xffffffff)[variant%4],root=(0,0xa5)[variant//4],
           counters=(0xfffffffe,0x12345,0xffffffff))
    build,zone,text,under=([0]*16384 for _ in range(4));alt=[0]*16384
    traffic=[250 if shape%3==0 else (i*13+shape)%256 for i in range(4096)]
    def tile(x,y,b=0x1d,z=0,t=0,u=0,a=0):
        i=x*128+y;build[i],zone[i],text[i],under[i],alt[i]=b,z,t,u,a
    if shape==0:pass
    elif shape<4:
        for y in range(33,44):tile(32,y)
        if shape!=2:tile(32,44,0x70,3)
        if shape==3:f['limit']=4
    elif shape==4:
        for x in range(26,39):
            for y in range(33,41):tile(x,y,0x1d if (x+y)%4 else 0x5d)
        tile(38,41,0x70,3)
    elif shape==5:
        f.update(x=-1,y=2)
        for y in range(2,8):tile(0,y)
        tile(0,6,0x1d,0,0xfa)
    elif shape in (6,7,8,9):
        kind=(0xec,0xed,0xe9,0xec)[shape-6]
        for y in range(33,41):tile(32,y,kind,u=1 if kind==0xe9 else 0)
        if shape==8:
            tile(32,41,0xe9,u=1);tile(32,42,0xec);tile(32,43,0x70,3)
        else:tile(32,41,0x70,3)
        if shape==9:tile(32,36,0x1d)
        if shape in (7,8):
            for y in range(33,44):tile(32,y,0)
            if shape==7:
                tile(32,33,0xed);tile(32,34,0x2c);tile(32,35,0xed);tile(32,36,0x70,3)
            else:
                tile(32,33,0xe9);tile(32,34,0,u=1);tile(32,35,0xe9,u=1);tile(32,36,0x70,3)
    elif shape in (10,11,12):
        kinds=(0x3f,0x51,0x5d,0x61,0x5d,0x1d,0xec,0x1d,0xed,0x2c,0xed,0xec)
        for y,b in enumerate(kinds,33):tile(32,y,b)
        tile(32,45,0x70,3)
        if shape==11:
            for y in range(33,44):tile(31,y,0x3f,a=0x7c00)
        if shape==12:
            for y in range(33,44):tile(31,y,0x2c)
    elif shape==13:
        for y in range(33,45):tile(32,y,0xed if y in (33,37,41) else 0x2c)
        tile(32,45,0xff)
    elif shape==14:
        for y in range(33,45):tile(32,y,0xe9 if y in (33,37,41) else 0,u=1)
        tile(32,42,0xec);tile(32,43,0x1d);tile(32,44,0x70,3)
    elif shape==15:
        kinds=(0xec,0x1d,0x3f,0x3f,0x1d,0x51,0x51,0x1d,0x5d,0x61,0x5d,0xec,0x1d)
        for y,b in enumerate(kinds,33):tile(32,y,b,a=0x7c00 if y==36 else 0)
        tile(32,46,0x70,3)
    elif shape in (16,17):
        for x in range(29,36):
            for y in range(33,40):tile(x,y)
        tile(32,40,0x70,3)
        f.update(limit=0 if shape==16 else 1)
    else:
        # Long single corridor: depth512 succeeds with ring eviction;
        # depth513 is stopped before native local-array corruption.
        path=[]
        for x in range(0,12,2):
            ys=range(2,127) if x%4==0 else range(126,1,-1)
            path.extend((x,y)for y in ys)
            path.append((x+1,path[-1][1]))
        length=512 if shape==18 else 513
        for x,y in path[:length]:tile(x,y)
        x,y=path[length];tile(x,y,0x70,3)
        f.update(x=-1,y=2,limit=2000)
    if 160<=profile<384:
        f['zone']=(profile-160)//16;zone=[(profile-160)%16]*16384
    elif 384<=profile<400:
        case=profile-384
        f['load']=(-32768,-1,0,1,2,255,32767,1)[case%8]
        f['limit']=(100,100,100,100,100,100,100,-1,0,1,2,3,4,75,100,32767)[case]
    elif profile>=400:
        x,y=path[512];tile(x,y,0);tile(0,1,0x70,3)
        f.update(load=2,seed=(0,1)[profile%2],root=0 if profile<402 else 0xa5)
        traffic=[250]*4096
    f['planes']=[bytes(build),bytes(zone),bytes(text),bytes(under),struct.pack('<16384H',*alt),bytes(traffic)]
    return f


def execute(pe,profile,fill):
    f=fixture(profile);cpu=Uc(UC_ARCH_X86,UC_MODE_32)
    cpu.mem_map(0x400000,0x200000);cpu.mem_write(0x400000,pe.get_memory_mapped_image())
    cpu.mem_map(0x2000000,0x10000)
    for table,base,stride,plane,rows in zip((0x4b50f0,0x4b2df0,0x4b3200,0x4b3dd0,0x4b3a10,0x4b3540),
            (BUILD,ZONE,TEXT,UNDER,ALTM,TRAFFIC),(128,128,128,128,256,64),f['planes'],(128,128,128,128,128,64)):
        cpu.mem_map(base,0x10000);cpu.mem_write(base,plane)
        for row in range(rows):put(cpu,table+row*4,base+row*stride)
    initialized=False;visited=set();modes=set();draws=0;root_reads=0;capacity=False;evicted_backtracks=0
    ranges=((0x448e20,0x449a75),(0x40f2a6,0x40f2c5),(0x40f2cc,0x40f319),
            (0x40f366,0x40f391),(0x40f39b,0x40f3be),(0x423a11,0x423a2e),(0x479d15,0x479d37))
    thunks={0x40171c,0x401483,0x402f13,0x401064,0x4011e5}
    def instruction(m,a,size,data):
        nonlocal draws,root_reads,capacity,evicted_backtracks
        if a==STOP:m.emu_stop();return
        if a==0x47f4ab and initialized:
            sp=m.reg_read(UC_X86_REG_ESP);ret=u32(m,sp)
            m.reg_write(UC_X86_REG_EAX,TLS);m.reg_write(UC_X86_REG_ESP,sp+4);m.reg_write(UC_X86_REG_EIP,ret);return
        allowed=(0x448baa<=a<0x448ced or a==0x4013c5 or 0x449e31<=a<0x449e43) if not initialized else a in thunks or any(lo<=a<hi for lo,hi in ranges)
        if not allowed:raise RuntimeError(f'transport escaped at{a:08X}')
        visited.add(a)
        if a==0x479d15:draws+=1
        if a==0x449016:modes.add(struct.unpack('<h',m.mem_read(m.reg_read(UC_X86_REG_EBP)-4,2))[0])
        if a==0x449952 and struct.unpack('<h',m.mem_read(m.reg_read(UC_X86_REG_EBP)-6,2))[0]==1:root_reads+=1
        if a==0x449915 and struct.unpack('<H',m.mem_read(0x4b5508,2))[0]!=0:evicted_backtracks+=1
        if a==0x449895 and struct.unpack('<h',m.mem_read(m.reg_read(UC_X86_REG_EBP)-6,2))[0]>=512:
            capacity=True;m.emu_stop()
    def written(m,access,a,size,value,data):
        allowed=STACK-0x1000<=a<=STACK-size or initialized and STACK+20<=a<=STACK+22-size
        if not initialized:allowed|=0x4b1ec0<=a<=0x4b1f80-size
        else:allowed|=0x4b4068<=a<=0x4b5068-size or any(lo<=a<=hi-size for lo,hi in ((0x4b5508,0x4b550a),(0x4b3024,0x4b3026),(TLS+20,TLS+24),(TRAFFIC,TRAFFIC+4096),(0x4b11a0,0x4b11a8),(0x4b1200,0x4b1204)))
        if not allowed:raise RuntimeError(f'transport write escaped at{a:08X}/{size}')
    cpu.hook_add(UC_HOOK_CODE,instruction);cpu.hook_add(UC_HOOK_MEM_WRITE,written)
    put(cpu,STACK,STOP);cpu.reg_write(UC_X86_REG_ESP,STACK);cpu.emu_start(0x448baa,STOP,count=200)
    if cpu.reg_read(UC_X86_REG_EIP)!=STOP:raise RuntimeError('incomplete initializer')
    initialized=True
    cpu.mem_write(STACK-0x1000,bytes([fill])*0x1000);put(cpu,STACK-0x628,f['root'],1)
    for i,v in enumerate((STOP,f['x'],f['y'],f['zone'],f['load'],f['limit'])):put(cpu,STACK+i*4,v&0xffffffff)
    for a,v in zip((0x4b11a0,0x4b11a4,0x4b1200),f['counters']):put(cpu,a,v)
    put(cpu,TLS+20,f['seed']);cpu.reg_write(UC_X86_REG_ESP,STACK)
    cpu.emu_start(0x448e20,STOP,count=500000)
    if not capacity and (cpu.reg_read(UC_X86_REG_EIP)!=STOP or cpu.reg_read(UC_X86_REG_ESP)!=STACK+4):raise RuntimeError('incomplete traversal')
    for base,plane in zip((BUILD,ZONE,TEXT,UNDER,ALTM),f['planes']):
        if bytes(cpu.mem_read(base,len(plane)))!=plane:raise RuntimeError('read-only plane changed')
    connected=cpu.reg_read(UC_X86_REG_EAX) if not capacity else 0
    if connected not in (0,1):raise RuntimeError('invalid result')
    packet=struct.pack('<5I',connected,u32(cpu,TLS+20),*(u32(cpu,a)for a in (0x4b11a0,0x4b11a4,0x4b1200)))+bytes(cpu.mem_read(TRAFFIC,4096))
    return dict(profile=profile,capacity=capacity,hash=fnv(packet),draws=draws,root_reads=root_reads,evicted_backtracks=evicted_backtracks,modes=sorted(modes)),visited


def run(exe,out):
    exe,out=exe.resolve(),out.resolve();root=Path('work/m1').resolve();targets=[out/'growth-transport.json',out/'growth_transport_expected.h']
    if not out.is_relative_to(root) or any(not p.resolve().is_relative_to(root) or p.is_symlink() or (p.exists()and p.stat().st_nlink!=1) or p==exe or (p.exists()and p.samefile(exe))for p in targets):raise ValueError('unaliased outputs must stay under work/m1')
    raw=exe.read_bytes()
    if hashlib.sha256(raw).hexdigest()!=HASH:raise ValueError('unsupported executable SHA256')
    pe=pefile.PE(data=raw);rows=[];visited=set()
    for profile in range(404):
        baseline=None
        for fill in (0,0x5a,0xa5,0xff):
            row,seen=execute(pe,profile,fill);visited.update(seen)
            if baseline is not None and row!=baseline:raise RuntimeError(f'undefined extra stack input at profile{profile}')
            baseline=row
        rows.append(row)
    out.mkdir(parents=True,exist_ok=True);targets[0].write_text(json.dumps(dict(exe_sha256=HASH,scope=__doc__,cases=rows,unique_instructions=len(visited)),indent=2)+'\n',encoding='utf-8')
    h='// Generated by probe_win32_growth_transport.py; supplied root-cost byte.\n#pragma once\nstruct GrowthTransportExpected{unsigned hash,draws;bool capacity;};\n'
    h+='inline constexpr GrowthTransportExpected growthTransportExpected[]={'+','.join('{'+f'0x{r["hash"]:08x}u,{r["draws"]}u,'+str(r['capacity']).lower()+'}'for r in rows)+'};\n';targets[1].write_text(h,encoding='utf-8')
    print(f'{len(rows)} profiles,four fills,{len(visited)} instructions,modes{sorted(set(m for r in rows for m in r["modes"]))},root reads{sum(r["root_reads"]for r in rows)}')


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('--exe',type=Path,required=True);parser.add_argument('--out',type=Path,required=True);args=parser.parse_args();run(args.exe,args.out)
