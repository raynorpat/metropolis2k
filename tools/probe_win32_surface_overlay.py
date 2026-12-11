"""Continuous original surface walk, tile body and numeric sprite dispatch.

Labels are explicitly disabled. Adapters: GDI DC acquire/release, CRT TLS,
final pixel/shadow requests, host USER32 rectangles. No terrain raster parity.
"""
import argparse,ctypes,hashlib,json,struct
from ctypes import wintypes
from pathlib import Path
import pefile
from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE,UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX,UC_X86_REG_EBP,UC_X86_REG_ESP,UC_X86_REG_EIP
from probe_win32_dispatch import HASH,put,u32,resolve
from probe_win32_census_history import fnv,words
from probe_win32_power import function_instructions
from probe_win32_entity_sprite import tables

ROOTS=(0x431d76,0x430fc2,0x42fc8c)
STACK,STOP,TLS,VIEW,DC,SETRECT,UNIONRECT=0x2008000,0x200f000,0x2001000,0x2002000,0x2003000,0x200f100,0x200f200
BUILD,FLAGS,TEXT,ALTM,METRICS,THINGS,TERRAIN,ZONE,TRAFFIC=(0x3000000+i*0x10000 for i in range(9))
UNDERGROUND=0x3090000
LABELS,VTABLE,FONT=0x30a0000,0x2004000,0x200f300
DIRTY=0x4b3948
FILLS=(0,0x5a,0xa5,0xff)
MARKERS=(0xfb,0xfd,0xc9,0xca,0xcb,0xf0,0xfc,0xfe,0xff,0xfa,0xc8,0xf1,0x32,0x33)
RANGES=((0x431d76,0x4326e8),(0x430fc2,0x431b01),(0x42fc8c,0x430d5c),
    (0x44012b,0x440510),(0x442fdf,0x443746),(0x44406d,0x4448e9),(0x451974,0x451b61),(0x46f51f,0x46f554),(0x42ed02,0x42f4b8))


def fixture(case):
    z,v=divmod(case,4)
    return dict(zoom=z,variant=v,origin=(32760,-32760)if v==3 else(0,0),
        clip=(32000,-40000,33000,40000)if v==3 else(-1,1000,1,1200)if v in(1,2)else(-1,-1000,1,1000),
        crt=(11,0xffffffff,0x80000000,1)[v],feedback=(1,0,0x8000,0xffff)[v],shadow=0xa5a5a5a5)


def underground_fixture(case):
    if case<12:
        f=fixture(case)
        if f['variant']!=3:f['clip']=(-(8<<f['zoom'])-1,*f['clip'][1:])
    elif case>=36:
        z=case-36;f=fixture(z*4);f['origin']=(0,32766-(1<<z));f['clip']=(-(8<<z)-1,32767,1,32767-(8<<z))
    else:
        z,v=divmod(case-12,8);f=fixture(z*4)
        left=-(8<<z)-1
        if v<3:f['clip']=(left,(5<<z)+v-1,1,1000)
        elif v<6:f['clip']=(left,-1000,1,-(7<<z)+v-4)
        elif v==6:f['clip']=(-2147483648,-1000,2147483647,1000)
        else:f['clip']=(left,-1000,1,2147483647)
    f['underground']=0x80000000 if f['variant']==3 else 2
    return f


def label_data(case):
    v=case%4;lengths=(0,7,23,24);records=bytearray((r*37+b*11)%255+1 for r in range(256)for b in range(25))
    for r in range(256):records[r*25+24]=0
    records[25+lengths[v]]=0;records[50*25+lengths[(v+1)%4]]=0
    records[6250:6275]=bytes((b*17+3)%255+1 for b in range(25));names=bytearray()
    for side,length in enumerate((0,5,21,31)):
        row=bytearray((side*53+b*17+v*31)%255+1 for b in range(32));row[length]=0;names+=row
    return bytes(records),bytes(names)


