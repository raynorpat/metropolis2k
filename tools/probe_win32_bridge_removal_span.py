"""Actual0044A706..0044AAA4 bridge span with real dirty, writer and CRT helpers.

Direct cached-frame inputs prove this body, not parent admission or traversal.
Active-view, raster/invalidation and CRT TLS are explicit adapter boundaries.
"""
import argparse,hashlib,json,struct,ctypes
from ctypes import wintypes
from pathlib import Path
import pefile
from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE,UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX,UC_X86_REG_EBX,UC_X86_REG_ECX,UC_X86_REG_EDX,UC_X86_REG_ESI,UC_X86_REG_EDI,UC_X86_REG_EBP,UC_X86_REG_ESP,UC_X86_REG_EIP
from probe_win32_dispatch import HASH,put,u32,resolve
from probe_win32_terrain import interval,counters,WRITE,WRITE_END
from probe_win32_power import function_instructions
from probe_win32_census_history import words
from probe_win32_growth_access import fnv
from probe_win32_entity_dirty import USER

START,END,FRAME,VIEW,TLS=0x44a706,0x44aaa4,0x2009000,0x2002000,0x2001000
UNION=0x200f100
ALTM,TERRAIN,BUILD,ZONES,UNDER,TEXT,FLAGS,THINGS,METRICS,COUNTS,SECTORS=(0x3000000+i*0x10000 for i in range(11))
CASES=770

