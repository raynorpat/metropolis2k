"""Structural0042DCFB dirty-redraw selection; numeric draw roots are boundaries.

Original clipping helper00429C65 executes. Pure RECT operations call host USER32;
GetClientRect uses the explicit fixture rectangle. No city/RNG parity is claimed.
"""
import argparse
import ctypes
from ctypes import wintypes
import hashlib
import json
from pathlib import Path
import struct
import pefile
from unicorn import UC_HOOK_CODE,UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX,UC_X86_REG_ECX,UC_X86_REG_EIP,UC_X86_REG_ESP
from probe_win32_census_history import machine,fnv
from probe_win32_dispatch import HASH,put,u32,resolve
from probe_win32_terrain import interval
from probe_win32_view_selection import fixture as base_fixture,PATHS

START,STOP,STACK,VIEW,BITMAP,DC=0x42dcfb,0x200f000,0x2008000,0x2001000,0x2002000,0x2003000
INTERSECT,GETCLIENT,EMPTY,ICONIC,FILL=tuple(STOP+0x100+i*0x100 for i in range(5))
CASE_COUNT=528
USER=ctypes.WinDLL('user32',use_last_error=True)
USER.IntersectRect.argtypes=[ctypes.POINTER(wintypes.RECT)]*3;USER.IntersectRect.restype=wintypes.BOOL
USER.IsRectEmpty.argtypes=[ctypes.POINTER(wintypes.RECT)];USER.IsRectEmpty.restype=wintypes.BOOL


def fixture(case):
    f=base_fixture(case%512);f.update(dirty=[10,20,110,120],view=[0,0,640,480],client=[0,0,640,480])
    if case>=512:
        f.update(backing=True,bitmap=True,initialized=True,zoom=0,statistics=0,mode=0,underground=0,iconic=0)
        if case==512:f['dirty'][1]=-1000
        elif case==513:f.update(view=[0,0,10,10],dirty=[100,100,110,110])
        elif case==514:f['client']=[500,500,600,600]
        elif case==515:f['client']=[0,0,0,0]
        elif case==516:f.update(view=[0,0,10,10],dirty=[100,100,110,110],client=[0,0,0,0])
        elif case==517:f['dirty']=[110,100,10,110]
        elif case==518:f['dirty']=[-2147483648,0,2147483647,2147483647]
        elif case==519:f['zoom']=29
        elif case==520:f['zoom']=-32768
        elif case==521:f['dirty'][1]=-999
        elif case==522:f['view']=[0,0,0,0]
        elif case==523:f.update(backing=False,bitmap=False,initialized=False)
        elif case==524:f.update(statistics=0xffffffff,mode=-1,underground=2)
        elif case==525:f.update(statistics=0xffffffff,mode=-1,underground=2,iconic=0x80000000)
        elif case==526:f.update(dirty=[10,20,30,40],client=[10,20,10,40])
        else:f.update(dirty=[10,20,30,40],view=[50,60,70,80],client=[10,20,10,40])
    return f


def input_packet(f):
    return struct.pack('<3BIIhIh',f['backing'],f['bitmap'],f['initialized'],f['iconic'],f['statistics'],f['mode'],f['underground'],f['zoom'])+struct.pack('<12i',*(f['dirty']+f['view']+f['client']))


