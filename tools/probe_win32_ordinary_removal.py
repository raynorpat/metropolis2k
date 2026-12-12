"""Actual0044A2B1 ordinary route through return with origin/prefix/footprint/terrain.

Synthetic size/corner tables are supplied identically to C++ and native.
All numeric helpers execute original instructions. Present/wait/Menu callbacks inject explicit owner snapshots; no paint or timer parity is claimed.

Graphics, active view, resource initialization failure and CRT TLS are adapters;
rectangle APIs use host USER32. Explicit post-Present/wait snapshots establish
numeric call/return composition, not paint or timer callback parity.
"""
import argparse,ctypes,hashlib,json,struct
from ctypes import wintypes
from pathlib import Path
import pefile
from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE,UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX,UC_X86_REG_EBX,UC_X86_REG_ECX,UC_X86_REG_ESI,UC_X86_REG_EDI,UC_X86_REG_EBP,UC_X86_REG_ESP,UC_X86_REG_EIP
from probe_win32_dispatch import HASH,put,u32,resolve
from probe_win32_terrain import counters,WRITE,interval
from probe_win32_power import function_instructions
from probe_win32_census_history import words
from probe_win32_growth_access import fnv
from probe_win32_entity_dirty import USER
from probe_win32_bridge_chain import context,ALTM,TERRAIN,BUILD,ZONES,UNDER,TEXT,FLAGS,THINGS,METRICS,COUNTS,SECTORS,STACK,STOP,RECEIVER,ACTIVE,TLS,UNION,INTERSECT,PRESENT

CASES=224
EMPTY=STOP+64
MIC,LABELS,FRONT=0x30b0000,0x30c0000,0x2004000
TYPES=(0x06,0x1d,0x49,0x50,0x61,0x69,0x70,0x9f,0xc9,0xd0,0xd7,0xdb,0xf3,0xfb,0xfe,0xff,0x70,0xff)
SIZES=(1,1,2,2,2,2,2,3,4,3,2,2,1,0,4,4,0,1)
DX=(-1,0,1,1,1,0,-1,-1);DY=(-1,-1,-1,0,1,1,1,0)