def fixture(case):
    q=case if case<144 else(case-144)%144;v=q//18
    size=1 if case<144 else 2;kind=13+(case-144)//144 if case>=144 else -32768
    x,y=((17,29),(0,0),(126,126),(127,127),(1,126),(126,1),(64,65),(63,62))[v]
    animated=bool(q//9%2);receiver=q%3;active=q//3%3
    if case>=720:
        q=case-720;v=q%8;size=1+q//16;kind=13+2*(q%2);animated=False;receiver=65535
        x,y=((-1,10),(10,-1),(-1,-1),(128,10),(10,128),(-32768,10),(32767,10),(127,127))[v]
    origins=((0,0),(32760,-32760),(-32768,32767),(32000,32000))
    result=dict(x=x,y=y,size=size,kind=kind,animated=animated,receiver=receiver,active=active,v=v,
        origin=origins[v%4],clip=(-1,-1,1,1)if v%3==0 else(-100000,-100000,100000,100000),
        automatic=(0,1,0x80000000,0xffffffff)[v%4],seed=(case*0x9e3779b9+0x1234567)&0xffffffff,
        dirty=((11,22,33,44),(0,-1000,0,0),(100,100,10,10),(-2147483648,-2147483648,2147483647,2147483647))[v%4],
        root=0x51+v%12 if size==1 else(0x49,0x61,0x6a,0x6b)[(kind-13)%4])
    if case==752:result.update(x=127,y=127,size=2,kind=15,animated=True,receiver=2,active=0,v=1,origin=(32760,-32760),clip=(-1,-1,1,1),automatic=1,seed=11,dirty=(0,-1000,0,0),root=0x6a)
    if case==753:result.update(x=17,y=29,size=2,kind=14,animated=True,receiver=1,active=2,v=2,origin=(-32768,32767),clip=(-100000,-100000,100000,100000),automatic=0x80000000,dirty=(100,100,10,10),root=0x61)
    if case>=754:result.update(x=17,y=29,size=2,kind=14,animated=bool(case%2),receiver=(case-754)//3%3,active=(case-754)%3,v=1,origin=(32760,-32760),clip=(-100000,-100000,100000,100000),automatic=1,dirty=(0,-1000,0,0),root=0x61)
    return result

def execute(pe,case,fill,allowed):
    f=fixture(case);cpu=Uc(UC_ARCH_X86,UC_MODE_32);cpu.mem_map(0x400000,0x200000);cpu.mem_write(0x400000,pe.get_memory_mapped_image());cpu.mem_map(0x2000000,0x10000)
    imports={i.name.decode():i.address for e in pe.DIRECTORY_ENTRY_IMPORT for i in e.imports if i.name};put(cpu,imports['UnionRect'],UNION)
    for base in(ALTM,TERRAIN,BUILD,ZONES,UNDER,TEXT,FLAGS,THINGS,METRICS,COUNTS,SECTORS):cpu.mem_map(base,0x10000)
    cpu.mem_write(ALTM,struct.pack('<H',3|(9<<5))*16384)
    for table,base,stride in((0x4b3a10,ALTM,256),(0x4b2b58,TERRAIN,128),(0x4b50f0,BUILD,128),(0x4b2df0,ZONES,128),(0x4b3dd0,UNDER,128),(0x4b3200,TEXT,128),(0x4b3710,FLAGS,128)):
        cpu.mem_write(table,words([base+i*stride for i in range(128)]))
    for i,(dx,dy)in enumerate(((0,0),(0,1),(1,1),(1,0))):
        x=(f['x']+dx+32768)%65536-32768;y=(f['y']+dy+32768)%65536-32768
        if 0<=x<128 and 0<=y<128:
            index=x*128+y;put(cpu,BUILD+index,f['root']if i==0 else(0xdd,0xf2,0xff)[i-1],1)
            put(cpu,ZONES+index,(0,0x80,0xf0,0x10)[f['v']%4]|(7 if(f['v']+i)%2 else 2),1)
            put(cpu,FLAGS+index,(f['v']*17+i*43)&255,1);put(cpu,TEXT+index,(0,1,51,200,201,240,0,1)[f['v']],1)
    if case==753:put(cpu,ALTM+(17*128+29)*2,3|(23<<5),2)
    if case>=754:
        cpu.mem_write(THINGS,bytes((case-753,7,11,17,29,3,31,41,51,61,71,81)))
        for dx,dy in((0,0),(0,1),(1,1),(1,0)):put(cpu,TEXT+(17+dx)*128+29+dy,201,1)
    cpu.mem_write(0x4cff38,bytes(34));cpu.mem_write(0x4d00a0,bytes((i*13+17)&255 for i in range(17)));cpu.mem_write(0x4d00b8,bytes((i*19+23)&255 for i in range(17)));cpu.mem_write(0x4d00d0,bytes((i*29+31)&255 for i in range(17)))
    for i in range(1500):cpu.mem_write(METRICS+i*8+4,struct.pack('<2H',(i*997+f['v']*31)&65535,(i*991+f['v']*17)&65535))
    count_bytes,sector_bytes=counters();cpu.mem_write(COUNTS,count_bytes);cpu.mem_write(SECTORS,sector_bytes)
    for a,v,n in((0x4b30c8,COUNTS,4),(0x4b3534,SECTORS,4),(0x4b3034,THINGS,4),(0x4b3db8,METRICS,4),(VIEW+0x140,f['active'],2),(VIEW+0x142,f['automatic'],4),(0x4b3918,f['origin'][0],2),(0x4b391c,f['origin'][1],2),(0x4d1cd8,0,4),(0x4d1ce4,f['v']%2,4),(0x4b202c,0,2),(TLS+20,f['seed'],4)):put(cpu,a,v,n)
    cpu.mem_write(VIEW+0x130,struct.pack('<4i',*f['clip']));cpu.mem_write(0x4b3948,struct.pack('<4i',*f['dirty']))
    for a,v in zip((0x4b3a00,0x4b3c24,0x4b2de4,0x4b3420),(1000,1000,0,0)):put(cpu,a,v,2)
    cpu.mem_write(0x4cf4b0,struct.pack('<72h',*[(i*7)%300 for i in range(72)]));cpu.mem_write(0x4cf540,bytes(144));cpu.mem_write(0x4c3f00,struct.pack('<4H',0x10,0x20,0x40,0x80))
    cpu.mem_write(FRAME-0x2000,bytes([fill])*0x2000)
    for offset,v,n in((-8,f['x'],2),(-6,f['y'],2),(-0x14,f['size'],2),(-0xc,500*f['receiver']if f['animated']else 0,2),(-0x20,4<<f['receiver']if f['animated']else 0,2),(-0x1c,2<<f['receiver']if f['animated']else 0,2),(-0x18,3<<f['receiver']if f['animated']else 0,2),(0x10,f['animated'],4)):put(cpu,FRAME+offset,v,n)
    for reg in(UC_X86_REG_EAX,UC_X86_REG_EBX,UC_X86_REG_ECX,UC_X86_REG_EDX,UC_X86_REG_ESI,UC_X86_REG_EDI):cpu.reg_write(reg,fill*0x1010101)
    cpu.reg_write(UC_X86_REG_EDI,(fill*0x101<<16)|(f['kind']&65535));cpu.reg_write(UC_X86_REG_EBP,FRAME);cpu.reg_write(UC_X86_REG_ESP,FRAME-0x100)
    requests=[];events=[];draws=0;seen=set()
    def event(kind,x=0,y=0,value=0):events.append((kind,x,y,value))
    def instruction(m,a,n,data):
        nonlocal draws
        if 0x401000<=a<0x403000:
            if resolve(pe,a)not in(0x42e439,0x443c05,0x477937,0x40af21,0x435488,0x471b67,0x44c28c):raise RuntimeError('span thunk escape')
            seen.add(a);return
        if a==0x479d15:draws+=1
        if a in(0x42e439,WRITE):
            sp=m.reg_read(UC_X86_REG_ESP);event(0 if a==0x42e439 else 3,*[struct.unpack('<h',m.mem_read(sp+i,2))[0]for i in(4,8)])
        if a in(0x477937,0x40af21,0x471b67,0x47f4ab,UNION):
            sp=m.reg_read(UC_X86_REG_ESP);ret=u32(m,sp);adjust=0;result=0
            if a==0x477937:result=VIEW
            elif a==0x47f4ab:
                if ret!=0x479d1a:raise RuntimeError('span TLS caller')
                result=TLS
            elif a==0x40af21:
                if m.reg_read(UC_X86_REG_ECX)!=VIEW or u32(m,sp+4)or u32(m,sp+8):raise RuntimeError('span invalidation')
                adjust=8;event(2)
            elif a==UNION:
                dst,left,right=(u32(m,sp+i)for i in(4,8,12))
                if dst!=0x4b3948:raise RuntimeError('span union destination')
                ra=wintypes.RECT(*struct.unpack('<4i',m.mem_read(left,16)));rb=wintypes.RECT(*struct.unpack('<4i',m.mem_read(right,16)));out=wintypes.RECT()
                result=int(USER.UnionRect(ctypes.byref(out),ctypes.byref(ra),ctypes.byref(rb)));m.mem_write(dst,struct.pack('<4i',out.left,out.top,out.right,out.bottom));adjust=12
            else:
                args=tuple(u32(m,sp+i)&65535 for i in(4,8,12,16,20))
                if args[4]!=0:raise RuntimeError('span sprite mode')
                event(1,value=len(requests));requests.append(args[:4])
            m.reg_write(UC_X86_REG_EAX,result);m.reg_write(UC_X86_REG_ESP,sp+4+adjust);m.reg_write(UC_X86_REG_EIP,ret);return
        if a not in allowed:raise RuntimeError(f'span instruction escape {a:08X}')
        seen.add(a)
    ranges=((FRAME-0x2000,FRAME),(0x4b3948,0x4b3958),(TLS+20,TLS+24),(BUILD,BUILD+16384),(ZONES,ZONES+16384),(FLAGS,FLAGS+16384),(COUNTS,COUNTS+512),(SECTORS,SECTORS+32))+tuple((a,a+2)for a in(0x4b3a00,0x4b3c24,0x4b2de4,0x4b3420))
    def written(m,access,a,n,value,data):
        if not any(lo<=a and a+n<=hi for lo,hi in ranges):raise RuntimeError(f'span write escape {a:08X}/{n}')
    cpu.hook_add(UC_HOOK_CODE,instruction);cpu.hook_add(UC_HOOK_MEM_WRITE,written)
    try:cpu.emu_start(START,END,count=100000)
    except Exception as error:raise RuntimeError(f'span case{case} fill{fill} EIP{cpu.reg_read(UC_X86_REG_EIP):08X}')from error
    if cpu.reg_read(UC_X86_REG_EIP)!=END or cpu.reg_read(UC_X86_REG_EBP)!=FRAME or cpu.reg_read(UC_X86_REG_ESP)!=FRAME-0x100:raise RuntimeError('span return frame')
    packet=b''.join(bytes(cpu.mem_read(a,n))for a,n in((BUILD,16384),(FLAGS,16384),(ZONES,16384),(COUNTS,512),(SECTORS,32),(0x4b3948,16)))
    packet+=b''.join(bytes(cpu.mem_read(a,2))for a in(0x4b3a00,0x4b3c24,0x4b2de4,0x4b3420))+struct.pack('<3I',u32(cpu,TLS+20),draws,len(requests))
    packet+=b''.join(struct.pack('<4H',*r)for r in requests)+struct.pack('<I',len(events))+b''.join(struct.pack('<BhhI',*e)for e in events)
    return dict(case=case,hash=fnv(packet),draws=draws,requests=requests,events=events),packet,seen

def validate(rows):
    animated=[r for r in rows if len(r['requests'])==4]
    if {r['requests'][0][0]%500-392 for r in animated}!={0,1,2,3}:raise RuntimeError('span selector coverage')
    if any({r['requests'][i][3]for r in animated}!={0,1}for i in(1,2)):raise RuntimeError('span middle flip coverage')
    for r in rows:
        f=fixture(r['case']);sprites=[i for i,e in enumerate(r['events'])if e[0]==1];writes=[i for i,e in enumerate(r['events'])if e[0]==3]
        count=4 if f['size']==2 else 1
        if r['draws']!=(count+1 if f['animated']else 0)or len(sprites)!=(count if f['animated']else 0)or len(writes)!=count:raise RuntimeError('span draw/write count')
        if sum(e[0]==0 for e in r['events'])!=(4 if f['size']==2 and f['kind']<15 else 1):raise RuntimeError('span dirty count')
        if len(sprites)==4 and not(sprites[0]<writes[0]<sprites[1]<sprites[2]<sprites[3]<writes[1]<writes[2]<writes[3]):raise RuntimeError('span interleave')
    if any(sum(e[0]==2 for e in r['events'])<8 for r in rows[754:]):raise RuntimeError('span live entity invalidations')

def run(exe,out):
    exe,out=exe.resolve(),out.resolve();root=Path('work/m1').resolve();targets=[out/'bridge-removal-span.json',out/'bridge-removal-span.bin',out/'bridge_removal_span_expected.h']
    if not out.is_relative_to(root)or any(not p.resolve().is_relative_to(root)or p.is_symlink()or(p.exists()and p.stat().st_nlink!=1)or p==exe or(p.exists()and p.samefile(exe))for p in targets):raise ValueError('unaliased outputs must stay under work/m1')
    raw=exe.read_bytes()
    if hashlib.sha256(raw).hexdigest()!=HASH:raise ValueError('unsupported executable')
    pe=pefile.PE(data=raw);allowed=interval(pe,START,END)|interval(pe,0x42e439,0x42e860)|interval(pe,0x443c05,0x443f8c)|interval(pe,WRITE,WRITE_END)|function_instructions(pe,0x479d15)|function_instructions(pe,0x44c28c)
    rows=[];packets=[];seen=set()
    for case in range(CASES):
        baseline=None
        for fill in(0,0x5a,0xa5,0xff):
            row,packet,visited=execute(pe,case,fill,allowed);seen.update(visited)
            if baseline is not None and baseline!=(row,packet):raise RuntimeError(f'span fill dependence {case}')
            baseline=row,packet
        rows.append(row);packets.append(packet)
        if case%128==127:print('Captured',case+1,'bridge spans',flush=True)
    validate(rows)
    out.mkdir(parents=True,exist_ok=True);targets[0].write_text(json.dumps(dict(exe_sha256=HASH,scope=__doc__,cases=rows,unique_instructions=len(seen)),indent=2)+'\n',encoding='utf-8');targets[1].write_bytes(b''.join(packets))
    targets[2].write_text('// Actual0044A706..0044AAA4; probe_win32_bridge_removal_span.py.\n#pragma once\ninline constexpr unsigned bridgeRemovalSpanExpected[]={\n'+'\n'.join(hex(r['hash'])+'u,'for r in rows)+'\n};\n',encoding='utf-8');print(f'{CASES} spans, four fills, {len(seen)} instructions')

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--exe',type=Path,required=True);p.add_argument('--out',type=Path,required=True);a=p.parse_args();run(a.exe,a.out)
