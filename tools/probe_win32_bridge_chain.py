"""Actual0044A2B1 selected bridge chains, including real C9/FE nested children.

Numeric origin/query/terrain/writers/dirty/redraw selection execute. Graphics,
active view, failed resource initialization and CRT TLS are adapters. Waits
inject explicit post-dispatch snapshots; they do not establish timer parity.
"""
import argparse,ctypes,hashlib,json,struct
from ctypes import wintypes
from pathlib import Path
import pefile
from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE,UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX,UC_X86_REG_EBX,UC_X86_REG_ECX,UC_X86_REG_ESI,UC_X86_REG_EDI,UC_X86_REG_EBP,UC_X86_REG_ESP,UC_X86_REG_EIP
from probe_win32_dispatch import HASH,put,u32,resolve
from probe_win32_terrain import interval,counters,WRITE,WRITE_END
from probe_win32_power import function_instructions
from probe_win32_census_history import words
from probe_win32_growth_access import fnv
from probe_win32_entity_dirty import USER
from probe_win32_bridge_removal_span import ALTM,TERRAIN,BUILD,ZONES,UNDER,TEXT,FLAGS,THINGS,METRICS,COUNTS,SECTORS

STACK,STOP,RECEIVER,ACTIVE,TLS=0x2009000,0x200f000,0x2002000,0x2003000,0x2001000
UNION,INTERSECT,PRESENT=STOP+16,STOP+32,STOP+48
CASES=188
DX=(-1,0,1,1,1,0,-1,-1);DY=(-1,-1,-1,0,1,1,1,0)