def fixture(case):
    effective=case if case<216 else(99,159,123,207)[case-216]if case<220 else(27,72,3,159)[case-220]
    family,q=divmod(effective,12);building=TYPES[family];size=SIZES[family];x,y=17,29
    if case in(220,221):x=y=127
    if case in(222,223):x=y=0
    transport=(0x49<=building<=0x50 or 0x61<=building<=0x6b)
    bx,by=(x&~1,(y&~1)+1)if transport else(x,y+size-1)if size>1 else(x,y)
    return dict(family=family,variant=family%8,x=x,y=y,bx=bx,by=by,building=building,size=size,transport=transport,
        receiver=q%3,active=(q%3+1+family)%3,animated=bool(q//3%2),seed=(case*0x9e3779b9+0x1234567)&0xffffffff,
        rotation=65535 if case==223 else family%4,post=q>=6,slot=7 if q>=6 else 0,main=216<=case<220,
        mode=family%2,water=(0,9,31,-1)[family%4])

def cells(f):return [(f['bx']+dx,f['by']-dy)for dx in range(f['size'])for dy in range(f['size'])if 0<=f['bx']+dx<128 and 0<=f['by']-dy<128]

def execute(pe,case,fill,cache):
    f=fixture(case);image,allowed,imports=cache;allowed=allowed|function_instructions(pe,0x429d06)|interval(pe,0x43f7a7,0x43f814)|interval(pe,0x4353dd,0x435466);receiver=0x4b3818 if f.get('main')else RECEIVER
    cpu=Uc(UC_ARCH_X86,UC_MODE_32);cpu.mem_map(0x400000,0x200000);cpu.mem_write(0x400000,image);cpu.mem_map(0x2000000,0x10000)
    for base in(ALTM,TERRAIN,BUILD,ZONES,UNDER,TEXT,FLAGS,THINGS,METRICS,COUNTS,SECTORS,MIC,LABELS):cpu.mem_map(base,0x10000)
    for table,base,stride in((0x4b3a10,ALTM,256),(0x4b2b58,TERRAIN,128),(0x4b50f0,BUILD,128),(0x4b2df0,ZONES,128),(0x4b3dd0,UNDER,128),(0x4b3200,TEXT,128),(0x4b3710,FLAGS,128)):
        cpu.mem_write(table,words([base+i*stride for i in range(128)]))
    cpu.mem_write(ALTM,struct.pack('<16384H',*[(i*7+case&31)|((i*13+case*3&31)<<5)|((i*11+case*5&63)<<10)for i in range(16384)]))
    cpu.mem_write(MIC,bytes([0xa5])*1200);cpu.mem_write(LABELS,bytes((i*17+3)&255 for i in range(6400)))
    markers=(0,1,51,60,61,200,201,250)
    if f['transport']:cpu.mem_write(ALTM,bytes(32768))
    for j,(x,y)in enumerate(cells(f)):
        index=x*128+y
        for addr,value in((BUILD,(0x2c,0xca,0x70)[j%3]),(ZONES,0xe0|(7 if j%2 else 2)),(FLAGS,(j*37+case*17)&255),(UNDER,(j*11+case)%36),(TERRAIN,0 if j%3==0 else(j*17+case)%72),(TEXT,markers[(j+case)%8])):put(cpu,addr+index,value,1)
        if f['transport']:put(cpu,ALTM+index*2,5|(9<<5)|0x7c00,2)
    if f['x']>=2 and f['y']>=2:
        i=(f['x']-2)*128+f['y']-2;put(cpu,BUILD+i,0x70,1);put(cpu,ZONES+i,0x20,1)
    root=f['x']*128+f['y'];put(cpu,BUILD+root,f['building'],1);put(cpu,ZONES+root,0xf7,1);put(cpu,TERRAIN+root,0 if case%2 else 17,1);put(cpu,FLAGS+root,(cpu.mem_read(FLAGS+root,1)[0]&~4)|(4 if case%2 else 0),1)
    cpu.mem_write(THINGS,bytes((2,7,11,19,21,3,31,41,51,61,71,81)))
    if f['slot']==7:cpu.mem_write(THINGS+7*12,bytes((1+case%16,7,11,f['x'],f['y'],3,31,41,51,61,71,81)))
    if f['building']==0xd7:put(cpu,TEXT+f['bx']*128+f['by'],61,1);put(cpu,MIC+80,0xd7,1);put(cpu,MIC+84,case&31,1)
    cpu.mem_write(0x4d0548,struct.pack('<h',f['size'])*144);cpu.mem_write(0x4c3f08,struct.pack('<H',0xf0)*16)
    for a,v,n in((0x4b3fec,MIC,4),(0x4b2d98,LABELS,4),(0x4b6a8c,FRONT,4),(0x4d18b4,0 if case%2 else 0x12345678,4),(0x4b50e0,0x1234+case,2),(0x4b2ff0,0 if case%2 else 65535,2),(0x4b50d8,65535-case,2),(0x4b302c,f['mode'],2),(0x4b3418,f['water'],2)):put(cpu,a,v,n)
    cpu.mem_write(0x4cf8f8,struct.pack('<8h',*DX));cpu.mem_write(0x4cf910,struct.pack('<8h',*DY));cpu.mem_write(0x4cf950,bytes(1<<i for i in range(8)));cpu.mem_write(0x4cf7e8,bytes(7 if i&128 else 50 for i in range(256)))
    for base,value in((BUILD,0xcb),(ZONES,0xa7),(FLAGS,0xd3),(UNDER,31),(TEXT,51)):put(cpu,base+2*128+3,value,1)
    for i in range(1500):cpu.mem_write(METRICS+i*8+4,struct.pack('<2H',(i*997+case*31)&65535,(i*991+case*17)&65535))
    count_bytes,sector_bytes=counters();cpu.mem_write(COUNTS,count_bytes);cpu.mem_write(SECTORS,sector_bytes)
    origin=((100,200),(32760,-32760),(-32768,32767),(32000,32000))[f['variant']%4]
    for a,v,n in((0x4b30c8,COUNTS,4),(0x4b3534,SECTORS,4),(0x4b3034,THINGS,4),(0x4b3db8,METRICS,4),(0x4b301c,17,2),(0x4b341c,f['slot'],2),(0x4b202c,f['rotation'],2),(0x4d1cd8,0,4),(0x4d1ce4,f['variant']%2,4),(TLS+20,f['seed'],4),(0x4b3918,origin[0],2),(0x4b391c,origin[1],2),(receiver+0x140,f['receiver'],2),(ACTIVE+0x140,f['active'],2),(ACTIVE+0x142,f['variant']%2,4)):
        put(cpu,a,v,n)
    for view in(receiver,ACTIVE):
        cpu.mem_write(view+0x130,struct.pack('<4i',-100000,-100000,100000,100000));put(cpu,view+0x34,0x1001 if view==receiver else 0x2001);put(cpu,view+0x40,0)
        put(cpu,view+0x1c,0x1111 if view==receiver else 0x2222);put(cpu,view+0x44,0x11110000);put(cpu,view+0x48,7,2)
    dirty=((11,22,33,44),(0,-1000,0,0),(100,100,10,10),(-2147483648,-2147483648,2147483647,2147483647))[f['variant']%4]
    cpu.mem_write(0x4b3948,struct.pack('<4i',*dirty));cpu.mem_write(0x4b0908,bytes(16))
    cpu.mem_write(0x4b08d0,struct.pack('<4i',31,32,33,34));put(cpu,0x4b08ec,0xaa55aa55);put(cpu,0x4b13c0,0xdeadbeef);put(cpu,0x4cf650,0x11223344)
    for a,v in zip((0x4b3a00,0x4b3c24,0x4b2de4,0x4b3420),(1000,1000,0,0)):put(cpu,a,v,2)
    cpu.mem_write(0x4cf4b0,struct.pack('<72h',*[(i*7)%300 for i in range(72)]));cpu.mem_write(0x4cf540,bytes(144));cpu.mem_write(0x4c3f00,struct.pack('<4H',0x10,0x20,0x40,0x80))
    cpu.mem_write(0x4cff38,bytes(34));cpu.mem_write(0x4d00a0,bytes((i*13+17)&255 for i in range(17)));cpu.mem_write(0x4d00b8,bytes((i*19+23)&255 for i in range(17)));cpu.mem_write(0x4d00d0,bytes((i*29+31)&255 for i in range(17)))
    for name,target in(('UnionRect',UNION),('IntersectRect',INTERSECT),('UpdateWindow',PRESENT),('SetRectEmpty',EMPTY)):put(cpu,imports[name],target)
    cpu.mem_write(STACK-0x4000,bytes([fill])*0x4000);cpu.mem_write(STACK,words([STOP,(fill*0x101<<16)|f['x'],(fill*0x101<<16)|f['y'],int(f['animated'])]))
    saved=(UC_X86_REG_EBP,UC_X86_REG_EBX,UC_X86_REG_ESI,UC_X86_REG_EDI);canaries=[(0x13572468+i*0x12121212)^(fill*0x1010101)for i in range(4)]
    for r,v in zip(saved,canaries):cpu.reg_write(r,v)
    cpu.reg_write(UC_X86_REG_ECX,receiver);cpu.reg_write(UC_X86_REG_ESP,STACK)
    events=[];requests=[];seen=set();waits=draws=presents=menus=initializers=0;counter_writes=[];terrain_targets=[]
    def rect(a):return struct.unpack('<4i',cpu.mem_read(a,16))
    def event(kind,x=0,y=0,value=0,rectangle=None):events.append((kind,x,y,value,rectangle))
    adapters={0x466050:0,0x477937:0,0x40af21:8,0x471b67:0,0x47f4ab:0,0x429c65:0,0x41ea6f:4,0x44c72d:0,0x4328ed:0,UNION:12,INTERSECT:12,PRESENT:4,EMPTY:4,0x406d3c:4,0x406d93:0}
    def instruction(m,a,n,data):
        nonlocal waits,draws,presents,menus,initializers
        sp=m.reg_read(UC_X86_REG_ESP)
        if 0x401000<=a<0x403000:
            if resolve(pe,a)not in adapters and resolve(pe,a)not in allowed:raise RuntimeError('ordinary thunk escape')
            seen.add(a);return
        if a==0x43a199:
            x,y=(struct.unpack('<h',m.mem_read(sp+i,2))[0]for i in(4,8));event(2,x,y);terrain_targets.append((x,y))
            if 0<=x<128 and 0<=y<128 and m.mem_read(BUILD+x*128+y,1)[0]>4:raise RuntimeError('ordinary terrain target not cleared')
        if a==0x44a2b1 and sp!=STACK:raise RuntimeError('ordinary tail unexpectedly recurses')
        if a==0x479d15:draws+=1
        if a==0x429d06:event(8)
        if a==0x42dcfb:event(12)
        if a in adapters:
            ret=u32(m,sp);result=0
            if a in(0x406d3c,0x406d93):
                if m.reg_read(UC_X86_REG_ECX)!=FRONT:raise RuntimeError('ordinary frontend owner')
                if a==0x406d3c:
                    if ret!=0x435455 or u32(m,sp+4)!=5:raise RuntimeError('ordinary toolbar binding')
                    event(13,value=u32(m,0x4d18b4))
                else:
                    if ret!=0x435462:raise RuntimeError('ordinary menu binding')
                    event(14,value=u32(m,0x4d18b4));menus+=1
                    if f['post']:
                        put(m,TLS+20,u32(m,TLS+20)^((0xa1b2c3d4+case)&0xffffffff));put(m,0x4d18b4,u32(m,0x4d18b4)^(0x20000000|case))
                        root=f['x']*128+f['y']
                        for addr,value in((BUILD,0xca),(TERRAIN,0),(TEXT,61)):put(m,addr+root,value,1)
                        put(m,MIC+80,0x7a,1);put(m,0x4b302c,f['mode']^1,2);put(m,0x4b3418,15,2);put(m,0x4b202c,(f['rotation']+1)%4,2)
                        for target,value,width in((ACTIVE+0x140,2,2),(ACTIVE+0x142,1,4),(receiver+0x140,1,2),(0x4b3918,-1234,2),(0x4b391c,2345,2),(0x4b394c,-500-case,4)):put(m,target,value,width)
                        m.mem_write(0x4b08d0,struct.pack('<4i',61+case,62,63,64))
            elif a==0x4328ed:
                if ret!=0x42dd5e or m.reg_read(UC_X86_REG_ECX)!=receiver:raise RuntimeError('ordinary redraw initializer binding')
                initializers+=1
            elif a==0x466050:
                if m.reg_read(UC_X86_REG_ECX)!=0x1001:raise RuntimeError('ordinary bitmap owner')
                event(0);result=0x12340100
            elif a==0x477937:result=ACTIVE
            elif a==0x47f4ab:
                if ret!=0x479d1a:raise RuntimeError('ordinary TLS caller')
                result=TLS
            elif a==0x40af21:
                pointer,erase=u32(m,sp+4),u32(m,sp+8)
                if erase:
                    if m.reg_read(UC_X86_REG_ECX)!=receiver:raise RuntimeError('ordinary receiver invalidation')
                    event(9,rectangle=rect(pointer)if pointer else None)
                else:
                    if m.reg_read(UC_X86_REG_ECX)!=ACTIVE or pointer:raise RuntimeError('ordinary active invalidation')
                    event(5)
            elif a==0x471b67:
                args=tuple(u32(m,sp+i)&65535 for i in(4,8,12,16,20))
                if args[4]:raise RuntimeError('ordinary sprite mode')
                event(4,value=len(requests));requests.append(args[:4])
            elif a==0x429c65:
                if(u32(m,sp+4),u32(m,sp+8),u32(m,sp+12),u32(m,sp+16)&65535,u32(m,sp+20))!=(receiver,0x12340100,0x11110000,7,receiver+0x130):raise RuntimeError('ordinary raster arguments')
                event(7,rectangle=rect(u32(m,sp+20)))
            elif a==0x41ea6f:
                if m.reg_read(UC_X86_REG_ECX)!=0x4b6a70 or u32(m,sp+4)!=504:raise RuntimeError('ordinary sound binding')
                event(6,value=504)
            elif a==PRESENT:
                if u32(m,sp+4)!=0x1111:raise RuntimeError('ordinary Present receiver')
                if rect(0x4b08d0)!=(0,0,0,0)or u32(m,0x4b08ec)!=0:raise RuntimeError('ordinary cleanup scratch before Present')
                event(10);presents+=1
                if f['post']:
                    put(m,TLS+20,u32(m,TLS+20)^(0x5a5a1234+case))
                    for target,value,width in((ACTIVE+0x140,(f['active']+2)%3,2),(ACTIVE+0x142,(f['variant']+1)%2,4),(receiver+0x140,(f['receiver']+1)%3,2),(0x4b3918,-2000+case%71,2),(0x4b391c,3000+case%91,2),(0x4b394c,-900-case%31,4)):put(m,target,value,width)
                    m.mem_write(0x4b08d0,struct.pack('<4i',41+case,42,43,44))
            elif a==0x44c72d:
                if u32(m,sp+4)!=100:raise RuntimeError('ordinary wait duration')
                event(11,value=100);waits+=1;put(m,TLS+20,u32(m,TLS+20)^(0x12345678+waits))
                for target,value,width in((ACTIVE+0x140,(case+waits)%3,2),(ACTIVE+0x142,waits%2,4),(receiver+0x140,(f['receiver']+waits+1)%3,2),(0x4b3918,1000+case,2),(0x4b391c,2000+case,2),(0x4b394c,-700-waits,4)):put(m,target,value,width)
                m.mem_write(0x4b08d0,struct.pack('<4i',51+case,52,53,54))
                for i in range(1500):put(m,METRICS+i*8+4,(i*991+case*17+waits*97)&65535,2)
                put(m,0x4b302c,(f['mode']+waits)%2,2);put(m,0x4b3418,f['water']+(3 if waits%2 else -1),2);put(m,0x4b202c,(f['rotation']+waits)%4,2)
                root=f['x']*128+f['y'];sample=ALTM+(f['bx']*128+f['by'])*2;alt=struct.unpack('<H',m.mem_read(sample,2))[0];put(m,sample,(alt&0xffe0)|((alt+waits*3)&31),2);put(m,FLAGS+root,m.mem_read(FLAGS+root,1)[0]^4,1)
                if f['post']:put(m,BUILD+root,0xca,1)
                if f['building']==0xd7:put(m,TEXT+f['bx']*128+f['by'],61,1);put(m,MIC+80,0xd7,1);put(m,MIC+84,(case+waits)&31,1)
            elif a==EMPTY:
                if u32(m,sp+4)!=0x4b08d0:raise RuntimeError('ordinary empty rectangle destination')
                out=wintypes.RECT();result=int(USER.SetRectEmpty(ctypes.byref(out)));m.mem_write(0x4b08d0,struct.pack('<4i',out.left,out.top,out.right,out.bottom))
            elif a in(UNION,INTERSECT):
                dst,left,right=(u32(m,sp+i)for i in(4,8,12));ra=wintypes.RECT(*rect(left));rb=wintypes.RECT(*rect(right));out=wintypes.RECT()
                if dst not in(0x4b3948,0x4b0908):raise RuntimeError('ordinary rectangle destination')
                result=int((USER.UnionRect if a==UNION else USER.IntersectRect)(ctypes.byref(out),ctypes.byref(ra),ctypes.byref(rb)));m.mem_write(dst,struct.pack('<4i',out.left,out.top,out.right,out.bottom))
            m.reg_write(UC_X86_REG_EAX,result);m.reg_write(UC_X86_REG_ESP,sp+4+adapters[a]);m.reg_write(UC_X86_REG_EIP,ret);return
        if a not in allowed:raise RuntimeError(f'ordinary instruction escape {a:08X}')
        seen.add(a)
    ranges=((STACK-0x4000,STACK),(STACK+4,STACK+12),(ALTM,ALTM+32768),(BUILD,BUILD+16384),(FLAGS,FLAGS+16384),(ZONES,ZONES+16384),(TERRAIN,TERRAIN+16384),(UNDER,UNDER+16384),(TEXT,TEXT+16384),(THINGS,THINGS+480),(MIC,MIC+1200),(LABELS,LABELS+6400),(COUNTS,COUNTS+512),(SECTORS,SECTORS+32),(TLS+20,TLS+24),(0x4d18b4,0x4d18b8),(0x4b3948,0x4b3958),(0x4b0908,0x4b0918),(0x4b08ec,0x4b08f0))+tuple((a,a+2)for a in(0x4b301c,0x4b50e0,0x4b2ff0,0x4b50d8,0x4b3a00,0x4b3c24,0x4b2de4,0x4b3420))
    def written(m,access,a,n,value,data):
        if COUNTS<=a<COUNTS+512 or SECTORS<=a<SECTORS+32:counter_writes.append((a,value&65535))
        if not any(lo<=a and a+n<=hi for lo,hi in ranges):raise RuntimeError(f'ordinary write escape {a:08X}/{n}')
    cpu.hook_add(UC_HOOK_CODE,instruction);cpu.hook_add(UC_HOOK_MEM_WRITE,written)
    try:cpu.emu_start(0x44a2b1,STOP,count=20000000)
    except Exception as error:raise RuntimeError(f'ordinary case{case} fill{fill} EIP{cpu.reg_read(UC_X86_REG_EIP):08X}')from error
    if cpu.reg_read(UC_X86_REG_EIP)!=STOP or cpu.reg_read(UC_X86_REG_ESP)!=STACK+16 or any(cpu.reg_read(r)!=v for r,v in zip(saved,canaries)):raise RuntimeError('ordinary return frame')
    expected_frames=f['size']if f['animated']else 0
    if presents!=expected_frames or waits!=expected_frames or len(requests)!=expected_frames*f['size']**2:raise RuntimeError('ordinary frame lifecycle witness')
    if sum(e[0]==6 for e in events)!=int(expected_frames>0):raise RuntimeError('ordinary first-frame sound witness')
    if initializers!=1:raise RuntimeError('ordinary terminal initialization witness')
    if menus!=int(f['building']in(0xd0,0xdb,0xf3,0xff)):raise RuntimeError('ordinary feature route witness')
    packet=b''.join(bytes(cpu.mem_read(a,n))for a,n in((ALTM,32768),(BUILD,16384),(FLAGS,16384),(ZONES,16384),(TERRAIN,16384),(UNDER,16384),(TEXT,16384),(THINGS,480),(COUNTS,512),(SECTORS,32),(0x4b301c,2),(0x4b3948,16),(0x4b0908,16),(MIC,1200),(LABELS,6400),(0x4d18b4,4),(0x4b50e0,2),(0x4b2ff0,2),(0x4b50d8,2),(0x4b302c,2),(0x4b3418,2),(0x4b202c,2)))
    packet+=bytes(cpu.mem_read(0x4b08d0,16))+bytes(cpu.mem_read(0x4b13c0,4))+bytes((bool(u32(cpu,0x4cf650)),))
    packet+=b''.join(bytes(cpu.mem_read(a,2))for a in(0x4b3a00,0x4b3c24,0x4b2de4,0x4b3420))+struct.pack('<3I',u32(cpu,TLS+20),waits,draws)+b''.join(struct.pack('<4H',*r)for r in requests)+struct.pack('<I',len(events))
    for k,x,y,v,r in events:packet+=struct.pack('<BhhIB4i',k,x,y,v,r is not None,*(r or(0,0,0,0)))
    return dict(case=case,hash=fnv(packet),waits=waits,draws=draws,requests=requests,events=events,terrain=terrain_targets,counter_writes=counter_writes,initializers=initializers),packet,seen


def run(exe,out):
    exe,out=exe.resolve(),out.resolve();root=Path('work/m1').resolve();targets=[out/'ordinary-removal.json',out/'ordinary-removal.bin',out/'ordinary_removal_expected.h']
    if not out.is_relative_to(root)or any(not p.resolve().is_relative_to(root)or p.is_symlink()or(p.exists()and p.stat().st_nlink!=1)or p==exe or(p.exists()and p.samefile(exe))for p in targets):raise ValueError('unaliased outputs must stay under work/m1')
    raw=exe.read_bytes()
    if hashlib.sha256(raw).hexdigest()!=HASH:raise ValueError('unsupported executable')
    pe=pefile.PE(data=raw);cache=context(pe);rows=[];packets=[];seen=set()
    for case in range(CASES):
        baseline=None
        for fill in(0,0x5a,0xa5,0xff):
            row,packet,visited=execute(pe,case,fill,cache);seen.update(visited)
            if baseline is not None and baseline!=(row,packet):raise RuntimeError(f'ordinary fill dependence {case}')
            baseline=row,packet
        rows.append(row);packets.append(packet)
        if case%12==11:print('Captured',case+1,'ordinary routes',flush=True)
    out.mkdir(parents=True,exist_ok=True);targets[0].write_text(json.dumps(dict(exe_sha256=HASH,scope=__doc__,cases=rows,unique_instructions=len(seen)),indent=2)+'\n',encoding='utf-8');targets[1].write_bytes(b''.join(packets))
    targets[2].write_text('// Actual0044A2B1 ordinary route; probe_win32_ordinary_removal.py.\n#pragma once\ninline constexpr unsigned ordinaryRemovalExpected[]={\n'+'\n'.join(hex(r['hash'])+'u,'for r in rows)+'\n};\n',encoding='utf-8');print(f'{CASES} ordinary routes, four fills, {len(seen)} instructions')

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--exe',type=Path,required=True);p.add_argument('--out',type=Path,required=True);a=p.parse_args();run(a.exe,a.out)