def execute(pe,case,fill):
    f=fixture(case);cpu=machine(pe);cpu.mem_write(STACK-0x1000,bytes([fill])*0x1000)
    def rect(address):return struct.unpack('<4i',cpu.mem_read(address,16))
    for address,value,size in ((VIEW+0x34,BITMAP if f['backing']else 0,4),(VIEW+0x40,1 if f['bitmap']else 0,4),
        (VIEW+0x140,f['zoom'],2),(0x4cf4ac,f['statistics'],4),(0x4b3004,f['mode'],2),(0x4b3006,0xa5a5,2),
        (0x4d1cd8,f['underground'],4),(0x4b202c,0,2),(0x4d7d8c,INTERSECT,4),(0x4d7d0c,ICONIC,4),(0x4d7ca8,FILL,4)):
        put(cpu,address,value,size)
    # Locate the clipping helper's actual two API slots from known import names.
    imports={i.name.decode():i.address for e in pe.DIRECTORY_ENTRY_IMPORT for i in e.imports if i.name}
    put(cpu,imports['GetClientRect'],GETCLIENT);put(cpu,imports['IsRectEmpty'],EMPTY)
    cpu.mem_write(VIEW+0x130,struct.pack('<4i',*f['view']));cpu.mem_write(0x4b3948,struct.pack('<4i',*f['dirty']))
    put(cpu,STACK,STOP);cpu.reg_write(UC_X86_REG_ECX,VIEW);cpu.reg_write(UC_X86_REG_ESP,STACK)
    allowed=interval(pe,START,0x42df01)|interval(pe,0x429c65,0x429ce6)
    boundaries={0x4328ed:0,0x466050:0,0x466069:0,0x4660c0:4,0x466065:0,0x429d06:0,0x40af21:8,0x471b06:0,**{a:0 for a in PATHS}}
    selected=0;initializations=0;prepared=False;clip_result=None;traversal=None;raster=None;expanded=tuple(f['dirty']);visited=set()
    def instruction(m,address,size,data):
        nonlocal selected,initializations,prepared,clip_result,traversal,raster,expanded
        if 0x401000<=address<0x403000:
            if resolve(pe,address) not in boundaries and resolve(pe,address)!=0x429c65:raise RuntimeError('unexpected redraw thunk')
            visited.add(address);return
        if address==0x429c65:prepared=True
        if address==0x42dd8c:clip_result=m.reg_read(UC_X86_REG_EAX)
        if address in (INTERSECT,GETCLIENT,EMPTY,ICONIC,FILL)or address in boundaries:
            sp=m.reg_read(UC_X86_REG_ESP);ret=u32(m,sp);result=0;adjust=boundaries.get(address,0)
            if address==INTERSECT:
                dst,a,b=(u32(m,sp+i)for i in(4,8,12));ra=wintypes.RECT(*rect(a));rb=wintypes.RECT(*rect(b));out=wintypes.RECT()
                result=int(USER.IntersectRect(ctypes.byref(out),ctypes.byref(ra),ctypes.byref(rb)));value=(out.left,out.top,out.right,out.bottom)
                m.mem_write(dst,struct.pack('<4i',*value));adjust=12
                if dst==0x4b0908:traversal=value;expanded=rect(0x4b3948)
                elif dst==0x4b08d0:raster=value
                else:raise RuntimeError('unexpected rectangle destination')
            elif address==GETCLIENT:m.mem_write(u32(m,sp+8),struct.pack('<4i',*f['client']));result=1;adjust=8
            elif address==EMPTY:
                value=wintypes.RECT(*rect(u32(m,sp+4)));result=int(USER.IsRectEmpty(ctypes.byref(value)));adjust=4
                if result:raster=tuple(f['client'])
            elif address==ICONIC:result=f['iconic'];adjust=4
            elif address==FILL:adjust=12;result=1
            elif address==0x4328ed:
                initializations+=1;result=int(f['initialized'])
                if result:put(m,VIEW+0x34,BITMAP);put(m,VIEW+0x40,1)
            elif address==0x466050:result=0x12345678
            elif address==0x466069:result=DC;put(m,DC+4,0x87654321)
            elif address==0x471b06:raster=rect(0x4b08d0) # After the original helper's top>1 decrement.
            elif address in PATHS:
                if selected:raise RuntimeError('multiple redraw selections')
                selected=PATHS[address]
            m.reg_write(UC_X86_REG_EAX,result);m.reg_write(UC_X86_REG_ESP,sp+4+adjust);m.reg_write(UC_X86_REG_EIP,ret);return
        if address not in allowed:raise RuntimeError(f'dirty redraw escape {address:08X}')
        visited.add(address)
    def written(m,access,address,size,value,data):
        if not((STACK-0x1000<=address and address+size<=STACK)or(0x4b08d0<=address and address+size<=0x4b08e0)or
            (0x4b0908<=address and address+size<=0x4b0918)or(0x4b3948<=address and address+size<=0x4b3958)or
            (address in(0x4cf650,0x4b0900)and size==4)or(address in(0x4b0918,0x4d2690,0x4b3a00,0x4b3c24,0x4b2de4,0x4b3420)and size==2)):
            raise RuntimeError(f'dirty redraw write {address:08X}/{size}')
    cpu.hook_add(UC_HOOK_CODE,instruction);cpu.hook_add(UC_HOOK_MEM_WRITE,written);cpu.emu_start(START,STOP,count=10000)
    if cpu.reg_read(UC_X86_REG_EIP)!=STOP or cpu.reg_read(UC_X86_REG_ESP)!=STACK+4:raise RuntimeError('redraw frame completion')
    stage=3 if selected else 2 if prepared else 1 if traversal is not None else 0
    if prepared and not selected and clip_result!=0:raise RuntimeError('prepared without a draw or clip rejection')
    output=bytes((stage,initializations,selected))+struct.pack('<4i',*expanded)
    for value in (traversal,raster):output+=bytes((value is not None,))+struct.pack('<4i',*(value if value is not None else(0,0,0,0)))
    return dict(case=case,input_fnv1a=fnv(input_packet(f)),output_fnv1a=fnv(output),stage=stage,path=selected),output,visited


def run(exe,out):
    exe,out=exe.resolve(),out.resolve();root=Path('work/m1').resolve();targets=[out/'dirty-redraw.json',out/'dirty-redraw.bin']
    if not out.is_relative_to(root)or any(not p.resolve().is_relative_to(root)or p.is_symlink()or(p.exists()and p.stat().st_nlink!=1)for p in targets):raise ValueError('unaliased outputs must stay under work/m1')
    if any(p==exe or(p.exists()and p.samefile(exe))for p in targets):raise ValueError('source overwrite')
    raw=exe.read_bytes()
    if hashlib.sha256(raw).hexdigest()!=HASH:raise ValueError('unsupported executable SHA256')
    pe=pefile.PE(data=raw);rows=[];packets=[];visited=set()
    for case in range(CASE_COUNT):
        baseline=None
        for fill in (0,0x5a,0xa5,0xff):
            row,packet,seen=execute(pe,case,fill);again,repeated,_=execute(pe,case,fill)
            if row!=again or packet!=repeated or(baseline is not None and baseline!=packet):raise RuntimeError('unstable dirty redraw')
            baseline=packet;rows.append(dict(row,fill=fill));packets.append(packet);visited.update(seen)
    packed=b''.join(packets);combined=fnv(packed);out.mkdir(parents=True,exist_ok=True);targets[1].write_bytes(packed)
    targets[0].write_text(json.dumps(dict(exe_sha256=HASH,scope=__doc__,cases=rows,unique_instructions=len(visited),combined_fnv1a=combined),indent=2)+'\n',encoding='utf-8')
    print(f'{len(rows)} repeated structural cases; {len(visited)} instructions; FNV {combined}')


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--exe',type=Path,required=True);p.add_argument('--out',type=Path,required=True);a=p.parse_args();run(a.exe,a.out)