def execute(pe,image,case,fill,underground=False,labelled=False,surface_zoom=None,clip_override=None):
    f=underground_fixture(case)if underground else fixture(case);z=f['zoom'];cpu=Uc(UC_ARCH_X86,UC_MODE_32)
    if clip_override is not None:f['clip']=clip_override
    root_zoom=z if surface_zoom is None else surface_zoom
    if surface_zoom is not None and (underground or root_zoom not in range(3)):
        raise ValueError('explicit surface root zoom requires surface mode and zoom0..2')
    if labelled:f.update(labels=0x80000000 if f['variant']==3 else 1,rotation=(0,1,65535,32768)[f['variant']])
    cpu.mem_map(0x400000,0x200000);cpu.mem_write(0x400000,image);cpu.mem_map(0x2000000,0x10000)
    for base in(BUILD,FLAGS,TEXT,ALTM,METRICS,THINGS,TERRAIN,ZONE,TRAFFIC):cpu.mem_map(base,0x10000)
    if underground:
        cpu.mem_map(UNDERGROUND,0x10000);cpu.mem_write(0x4b3dd0,words([UNDERGROUND+i*128 for i in range(128)]))
    if labelled:
        records,names=label_data(case);cpu.mem_map(LABELS,0x10000);cpu.mem_write(LABELS,records);cpu.mem_write(0x4b3958,names)
        for a,v in((0x4b2d98,LABELS),(DC,VTABLE),(VTABLE+0x30,FONT)):put(cpu,a,v)
        put(cpu,0x4b202c,f['rotation'],2)
    for pointer,base,stride in((0x4b50f0,BUILD,128),(0x4b3710,FLAGS,128),(0x4b3200,TEXT,128),
        (0x4b3a10,ALTM,256),(0x4b2b58,TERRAIN,128),(0x4b2df0,ZONE,128),(0x4b3540,TRAFFIC,64)):
        cpu.mem_write(pointer,words([base+i*stride for i in range(64 if base==TRAFFIC else 128)]))
    for pointer,base,stride in((0x4b50f0,BUILD,128),(0x4b3710,FLAGS,128),(0x4b3200,TEXT,128),
        (0x4b3a10,ALTM,256),(0x4b2b58,TERRAIN,128),(0x4b2df0,ZONE,128),(0x4b3540,TRAFFIC,64)):
        count=64 if base==TRAFFIC else 128
        if bytes(cpu.mem_read(pointer,count*4))!=words([base+i*stride for i in range(count)]):raise RuntimeError('overlapping fixture row tables')
    if underground and bytes(cpu.mem_read(0x4b3dd0,512))!=words([UNDERGROUND+i*128 for i in range(128)]):raise RuntimeError('overlapping underground row table')
    for i,marker in enumerate(MARKERS,1):
        index=i*128+i;put(cpu,TEXT+index,marker,1);put(cpu,ALTM+index*2,(i%4)*33,2)
        put(cpu,TERRAIN+index,16 if i%2 else 15,1)
        if f['variant']==2 and i in(3,4):put(cpu,BUILD+index,112,1)
        if f['variant']==3 and i in(2,8,9):put(cpu,FLAGS+index,4,1)
        if underground:put(cpu,UNDERGROUND+index,(i*3)%33,1)
    for x,y,marker in((2,6,0xfd),(3,5,0xff),(2,8,0xcb)):
        index=x*128+y;put(cpu,TEXT+index,marker,1);put(cpu,ALTM+index*2,0xe3,2);put(cpu,TERRAIN+index,16,1)
    if underground:
        index=8*128+6;put(cpu,TEXT+index,0xfb,1);put(cpu,ALTM+index*2,0x21,2);put(cpu,TERRAIN+index,16,1)
    if labelled:
        put(cpu,TEXT+10*128+10,0,1);put(cpu,TEXT+128+2,1,1)
        for x,y in((0,0),(0,1),(1,0),(127,127),(126,127),(127,126)):put(cpu,TEXT+x*128+y,250,1)
    for record,kind,x,y in((0,6,3,3),(1,5,4,4),(2,0,0,0),(39,15,6,6)):
        cpu.mem_write(THINGS+record*12,bytes([kind,1,0,x,y,0,0,0,0,0,0,0]))
    for a,v,n in((0x4b3034,THINGS,4),(0x4b3db8,METRICS,4),(0x4ce6f4,VIEW,4),(VIEW+0x140,z,2),
        (VIEW+0x34,DC,4),(TLS+20,f['crt'],4),(0x4b677c,f['feedback'],4),(0x4b13c0,f['shadow'],4),
        (0x4d1cd8,f.get('underground',0),4),(0x4d1ce0,1,4),(0x4d1ce4,f.get('labels',0),4),(0x4d1ce8,1,4),(0x4d1cdc,0,4),(0x4cff6c,1,4),
        (0x4d1858,0,4),(0x4b0918,0xf0,2),(0x4d7cd0,SETRECT,4),(0x4d7ccc,UNIONRECT,4)):
        put(cpu,a,v,n)
    for a,v in zip((0x4b3918,0x4b391c),f['origin']):put(cpu,a,v,2)
    for a,v in zip((0x4b0908,0x4b090c,0x4b0910,0x4b0914),f['clip']):put(cpu,a,v)
    cpu.mem_write(DIRTY,struct.pack('<4i',0,0,0,0))
    for a,b in tables(0,0,z):cpu.mem_write(a,b)
    cpu.mem_write(METRICS,b''.join(struct.pack('<IHH',0,1+i%83,1+i%97)for i in range(1500)))
    input_packet=struct.pack('<Hhh4i7I',z,*f['origin'],*f['clip'],f['crt'],f['feedback'],f['shadow'],f.get('underground',0),1,1,f.get('labels',0))
    for base,size in((ALTM,32768),(TERRAIN,16384),(BUILD,16384),(FLAGS,16384),(TEXT,16384),(THINGS,480)):
        input_packet+=bytes(cpu.mem_read(base,size))
    if underground:input_packet+=bytes(cpu.mem_read(UNDERGROUND,16384))
    input_packet+=b''.join(bytes(cpu.mem_read(a,len(b)))for a,b in tables(0,0,z))
    input_packet+=b''.join(bytes(cpu.mem_read(METRICS+i*8+4,4))for i in range(1500))
    if labelled:input_packet+=struct.pack('<H',f['rotation'])+names+records
    if surface_zoom is not None:input_packet+=struct.pack('<H',root_zoom)
    cpu.mem_write(STACK-0x2000,bytes([fill])*0x2000);put(cpu,STACK,STOP);cpu.reg_write(UC_X86_REG_ESP,STACK)
    allowed=set()
    for start in(0x477937,0x479d15,0x44890d,0x44395b):allowed.update(function_instructions(pe,start))
    if labelled:allowed.update(function_instructions(pe,0x4799b0))
    resolutions={};requests=[];events=[];label_count=0;visited=set();crt=feedback=0;walk=[];yields=0
    user32=ctypes.WinDLL('user32',use_last_error=True)
    user32.SetRect.argtypes=[ctypes.POINTER(wintypes.RECT)]+[ctypes.c_int]*4;user32.SetRect.restype=wintypes.BOOL
    user32.UnionRect.argtypes=[ctypes.POINTER(wintypes.RECT)]*3;user32.UnionRect.restype=wintypes.BOOL
    def in_range(a):return any(lo<=a<hi for lo,hi in RANGES)
    def instruction(m,a,n,d):
        nonlocal crt,feedback,yields,label_count
        if labelled and a==0x44033c:
            frame=m.reg_read(UC_X86_REG_EBP);x=u32(m,frame+8)&65535;y=u32(m,frame+12)&65535
            marker=bytes(m.mem_read(TEXT+x*128+y,1))[0];length=m.reg_read(UC_X86_REG_EAX)
            if not(0<=x<128 and 0<=y<128 and(marker in range(1,51)or marker==250)and length<=24):raise RuntimeError('label preparation boundary')
            text=bytes(m.mem_read(LABELS+marker*25,length+1)).ljust(25,b'\0')
            events.append(struct.pack('<5B',2,x,y,marker,length)+text);label_count+=1
            m.reg_write(UC_X86_REG_EIP,0x440428);return
        if underground and a==0x42ee48:
            sp=m.reg_read(UC_X86_REG_ESP);x=u32(m,sp+4)&65535;y=u32(m,sp+8)&65535
            if x>=128 or y>=128:raise RuntimeError('underground visit outside map')
            walk.append((x,y))
        if underground and a==0x44890d:yields+=1
        target=a
        if 0x401000<=a<0x403000:
            if a not in resolutions:resolutions[a]=resolve(pe,a)
            target=resolutions[a]
            # Let bound thunks execute; adapters run at their resolved entries.
            if not(in_range(target)or target in allowed or target in(0x471b67,0x471cfe,0x471e2a,0x466069,0x4660c0)):
                raise RuntimeError(f'overlay thunk escape {a:08X}->{target:08X}')
            visited.add((a,n));return
        if a in(0x47f4ab,0x471b67,0x471cfe,0x471e2a,0x466069,0x4660c0,SETRECT,UNIONRECT,FONT):
            sp=m.reg_read(UC_X86_REG_ESP);ret=u32(m,sp);adjust=4;result=0
            if a==0x47f4ab:
                if ret!=0x479d1a:raise RuntimeError('TLS callsite')
                result=TLS
            elif a==0x466069:result=DC
            elif a==0x4660c0:adjust=8
            elif a==FONT:adjust=8
            elif a in(0x471b67,0x471cfe,0x471e2a):
                if 0x442fdf<=ret<0x4448e9 or 0x451974<=ret<0x451b61:
                    args=[u32(m,sp+i)&65535 for i in(4,8,12,16)]
                    if args[0]>=1500:raise RuntimeError('overlay metric domain')
                    request=(1 if a==0x471e2a else 0,*args);requests.append(request)
                    if labelled:events.append(struct.pack('<B4H',*request))
            elif a==SETRECT:
                destination=u32(m,sp+4)
                if not STACK-0x2000<=destination<=STACK-16:raise RuntimeError('SetRect destination')
                rect=wintypes.RECT();result=user32.SetRect(ctypes.byref(rect),*struct.unpack('<4i',m.mem_read(sp+8,16)))
                m.mem_write(destination,bytes(rect));adjust=24
            else:
                destination,first,second=struct.unpack('<3I',m.mem_read(sp+4,12))
                if destination!=DIRTY or second!=DIRTY or not STACK-0x2000<=first<=STACK-16:raise RuntimeError('UnionRect arguments')
                one=wintypes.RECT.from_buffer_copy(bytes(m.mem_read(first,16)));two=wintypes.RECT.from_buffer_copy(bytes(m.mem_read(second,16)))
                result=user32.UnionRect(ctypes.byref(two),ctypes.byref(one),ctypes.byref(two));m.mem_write(DIRTY,bytes(two));adjust=16
            m.reg_write(UC_X86_REG_EAX,result);m.reg_write(UC_X86_REG_ESP,sp+adjust);m.reg_write(UC_X86_REG_EIP,ret);return
        if not(in_range(a)or a in allowed):raise RuntimeError(f'overlay escape {a:08X}')
        visited.add((a,n))
        if a==0x479d15:crt+=1
        if a==0x46f51f:feedback+=1
    def written(m,access,a,n,value,d):
        if not((STACK-0x2000<=a and a+n<=STACK)or(TEXT<=a and a+n<=TEXT+16384)or
            (a in(TLS+20,0x4b677c,0x4b13c0,0x4b0908,0x4b090c,0x4b0914)and n==4)or
            (labelled and LABELS+6250<=a and a+n<=LABELS+6275)):
            raise RuntimeError(f'overlay write {a:08X}/{n}')
    cpu.hook_add(UC_HOOK_CODE,instruction);cpu.hook_add(UC_HOOK_MEM_WRITE,written)
    cpu.emu_start(0x42ed02 if underground else ROOTS[root_zoom],STOP,count=20000000)
    if cpu.reg_read(UC_X86_REG_EIP)!=STOP or cpu.reg_read(UC_X86_REG_ESP)!=STACK+4:raise RuntimeError('overlay return/frame')
    packet=struct.pack('<5I',u32(cpu,TLS+20),u32(cpu,0x4b677c),u32(cpu,0x4b13c0),crt,feedback)
    packet+=bytes(cpu.mem_read(DIRTY,16))+bytes(cpu.mem_read(TEXT,16384))+struct.pack('<I',len(requests))
    packet+=b''.join(struct.pack('<B4H',*r)for r in requests)
    if labelled:packet+=bytes(cpu.mem_read(LABELS,6400))+struct.pack('<I',len(events))+b''.join(events)
    result=dict(case=case,input_fnv1a=fnv(input_packet),crt_draws=crt,feedback_draws=feedback,requests=len(requests),output_fnv1a=fnv(packet))
    if labelled:result.update(label_requests=label_count,event_count=len(events))
    if underground:
        trace=bytes(cpu.mem_read(0x4b0908,16))+struct.pack('<II',yields,len(walk))+b''.join(struct.pack('<2B',*v)for v in walk)
        result.update(traversal_fnv1a=fnv(trace),yield_calls=yields,tile_visits=len(walk))
    return result,packet,visited


