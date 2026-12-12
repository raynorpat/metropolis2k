"""Actual0044A2B1 tunnel route, including unconditional presentation/draws.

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
from probe_win32_terrain import counters,WRITE
from probe_win32_power import function_instructions
from probe_win32_census_history import words
from probe_win32_growth_access import fnv
from probe_win32_entity_dirty import USER
from probe_win32_bridge_chain import context,ALTM,TERRAIN,BUILD,ZONES,UNDER,TEXT,FLAGS,THINGS,METRICS,COUNTS,SECTORS,STACK,STOP,RECEIVER,ACTIVE,TLS,UNION,INTERSECT,PRESENT

CASES=194
EMPTY=STOP+64
LENGTHS=(1,2,5,11,33,64,126,127)
AXIS=(17,127,0,29,64,1,126,63)

def fixture(case):
    if case==192:
        f=fixture(96);f['main']=True;return f
    if case==193:
        f=fixture(96);f.update(x=16,y=16,tx=17,ty=16,main=True,under=True,active=0);return f
    direction,v=divmod(case,48);variant=v//6;length=LENGTHS[variant];axis=AXIS[variant];dx,dy=((-1,0),(0,-1),(1,0),(0,1))[direction]
    x,y=(length,axis)if direction==0 else(axis,length)if direction==1 else(0,axis)if direction==2 else(axis,0)
    return dict(direction=direction,variant=variant,length=length,x=x,y=y,tx=x+dx*length,ty=y+dy*length,dx=dx,dy=dy,
        receiver=v%3,active=(v%3+1+variant)%3,animated=bool(v//3%2),terminal=0x3f+(case//3+variant)%4,
        seed=(case*0x9e3779b9+0x1234567)&0xffffffff,rotation=case//12%4,post=variant>=4,slot=7 if variant>=4 else 0)

def execute(pe,case,fill,cache):
    f=fixture(case);image,allowed,imports=cache;allowed=allowed|function_instructions(pe,0x429d06);receiver=0x4b3818 if f.get('main')else RECEIVER
    cpu=Uc(UC_ARCH_X86,UC_MODE_32);cpu.mem_map(0x400000,0x200000);cpu.mem_write(0x400000,image);cpu.mem_map(0x2000000,0x10000)
    for base in(ALTM,TERRAIN,BUILD,ZONES,UNDER,TEXT,FLAGS,THINGS,METRICS,COUNTS,SECTORS):cpu.mem_map(base,0x10000)
    for table,base,stride in((0x4b3a10,ALTM,256),(0x4b2b58,TERRAIN,128),(0x4b50f0,BUILD,128),(0x4b2df0,ZONES,128),(0x4b3dd0,UNDER,128),(0x4b3200,TEXT,128),(0x4b3710,FLAGS,128)):
        cpu.mem_write(table,words([base+i*stride for i in range(128)]))
    cpu.mem_write(ALTM,struct.pack('<16384H',*[(i*7+case&31)|((i*13+case*3&31)<<5)|((i*11+case*5&63)<<10)for i in range(16384)]))
    for j in range(f['length']+1):
        x,y=f['x']+f['dx']*j,f['y']+f['dy']*j;index=x*128+y
        building=0x3f+f['direction']if j==0 else f['terminal']if j==f['length']else(0,1,0x2c,0x70,0xcc,0xfc,0xff)[j%7]
        put(cpu,BUILD+index,building,1);put(cpu,ZONES+index,(0xe0|(j+case)%16),1);put(cpu,FLAGS+index,(j*37+case*17)&255,1);put(cpu,UNDER+index,(j*11+case)%36,1)
    markers=(0,1,51,200,201,206,240,1)
    for end,(x,y)in enumerate(((f['x'],f['y']),(f['tx'],f['ty']))):
        marker=markers[(f['variant']+end*3)%8];put(cpu,TEXT+x*128+y,marker,1)
        if 201<=marker<=240:cpu.mem_write(THINGS+(marker-201)*12,bytes((1+(case+end)%16,7,11,x,y,3,31,41,51,61,71,81)))
    if f['slot']==7:cpu.mem_write(THINGS+7*12,bytes((1+case%16,7,11,f['x'],f['y'],3,31,41,51,61,71,81)))
    for base,value in((BUILD,0xcb),(ZONES,0xa7),(FLAGS,0xd3),(UNDER,31),(TEXT,51)):put(cpu,base+2*128+3,value,1)
    if f.get('under'):
        for x,y in((f['x'],f['y']),(f['tx'],f['ty'])):put(cpu,ALTM+(x*128+y)*2,0x7c00,2);put(cpu,UNDER+x*128+y,0,1)
    for i in range(1500):cpu.mem_write(METRICS+i*8+4,struct.pack('<2H',(i*997+case*31)&65535,(i*991+case*17)&65535))
    if f.get('under'):
        for i in range(1500):cpu.mem_write(METRICS+i*8+4,struct.pack('<2H',1,1))
    count_bytes,sector_bytes=counters();cpu.mem_write(COUNTS,count_bytes);cpu.mem_write(SECTORS,sector_bytes)
    origin=((100,200),(32760,-32760),(-32768,32767),(32000,32000))[f['variant']%4]
    if f.get('under'):origin=(100,100)
    for a,v,n in((0x4b30c8,COUNTS,4),(0x4b3534,SECTORS,4),(0x4b3034,THINGS,4),(0x4b3db8,METRICS,4),(0x4b301c,17,2),(0x4b341c,f['slot'],2),(0x4b202c,f['rotation'],2),(0x4d1cd8,0,4),(0x4d1ce4,f['variant']%2,4),(TLS+20,f['seed'],4),(0x4b3918,origin[0],2),(0x4b391c,origin[1],2),(receiver+0x140,f['receiver'],2),(ACTIVE+0x140,f['active'],2),(ACTIVE+0x142,f['variant']%2,4)):
        put(cpu,a,v,n)
    if f.get('under'):put(cpu,0x4d1cd8,1)
    for view in(receiver,ACTIVE):
        cpu.mem_write(view+0x130,struct.pack('<4i',-100000,-100000,100000,100000));put(cpu,view+0x34,0x1001 if view==receiver else 0x2001);put(cpu,view+0x40,0)
        put(cpu,view+0x1c,0x1111 if view==receiver else 0x2222);put(cpu,view+0x44,0x11110000);put(cpu,view+0x48,7,2)
    dirty=((11,22,33,44),(0,-1000,0,0),(100,100,10,10),(-2147483648,-2147483648,2147483647,2147483647))[f['variant']%4]
    if f.get('under'):dirty=(0,-1000,0,0)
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
    events=[];requests=[];seen=set();waits=draws=presents=0
    def rect(a):return struct.unpack('<4i',cpu.mem_read(a,16))
    def event(kind,x=0,y=0,value=0,rectangle=None):events.append((kind,x,y,value,rectangle))
    adapters={0x466050:0,0x477937:0,0x40af21:8,0x471b67:0,0x47f4ab:0,0x429c65:0,0x41ea6f:4,0x44c72d:0,0x4328ed:0,UNION:12,INTERSECT:12,PRESENT:4,EMPTY:4}
    def instruction(m,a,n,data):
        nonlocal waits,draws,presents
        sp=m.reg_read(UC_X86_REG_ESP)
        if 0x401000<=a<0x403000:
            if resolve(pe,a)not in adapters and resolve(pe,a)not in allowed:raise RuntimeError('tunnel thunk escape')
            seen.add(a);return
        if a in(0x43a199,0x4546c0):raise RuntimeError('tunnel unexpectedly reached terrain/bridge query')
        if a==0x479d15:draws+=1
        if a==0x429d06:event(8)
        if a in(0x42e439,WRITE)and u32(m,sp)in(0x44ad45,0x44aedc,0x44ad58,0x44aeec):
            x,y=(struct.unpack('<h',m.mem_read(sp+i,2))[0]for i in(4,8));event(1 if a==0x42e439 else 3,x,y)
        if a==0x42dcfb:event(12)
        if a in adapters:
            ret=u32(m,sp);result=0
            if a==0x466050:
                if m.reg_read(UC_X86_REG_ECX)!=0x1001:raise RuntimeError('tunnel bitmap owner')
                event(0);result=0x12340100
            elif a==0x477937:result=ACTIVE
            elif a==0x47f4ab:
                if ret!=0x479d1a:raise RuntimeError('tunnel TLS caller')
                result=TLS
            elif a==0x40af21:
                pointer,erase=u32(m,sp+4),u32(m,sp+8)
                if erase:
                    if m.reg_read(UC_X86_REG_ECX)!=receiver:raise RuntimeError('tunnel receiver invalidation')
                    event(9,rectangle=rect(pointer)if pointer else None)
                else:
                    if m.reg_read(UC_X86_REG_ECX)!=ACTIVE or pointer:raise RuntimeError('tunnel active invalidation')
                    event(5)
            elif a==0x471b67:
                args=tuple(u32(m,sp+i)&65535 for i in(4,8,12,16,20))
                if args[4]:raise RuntimeError('tunnel sprite mode')
                event(4,value=len(requests));requests.append(args[:4])
            elif a==0x429c65:
                if(u32(m,sp+4),u32(m,sp+8),u32(m,sp+12),u32(m,sp+16)&65535,u32(m,sp+20))!=(receiver,0x12340100,0x11110000,7,receiver+0x130):raise RuntimeError('tunnel raster arguments')
                event(7,rectangle=rect(u32(m,sp+20)))
                if f.get('under')and rect(u32(m,sp+20))[1]!=70:raise RuntimeError('tunnel initial dirty must precede ALTM clear')
            elif a==0x41ea6f:event(6,value=u32(m,sp+4))
            elif a==PRESENT:
                if u32(m,sp+4)!=0x1111:raise RuntimeError('tunnel Present receiver')
                if rect(0x4b08d0)!=(0,0,0,0)or u32(m,0x4b08ec)!=0:raise RuntimeError('tunnel cleanup scratch before Present')
                if f.get('under')and rect(0x4b3948)[1]!=2:raise RuntimeError('tunnel terminal dirty must follow ALTM clear')
                event(10);presents+=1
                if f['post']:
                    put(m,TLS+20,u32(m,TLS+20)^(0x5a5a1234+case))
                    for target,value,width in((ACTIVE+0x140,(f['active']+2)%3,2),(ACTIVE+0x142,(f['variant']+1)%2,4),(receiver+0x140,(f['receiver']+1)%3,2),(0x4b3918,-2000+case%71,2),(0x4b391c,3000+case%91,2),(0x4b394c,-900-case%31,4)):put(m,target,value,width)
                    m.mem_write(0x4b08d0,struct.pack('<4i',41+case,42,43,44))
            elif a==0x44c72d:
                if u32(m,sp+4)!=100:raise RuntimeError('tunnel wait duration')
                event(11,value=100);waits+=1;put(m,TLS+20,u32(m,TLS+20)^(0x12345678+waits))
                for target,value,width in((ACTIVE+0x140,(case+waits)%3,2),(ACTIVE+0x142,waits%2,4),(receiver+0x140,(f['receiver']+waits+1)%3,2),(0x4b3918,1000+case,2),(0x4b391c,2000+case,2),(0x4b394c,-700-waits,4)):put(m,target,value,width)
                m.mem_write(0x4b08d0,struct.pack('<4i',51+case,52,53,54))
            elif a==EMPTY:
                if u32(m,sp+4)!=0x4b08d0:raise RuntimeError('tunnel empty rectangle destination')
                out=wintypes.RECT();result=int(USER.SetRectEmpty(ctypes.byref(out)));m.mem_write(0x4b08d0,struct.pack('<4i',out.left,out.top,out.right,out.bottom))
            elif a in(UNION,INTERSECT):
                dst,left,right=(u32(m,sp+i)for i in(4,8,12));ra=wintypes.RECT(*rect(left));rb=wintypes.RECT(*rect(right));out=wintypes.RECT()
                if dst not in(0x4b3948,0x4b0908):raise RuntimeError('tunnel rectangle destination')
                result=int((USER.UnionRect if a==UNION else USER.IntersectRect)(ctypes.byref(out),ctypes.byref(ra),ctypes.byref(rb)));m.mem_write(dst,struct.pack('<4i',out.left,out.top,out.right,out.bottom))
            m.reg_write(UC_X86_REG_EAX,result);m.reg_write(UC_X86_REG_ESP,sp+4+adapters[a]);m.reg_write(UC_X86_REG_EIP,ret);return
        if a not in allowed:raise RuntimeError(f'tunnel instruction escape {a:08X}')
        seen.add(a)
    ranges=((STACK-0x4000,STACK),(STACK+4,STACK+12),(ALTM,ALTM+32768),(BUILD,BUILD+16384),(ZONES,ZONES+16384),(COUNTS,COUNTS+512),(SECTORS,SECTORS+32),(TLS+20,TLS+24),(0x4b3948,0x4b3958),(0x4b0908,0x4b0918),(0x4b08ec,0x4b08f0))+tuple((a,a+2)for a in(0x4b3a00,0x4b3c24,0x4b2de4,0x4b3420))
    def written(m,access,a,n,value,data):
        if not any(lo<=a and a+n<=hi for lo,hi in ranges):raise RuntimeError(f'tunnel write escape {a:08X}/{n}')
    cpu.hook_add(UC_HOOK_CODE,instruction);cpu.hook_add(UC_HOOK_MEM_WRITE,written)
    try:cpu.emu_start(0x44a2b1,STOP,count=200000)
    except Exception as error:raise RuntimeError(f'tunnel case{case} fill{fill} EIP{cpu.reg_read(UC_X86_REG_EIP):08X}')from error
    if cpu.reg_read(UC_X86_REG_EIP)!=STOP or cpu.reg_read(UC_X86_REG_ESP)!=STACK+16 or any(cpu.reg_read(r)!=v for r,v in zip(saved,canaries)):raise RuntimeError('tunnel return frame')
    if presents!=1 or waits!=int(f['animated'])or draws!=4 or len(requests)!=2:raise RuntimeError('tunnel unconditional lifecycle witness')
    for kind in(1,3):
        if [(e[1],e[2])for e in events if e[0]==kind]!=[(f['x'],f['y']),(f['tx'],f['ty'])]:raise RuntimeError('tunnel portal callsite/coordinate binding')
    packet=b''.join(bytes(cpu.mem_read(a,n))for a,n in((ALTM,32768),(BUILD,16384),(FLAGS,16384),(ZONES,16384),(TERRAIN,16384),(UNDER,16384),(TEXT,16384),(THINGS,480),(COUNTS,512),(SECTORS,32),(0x4b301c,2),(0x4b3948,16),(0x4b0908,16)))
    packet+=bytes(cpu.mem_read(0x4b08d0,16))+bytes(cpu.mem_read(0x4b13c0,4))+bytes((bool(u32(cpu,0x4cf650)),))
    packet+=b''.join(bytes(cpu.mem_read(a,2))for a in(0x4b3a00,0x4b3c24,0x4b2de4,0x4b3420))+struct.pack('<3I',u32(cpu,TLS+20),waits,draws)+b''.join(struct.pack('<4H',*r)for r in requests)+struct.pack('<I',len(events))
    for k,x,y,v,r in events:packet+=struct.pack('<BhhIB4i',k,x,y,v,r is not None,*(r or(0,0,0,0)))
    return dict(case=case,hash=fnv(packet),waits=waits,draws=draws,requests=requests,events=events),packet,seen

def run(exe,out):
    exe,out=exe.resolve(),out.resolve();root=Path('work/m1').resolve();targets=[out/'tunnel-removal.json',out/'tunnel-removal.bin',out/'tunnel_removal_expected.h']
    if not out.is_relative_to(root)or any(not p.resolve().is_relative_to(root)or p.is_symlink()or(p.exists()and p.stat().st_nlink!=1)or p==exe or(p.exists()and p.samefile(exe))for p in targets):raise ValueError('unaliased outputs must stay under work/m1')
    raw=exe.read_bytes()
    if hashlib.sha256(raw).hexdigest()!=HASH:raise ValueError('unsupported executable')
    pe=pefile.PE(data=raw);cache=context(pe);rows=[];packets=[];seen=set()
    for case in range(CASES):
        baseline=None
        for fill in(0,0x5a,0xa5,0xff):
            row,packet,visited=execute(pe,case,fill,cache);seen.update(visited)
            if baseline is not None and baseline!=(row,packet):raise RuntimeError(f'tunnel fill dependence {case}')
            baseline=row,packet
        rows.append(row);packets.append(packet)
        if case%48==47:print('Captured',case+1,'tunnels',flush=True)
    out.mkdir(parents=True,exist_ok=True);targets[0].write_text(json.dumps(dict(exe_sha256=HASH,scope=__doc__,cases=rows,unique_instructions=len(seen)),indent=2)+'\n',encoding='utf-8');targets[1].write_bytes(b''.join(packets))
    targets[2].write_text('// Actual0044A2B1 tunnel route; probe_win32_tunnel_removal.py.\n#pragma once\ninline constexpr unsigned tunnelRemovalExpected[]={\n'+'\n'.join(hex(r['hash'])+'u,'for r in rows)+'\n};\n',encoding='utf-8');print(f'{CASES} tunnels, four fills, {len(seen)} instructions')

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--exe',type=Path,required=True);p.add_argument('--out',type=Path,required=True);a=p.parse_args();run(a.exe,a.out)