def fixture(case):
    # Additional consumer compositions are captured separately, leaving the
    # established188-profile leaf corpus and its witnesses unchanged.
    if case in(188,189):
        f=fixture(168);f.update(seed=(case*0x9e3779b9+0x1234567)&0xffffffff,nested_consumer=case)
        return f
    if case>=180:
        if case<184:
            f=fixture(108);f.update(length=1,bx=17,by=28,x=17,y=29,child=0,animated=True,ordinary=True)
            if case==181:f.update(family=2,horizontal=False,building=0x49)
            if case==182:f.update(family=3,horizontal=True,building=0x4a,by=127,x=18,y=127,corner=True)
            if case==183:f.update(family=3,horizontal=True,building=0x4a,by=29,x=18,y=29,corner=True)
        elif case<186:
            f=fixture(0 if case==184 else 24);f.update(length=4,x=21 if case==184 else 18,y=28 if case==184 else 31,animated=True,receiver=1,active=2,mixed=True)
        else:f=fixture(168+case%2);f.update(trailing=True)
        f['seed']=(case*0x9e3779b9+0x1234567)&0xffffffff
        return f
    family,v=divmod(case,24)
    if case>=168:family=4;v=case-168
    size=1 if family<2 else 2;horizontal=family in(0,3,4,6);length=1+v//6%3
    if case>=168:length=3
    center=length//2;step=1 if size==1 else 2;bx,by=18,28
    x=bx+(center*step if horizontal else 0);y=by+(0 if horizontal else center*step)
    if size==2 and case<168:x+=v%2;y+=v//2%2
    result=dict(family=family,v=v,size=size,horizontal=horizontal,length=length,bx=bx,by=by,x=x,y=y,
        receiver=v%3,active=(v+1)%3,animated=bool(v//3%2)if case<168 else True,
        building=(0x51,0x58,0x49,0x4a,0x61,0x6a,0x6b)[family],
        shape=(0,1,50)[v//4%3],mode=v%2,water=(0,9,15,-1)[v%4],seed=(case*0x9e3779b9+0x1234567)&0xffffffff,
        ground=0 if v%5==0 else 8,wet=bool(v%2),child=(0xc9 if v%2==0 else 0xfe)if case>=168 else 0)
    if case in(170,171):result.update(corner=True,shift_child=True)
    return result

def context(pe):
    ranges=((0x44a2b1,0x44bc2d),(0x44c340,0x44c664),(0x4546c0,0x454916),(0x43a199,0x43a544),(WRITE,WRITE_END),(0x435840,0x4358da),(0x42e439,0x42e860),(0x443c05,0x443f8c),(0x42dcfb,0x42df01))
    allowed=set().union(*(interval(pe,a,b)for a,b in ranges))|function_instructions(pe,0x479d15)|function_instructions(pe,0x44c28c)
    imports={i.name.decode():i.address for e in pe.DIRECTORY_ENTRY_IMPORT for i in e.imports if i.name}
    return pe.get_memory_mapped_image(),allowed,imports

def execute(pe,case,fill,cache,consumer=None):
    f=fixture(case);image,allowed,imports=cache;cpu=Uc(UC_ARCH_X86,UC_MODE_32);cpu.mem_map(0x400000,0x200000);cpu.mem_write(0x400000,image);cpu.mem_map(0x2000000,0x10000)
    for base in(ALTM,TERRAIN,BUILD,ZONES,UNDER,TEXT,FLAGS,THINGS,METRICS,COUNTS,SECTORS):cpu.mem_map(base,0x10000)
    for table,base,stride in((0x4b3a10,ALTM,256),(0x4b2b58,TERRAIN,128),(0x4b50f0,BUILD,128),(0x4b2df0,ZONES,128),(0x4b3dd0,UNDER,128),(0x4b3200,TEXT,128),(0x4b3710,FLAGS,128)):
        cpu.mem_write(table,words([base+i*stride for i in range(128)]))
    cpu.mem_write(ALTM,struct.pack('<H',3|(9<<5))*16384)
    step=f['size']
    for j in range(f['length']):
        x=f['bx']+(j*step if f['horizontal']else 0);y=f['by']+(0 if f['horizontal']else j*step)
        for dx in range(step):
            for dy in range(step):
                if f['child']and not f.get('trailing')and(dx or dy):continue
                if not(0<=x+dx<128 and 0<=y+dy<128):continue
                i=(x+dx)*128+y+dy;put(cpu,BUILD+i,f['building'],1)
                upper=0xf0 if f['family']in(2,3,4)else 0x80
                put(cpu,ZONES+i,upper|(7 if f['v']%2 else 2),1)
                put(cpu,FLAGS+i,(4 if f['family']in(2,3,4)else 0)|(2 if f['horizontal']else 0)|0x50,1)
                if f.get('mixed')and j in(1,2):
                    put(cpu,BUILD+i,0x69+j,1);put(cpu,FLAGS+i,0 if f['horizontal']else 2,1)
    for end in(-1,f['length']):
        x=f['bx']+(end*step if f['horizontal']else 0);y=f['by']+(0 if f['horizontal']else end*step)
        for dx in range(step):
            for dy in range(step):
                if not(0<=x+dx<128 and 0<=y+dy<128):continue
                i=(x+dx)*128+y+dy;put(cpu,ALTM+i*2,f['ground']|(12<<5),2);put(cpu,UNDER+i,31,1);put(cpu,FLAGS+i,(4 if f['wet']else 0)|2,1);put(cpu,ZONES+i,2,1)
    if f['child']:
        childx=f['bx']+f['length']*step if f.get('trailing')else 16
        put(cpu,BUILD+childx*128+28,f['child'],1);put(cpu,ZONES+childx*128+28,0x22 if f.get('shift_child')else 0x82,1)
    if f.get('ordinary'):
        put(cpu,BUILD+f['x']*128+f['y'],0x70,1);put(cpu,ZONES+f['x']*128+f['y'],0x20 if f.get('corner')else 0x80,1)
    # A nonzero unrelated tile exposes collateral plane clearing.
    if f.get('nested_consumer')==188:
        for x,y,tile,zone,flags in((16,28,0x70,0,2),(16,27,0x61,0xf0,4),(14,27,0xc9,0xf0,2)):
            put(cpu,BUILD+x*128+y,tile,1);put(cpu,ZONES+x*128+y,zone,1);put(cpu,FLAGS+x*128+y,flags,1)
    if f.get('nested_consumer')==189:
        put(cpu,BUILD+24*128+28,0xc9,1);put(cpu,ZONES+24*128+28,0xf2,1);put(cpu,FLAGS+24*128+28,2,1)
    for base,value in((BUILD,0xcc),(FLAGS,0xd3),(ZONES,0xe2)):put(cpu,base+2*128+3,value,1)
    for i in range(1500):cpu.mem_write(METRICS+i*8+4,struct.pack('<2H',8,8))
    count_bytes,sector_bytes=counters();cpu.mem_write(COUNTS,count_bytes);cpu.mem_write(SECTORS,sector_bytes)
    for a,v,n in((0x4b30c8,COUNTS,4),(0x4b3534,SECTORS,4),(0x4b3034,THINGS,4),(0x4b3db8,METRICS,4),(0x4b301c,17,2),(0x4b302c,f['mode'],2),(0x4b3418,f['water'],2),(0x4b341c,0,2),(0x4b202c,0,2),(0x4d1cd8,0,4),(0x4d1ce4,0,4),(TLS+20,f['seed'],4),(0x4b3918,100,2),(0x4b391c,200,2),(RECEIVER+0x140,f['receiver'],2),(ACTIVE+0x140,f['active'],2),(ACTIVE+0x142,f['v']%2,4),(0x4d7d48,PRESENT,4)):
        put(cpu,a,v,n)
    for view in(RECEIVER,ACTIVE):
        cpu.mem_write(view+0x130,struct.pack('<4i',-10000,-10000,10000,10000));put(cpu,view+0x34,0x1001 if view==RECEIVER else 0x2001);put(cpu,view+0x40,0)
        put(cpu,view+0x44,0x11110000 if view==RECEIVER else 0x22220000);put(cpu,view+0x48,5 if view==RECEIVER else 10,2)
    cpu.mem_write(0x4b3948,struct.pack('<4i',0,-1000,0,0));cpu.mem_write(0x4b0908,bytes(16))
    for a,v in zip((0x4b3a00,0x4b3c24,0x4b2de4,0x4b3420),(1000,1000,0,0)):put(cpu,a,v,2)
    cpu.mem_write(0x4cf4b0,bytes(144));cpu.mem_write(0x4cf540,bytes(144));cpu.mem_write(0x4c3f00,struct.pack('<4H',0x10,0x20,0x40,0x80))
    cpu.mem_write(0x4d0548,struct.pack('<h',4)*144);cpu.mem_write(0x4c3f08,struct.pack('<H',0xf0)*16)
    if f.get('nested_consumer')==188:put(cpu,0x4d0548,2,2)
    if f.get('nested_consumer')==189:put(cpu,0x4d0548+(0xc9-0x70)*2,1,2)
    if f.get('ordinary'):put(cpu,0x4d0548,2,2)
    if f.get('corner'):cpu.mem_write(0x4c3f08,struct.pack('<4H',0x10,0x20,0x40,0x80)*4)
    cpu.mem_write(0x4cf8f8,struct.pack('<8h',*DX));cpu.mem_write(0x4cf910,struct.pack('<8h',*DY));cpu.mem_write(0x4cf950,bytes(1<<i for i in range(8)));cpu.mem_write(0x4cf7e8,bytes([f['shape']])*256)
    for name,target in(('UnionRect',UNION),('IntersectRect',INTERSECT),('UpdateWindow',PRESENT)):put(cpu,imports[name],target)
    cpu.mem_write(STACK-0x4000,bytes([fill])*0x4000)
    cpu.mem_write(STACK,words([STOP,(fill*0x101<<16)|f['x'],(fill*0x101<<16)|f['y'],int(f['animated'])]))
    saved=(UC_X86_REG_EBP,UC_X86_REG_EBX,UC_X86_REG_ESI,UC_X86_REG_EDI);canaries=[(0x13572468+i*0x12121212)^(fill*0x1010101)for i in range(4)]
    for r,v in zip(saved,canaries):cpu.reg_write(r,v)
    cpu.reg_write(UC_X86_REG_ECX,RECEIVER);cpu.reg_write(UC_X86_REG_ESP,STACK)
    if consumer is not None:consumer.prepare(cpu,f)
    events=[];requests=[];roots=[];entry_sp=[];seen=set();waits=draws=0;bindings={};receivers={}
    def rect(a):return struct.unpack('<4i',cpu.mem_read(a,16))
    def event(kind,x=0,y=0,value=0,rectangle=None):events.append((kind,x,y,value,rectangle))
    adapters={0x466050:0,0x477937:0,0x40af21:8,0x471b67:0,0x47f4ab:0,0x429c65:0,0x429d06:0,0x41ea6f:4,0x44c72d:0,0x4328ed:0,UNION:12,INTERSECT:12,PRESENT:4}
    def instruction(m,a,n,data):
        nonlocal waits,draws
        sp=m.reg_read(UC_X86_REG_ESP)
        if consumer is not None and consumer.instruction(m,a,sp,events):return
        if 0x401000<=a<0x403000:
            if resolve(pe,a)not in adapters and resolve(pe,a)not in allowed:raise RuntimeError(f'chain thunk escape {a:08X}')
            seen.add(a);return
        if a==0x44a2b1:
            x,y=(struct.unpack('<h',m.mem_read(sp+i,2))[0]for i in(4,8));view=m.reg_read(UC_X86_REG_ECX)
            entry_sp.append(sp)
            roots.append((x,y,int(bool(u32(m,sp+12))),m.mem_read(BUILD+x*128+y,1)[0],struct.unpack('<h',m.mem_read(view+0x140,2))[0]))
            receivers[sp-4]=view;bindings[sp-4]=0x12340000+len(roots)*0x100
        if a==0x479d15:draws+=1
        if a in(0x42e439,0x43a199,WRITE)and 0x44a300<=u32(m,sp)<(consumer.numeric_trace_end(a) if consumer is not None else 0x44b000):
            x,y=(struct.unpack('<h',m.mem_read(sp+i,2))[0]for i in(4,8));event({0x42e439:1,0x43a199:2,WRITE:3}[a],x,y)
        if a==0x42dcfb:event(12)
        if a in adapters and not(a==0x477937 and consumer is not None):
            ret=u32(m,sp);result=0
            if a==0x466050:
                frame=m.reg_read(UC_X86_REG_EBP)
                if m.reg_read(UC_X86_REG_ECX)!=u32(m,receivers[frame]+0x34):raise RuntimeError('chain bitmap receiver binding')
                event(0);result=bindings[frame]
            elif a==0x477937:result=consumer.view(ret)if consumer is not None else ACTIVE
            elif a==0x47f4ab:
                if ret!=0x479d1a:raise RuntimeError('chain TLS caller')
                result=TLS
            elif a==0x40af21:
                pointer,erase=u32(m,sp+4),u32(m,sp+8)
                if erase:event(9,rectangle=rect(pointer)if pointer else None)
                else:
                    if m.reg_read(UC_X86_REG_ECX)!=ACTIVE or pointer:raise RuntimeError('chain active invalidation')
                    event(5)
            elif a==0x471b67:
                args=tuple(u32(m,sp+i)&65535 for i in(4,8,12,16,20))
                if args[4]:raise RuntimeError('chain sprite mode')
                event(4,value=len(requests));requests.append(args[:4])
            elif a==0x429c65:
                frame=m.reg_read(UC_X86_REG_EBP);receiver=receivers[frame]
                if u32(m,sp+4)!=receiver or u32(m,sp+8)!=bindings[frame]or u32(m,sp+12)!=u32(m,receiver+0x44)or(u32(m,sp+16)&65535)!=(u32(m,receiver+0x48)&65535)or u32(m,sp+20)!=receiver+0x130:raise RuntimeError('chain cached bitmap/live receiver binding')
                event(7,rectangle=rect(u32(m,sp+20))if consumer is not None and consumer.tunnel else None);result=0
            elif a==0x429d06:event(8)
            elif a==0x41ea6f:event(6,value=u32(m,sp+4))
            elif a==PRESENT:
                event(10)
                if consumer is not None:consumer.after_present(m)
            elif a==0x44c72d:
                if u32(m,sp+4)!=100:raise RuntimeError('chain wait duration')
                event(11,value=100);waits+=1;
                if not (consumer is not None and getattr(consumer,"owns_wait_snapshot",False)):
                    put(m,TLS+20,u32(m,TLS+20)^(0x12345678+waits))
                    for target,value,width in((ACTIVE+0x140,waits%3,2),(ACTIVE+0x142,waits%2,4),(RECEIVER+0x140,(f['receiver']+waits)%3,2),(0x4b3918,1000+waits,2),(0x4b391c,2000+waits,2),(0x4b394c,-700-waits,4),(0x4b302c,waits%2,2),(0x4b3418,7+waits,2)):put(m,target,value,width)
                    for view,base in((RECEIVER,0x11110000),(ACTIVE,0x22220000)):
                        put(m,view+0x44,base+waits);put(m,view+0x48,(5 if view==RECEIVER else 10)+waits,2)
                if consumer is not None:consumer.after_wait(m,waits)
            elif a in(UNION,INTERSECT):
                dst,left,right=(u32(m,sp+i)for i in(4,8,12));ra=wintypes.RECT(*rect(left));rb=wintypes.RECT(*rect(right));out=wintypes.RECT()
                if dst not in(0x4b3948,0x4b0908):raise RuntimeError('chain rectangle destination')
                result=int((USER.UnionRect if a==UNION else USER.IntersectRect)(ctypes.byref(out),ctypes.byref(ra),ctypes.byref(rb)));m.mem_write(dst,struct.pack('<4i',out.left,out.top,out.right,out.bottom))
            m.reg_write(UC_X86_REG_EAX,result);m.reg_write(UC_X86_REG_ESP,sp+4+adapters[a]);m.reg_write(UC_X86_REG_EIP,ret);return
        if a not in allowed:raise RuntimeError(f'chain instruction escape {a:08X}')
        seen.add(a)
    ranges=((STACK-0x4000,STACK),(ALTM,ALTM+32768),(TERRAIN,TERRAIN+16384),(BUILD,BUILD+16384),(ZONES,ZONES+16384),(UNDER,UNDER+16384),(FLAGS,FLAGS+16384),(COUNTS,COUNTS+512),(SECTORS,SECTORS+32),(TLS+20,TLS+24),(0x4b3948,0x4b3958),(0x4b0908,0x4b0918),(0x4b301c,0x4b301e))+tuple((a,a+2)for a in(0x4b3a00,0x4b3c24,0x4b2de4,0x4b3420))
    def written(m,access,a,n,value,data):
        if consumer is not None and consumer.writable(a,n):return
        if not any(lo<=a and a+n<=hi for lo,hi in ranges):raise RuntimeError(f'chain write escape {a:08X}/{n}')
    cpu.hook_add(UC_HOOK_CODE,instruction);cpu.hook_add(UC_HOOK_MEM_WRITE,written)
    if consumer is not None and hasattr(consumer,'initialize'):consumer.initialize(cpu)
    try:cpu.emu_start(consumer.start if consumer is not None else 0x44a2b1,STOP,count=500000)
    except Exception as error:raise RuntimeError(f'chain case{case} fill{fill} EIP{cpu.reg_read(UC_X86_REG_EIP):08X}')from error
    if consumer is not None:consumer.finish(cpu,roots,waits)
    elif cpu.reg_read(UC_X86_REG_EIP)!=STOP or cpu.reg_read(UC_X86_REG_ESP)!=STACK+16 or any(cpu.reg_read(r)!=v for r,v in zip(saved,canaries)):raise RuntimeError('chain return frame')
    packet=b''.join(bytes(cpu.mem_read(a,n))for a,n in((ALTM,32768),(BUILD,16384),(FLAGS,16384),(ZONES,16384),(TERRAIN,16384),(UNDER,16384),(TEXT,16384),(THINGS,480),(COUNTS,512),(SECTORS,32),(0x4b301c,2),(0x4b3948,16),(0x4b0908,16)))
    packet+=b''.join(bytes(cpu.mem_read(a,2))for a in(0x4b3a00,0x4b3c24,0x4b2de4,0x4b3420))+struct.pack('<4I',u32(cpu,TLS+20),waits,draws,len(roots))+b''.join(struct.pack('<2h3H',*r)for r in roots)
    packet+=struct.pack('<I',len(requests))+b''.join(struct.pack('<4H',*r)for r in requests)+struct.pack('<I',len(events))
    for k,x,y,v,r in events:packet+=struct.pack('<BhhIB4i',k,x,y,v,r is not None,*(r or(0,0,0,0)))
    if consumer is not None:packet+=consumer.packet(cpu)
    return dict(case=case,hash=fnv(packet),waits=waits,draws=draws,roots=roots,entry_sp=entry_sp,requests=requests,events=events),packet,seen

def validate(rows):
    if len(rows)!=CASES:raise RuntimeError('incomplete chain corpus')
    for r in rows:
        f=fixture(r['case']);spans=f['length']if not f['child']or f.get('shift_child')or f.get('trailing')else 0
        requests=(64 if f['child']else 0)+(spans*f['size']**2 if f['animated']else 0)
        draws=(144 if f['child']else 0)+(spans*(2 if f['size']==1 else 5)if f['animated']else 0)
        if len(r['roots'])!=(2 if f['child']else 1)or r['waits']!=(4 if f['child']else 0)+int(f['animated'])or len(r['requests'])!=requests or r['draws']!=draws:raise RuntimeError(f'chain child/span witness {r["case"]}')
    for case,expected in((170,0x6d94b4c4),(171,0x2b8529e5),(184,0xe65ae18a),(185,0x0bc0022d)):
        if rows[case]['hash']!=expected:raise RuntimeError('independent changed-fixture witness')

def run(exe,out):
    exe,out=exe.resolve(),out.resolve();root=Path('work/m1').resolve();targets=[out/'bridge-chain.json',out/'bridge-chain.bin',out/'bridge_chain_expected.h']
    if not out.is_relative_to(root)or any(not p.resolve().is_relative_to(root)or p.is_symlink()or(p.exists()and p.stat().st_nlink!=1)or p==exe or(p.exists()and p.samefile(exe))for p in targets):raise ValueError('unaliased outputs must stay under work/m1')
    raw=exe.read_bytes()
    if hashlib.sha256(raw).hexdigest()!=HASH:raise ValueError('unsupported executable')
    pe=pefile.PE(data=raw);cache=context(pe);rows=[];packets=[];seen=set()
    for case in range(CASES):
        baseline=None
        for fill in(0,0x5a,0xa5,0xff):
            row,packet,visited=execute(pe,case,fill,cache);seen.update(visited)
            if baseline is not None and baseline!=(row,packet):raise RuntimeError(f'chain fill dependence {case}')
            baseline=row,packet
        rows.append(row);packets.append(packet)
        if case%24==23:print('Captured',case+1,'bridge chains',flush=True)
    validate(rows)
    out.mkdir(parents=True,exist_ok=True);targets[0].write_text(json.dumps(dict(exe_sha256=HASH,scope=__doc__,cases=rows,unique_instructions=len(seen)),indent=2)+'\n',encoding='utf-8');targets[1].write_bytes(b''.join(packets))
    targets[2].write_text('// Actual0044A2B1 selected chains; probe_win32_bridge_chain.py.\n#pragma once\ninline constexpr unsigned bridgeChainExpected[]={\n'+'\n'.join(hex(r['hash'])+'u,'for r in rows)+'\n};\n',encoding='utf-8');print(f'{CASES} chains, four fills, {len(seen)} instructions')

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--exe',type=Path,required=True);p.add_argument('--out',type=Path,required=True);a=p.parse_args();run(a.exe,a.out)