def run(exe,out):
    exe,out=exe.resolve(),out.resolve();root=Path('work/m1').resolve();targets=[out/'surface-overlay.json',out/'surface-overlay.bin']
    if not out.is_relative_to(root)or any(not p.resolve().is_relative_to(root)or p.is_symlink()or(p.exists()and p.stat().st_nlink!=1)for p in targets):raise ValueError('unaliased outputs must stay under work/m1')
    if any(p==exe or(p.exists()and p.samefile(exe))for p in targets):raise ValueError('source overwrite')
    raw=exe.read_bytes()
    if hashlib.sha256(raw).hexdigest()!=HASH:raise ValueError('unsupported PE SHA256')
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();rows=[];packets=[];visited=set()
    for case in range(12):
        baseline=None
        for fill in FILLS:
            row,packet,seen=execute(pe,image,case,fill);again,repeated,_=execute(pe,image,case,fill)
            if row!=again or packet!=repeated or(baseline is not None and baseline!=packet):raise RuntimeError('unstable surface overlay')
            baseline=packet;rows.append(dict(row,fill=fill));packets.append(packet);visited.update(seen)
    out.mkdir(parents=True,exist_ok=True);targets[1].write_bytes(b''.join(packets))
    targets[0].write_text(json.dumps(dict(exe_sha256=HASH,scope=__doc__,fixtures=[fixture(i)for i in range(12)],
        packing='CRT,feedback,shadow,CRTdraws,feedbackDraws:5*u32; dirty4*i32; XTXT16384; request count u32; requests(kind u8,sprite/x/y/flip4*u16)',
        cases=rows,unique_instructions=len(visited),combined_fnv1a=fnv(b''.join(packets))),indent=2)+'\n',encoding='utf-8')
    print(f'{len(rows)} repeated surface overlay cases; {len(visited)} instructions; FNV{fnv(b"".join(packets))}')

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--exe',type=Path,required=True);p.add_argument('--out',type=Path,required=True)
    a=p.parse_args();run(a.exe,a.out)
