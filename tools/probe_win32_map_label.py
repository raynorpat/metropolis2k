"""Original0044012B label preparation through actual strlen at0044033C.

GDI acquire/release/font selection and nonlabel entity/special branches are
explicit adapters. Pixel geometry after the preparation boundary is excluded.
"""
import argparse,hashlib,json,struct
from pathlib import Path
import pefile
from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE,UC_HOOK_MEM_WRITE,UC_HOOK_MEM_READ
from unicorn.x86_const import UC_X86_REG_EAX,UC_X86_REG_ESP,UC_X86_REG_EIP
from probe_win32_dispatch import HASH,put,u32,resolve
from probe_win32_census_history import fnv,words
from probe_win32_power import function_instructions

START,PREPARED,STACK,STOP=0x44012b,0x44033c,0x2008000,0x200f000
VIEW,DC,VTABLE,FONT,TEXT,LABELS=0x2001000,0x2002000,0x2003000,0x200f100,0x3000000,0x3010000
FILLS=(0,0x5a,0xa5,0xff)
COORDS=((0,0),(1,1),(126,0),(127,1),(127,126),(126,127),(0,127),(1,126),
    (2,0),(125,1),(127,2),(126,125),(2,127),(125,126),(0,2),(1,125),
    (63,0),(64,1),(127,63),(126,64),(64,127),(63,126),(0,64),(1,63))
ROTATIONS=(0,1,2,3,65535,32768)


def fixture(case):
    if case<144:x,y=COORDS[case//6];marker=250;enabled=1;rotation=ROTATIONS[case%6];length=24
    elif case<180:
        n=case-144;marker=(0,1,50,51,200,201,240,241,249,250,251,255)[n//3];enabled=(0,1,0x80000000)[n%3]
        x,y=(0,0)if marker==250 else(64,63);rotation=ROTATIONS[n%6];length=(0,1,23,24)[case%4]
    else:
        n=case-180;marker=(1,50)[n//8];enabled=(1,0x80000000)[n%2];x,y=64,63;rotation=3;length=(0,1,23,24)[n//2%4]
    labels=bytearray((r*37+b*11)%255+1 for r in range(256)for b in range(25))
    for r in range(256):labels[r*25+24]=0
    for r in(1,50):labels[r*25+length]=0
    labels[250*25:251*25]=bytes((i*17+3)%255+1 for i in range(25))
    names=bytearray()
    for side in range(4):
        row=bytearray((side*53+j*17)%255+1 for j in range(32));row[(0,1,19,20,21,31)[(case//6+side)%6]]=0;names+=row
    return dict(x=x,y=y,marker=marker,enabled=enabled,rotation=rotation,zoom=case%3),bytes(labels),bytes(names)


def execute(pe,image,case,fill,interior=False):
    f,labels,names=fixture(case)
    if interior:f.update(x=64,y=64,marker=250,enabled=1)
    cpu=Uc(UC_ARCH_X86,UC_MODE_32);cpu.mem_map(0x400000,0x200000);cpu.mem_write(0x400000,image)
    cpu.mem_map(0x2000000,0x10000);cpu.mem_map(TEXT,0x10000);cpu.mem_map(LABELS,0x10000)
    cpu.mem_write(STACK-0x1000,bytes([fill])*0x1014);seen=bytearray(0x1014);seen[0x1000:]=b'\1'*20
    cpu.mem_write(0x4b3200,words([TEXT+i*128 for i in range(128)]));put(cpu,TEXT+f['x']*128+f['y'],f['marker'],1)
    cpu.mem_write(LABELS,labels);cpu.mem_write(0x4b3958,names)
    for a,v,n in((0x4ce6f4,VIEW,4),(VIEW+0x34,DC,4),(VIEW+0x140,f['zoom'],2),(DC,VTABLE,4),(VTABLE+0x30,FONT,4),
        (0x4d1ce4,f['enabled'],4),(0x4b202c,f['rotation'],2),(0x4b2d98,LABELS,4)):
        put(cpu,a,v,n)
    cpu.mem_write(STACK,struct.pack('<5I',STOP,f['x'],f['y'],0,0));cpu.reg_write(UC_X86_REG_ESP,STACK)
    allowed=function_instructions(pe,0x477937)|function_instructions(pe,0x4799b0);resolutions={};visited=set();prepared=False;length=0
    def instruction(m,a,n,d):
        nonlocal prepared,length
        if a==PREPARED:
            prepared=True;length=m.reg_read(UC_X86_REG_EAX)
            if length>24:raise RuntimeError('prepared label exceeds record')
            m.emu_stop();return
        if 0x401000<=a<0x403000:
            if a not in resolutions:resolutions[a]=resolve(pe,a)
            if resolutions[a]not in(0x477937,0x466069,0x4660c0,0x442fdf,0x451974):raise RuntimeError('label thunk escape')
            visited.add((a,n));return
        if a in(0x466069,0x4660c0,FONT,0x442fdf,0x451974):
            sp=m.reg_read(UC_X86_REG_ESP);ret=u32(m,sp);pop=4 if a in(0x4660c0,FONT)else 12 if a==0x442fdf else 0
            m.reg_write(UC_X86_REG_EAX,DC if a==0x466069 else 0);m.reg_write(UC_X86_REG_ESP,sp+4+pop);m.reg_write(UC_X86_REG_EIP,ret);return
        if not(START<=a<PREPARED or 0x440428<=a<0x44043d or a in allowed):raise RuntimeError(f'label escape {a:08X}')
        visited.add((a,n))
    def written(m,access,a,n,value,d):
        if (STACK-0x1000<=a and a+n<=STACK)or(a in(STACK+12,STACK+16)and n==2):seen[a-STACK+0x1000:a-STACK+0x1000+n]=b'\1'*n
        elif not(LABELS+6250<=a and a+n<=LABELS+6275):raise RuntimeError(f'label write {a:08X}/{n}')
    ranges=((LABELS,6400),(0x4b3958,128),(VIEW+0x34,4),(VIEW+0x140,2),(DC,4),(VTABLE+0x30,4),
        (0x4b3200+f['x']*4,4),(TEXT+f['x']*128+f['y'],1),(0x4ce6f4,4),(0x4d1ce4,4),(0x4b202c,2),(0x4b2d98,4),(0x4b0888+f['zoom']*4,4))
    def read(m,access,a,n,value,d):
        if STACK-0x1000<=a and a+n<=STACK+20:
            if not all(seen[a-STACK+0x1000:a-STACK+0x1000+n]):raise RuntimeError(f'uninitialized label stack read {a:08X}')
        elif not any(start<=a and a+n<=start+size for start,size in ranges):raise RuntimeError(f'label read {a:08X}/{n}')
    cpu.hook_add(UC_HOOK_CODE,instruction);cpu.hook_add(UC_HOOK_MEM_WRITE,written);cpu.hook_add(UC_HOOK_MEM_READ,read)
    cpu.emu_start(START,STOP,count=10000)
    if not prepared and(cpu.reg_read(UC_X86_REG_EIP)!=STOP or cpu.reg_read(UC_X86_REG_ESP)!=STACK+4):raise RuntimeError('label completion/frame')
    text=bytes(cpu.mem_read(LABELS+f['marker']*25,length+1))if prepared else b''
    output=bytes(cpu.mem_read(LABELS,6400))+bytes((int(prepared),length))+text.ljust(25,b'\0')
    inputs=struct.pack('<HHBIHH',f['x'],f['y'],f['marker'],f['enabled'],f['rotation'],f['zoom'])+names+labels
    return dict(case=case,input_fnv1a=fnv(inputs),output_fnv1a=fnv(output),prepared=prepared,length=length),output,visited


def run(exe,out):
    exe,out=exe.resolve(),out.resolve();root=Path('work/m1').resolve();targets=[out/'map-label.json',out/'map-label.bin']
    if not out.is_relative_to(root)or any(not p.resolve().is_relative_to(root)or p.is_symlink()or(p.exists()and p.stat().st_nlink!=1)for p in targets):raise ValueError('unaliased outputs must stay under work/m1')
    if any(p==exe or(p.exists()and p.samefile(exe))for p in targets):raise ValueError('source overwrite')
    raw=exe.read_bytes()
    if hashlib.sha256(raw).hexdigest()!=HASH:raise ValueError('unsupported PE SHA256')
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();rows=[];packets=[];visited=set()
    for case in range(196):
        baseline=None;baseline_row=None
        for fill in FILLS:
            row,packet,seen=execute(pe,image,case,fill);again,repeated,_=execute(pe,image,case,fill)
            if row!=again or packet!=repeated or(baseline is not None and(baseline!=packet or baseline_row!=row)):raise RuntimeError('unstable label preparation')
            baseline=packet;baseline_row=row;rows.append(dict(row,fill=fill));packets.append(packet);visited.update(seen)
    for fill in FILLS:
        try:execute(pe,image,0,fill,True)
        except RuntimeError as exc:
            if 'uninitialized label stack read'not in str(exc):raise
        else:raise RuntimeError('interior neighbor label unexpectedly initialized')
    out.mkdir(parents=True,exist_ok=True);targets[1].write_bytes(b''.join(packets))
    targets[0].write_text(json.dumps(dict(exe_sha256=HASH,scope=__doc__,packing='labels6400; prepared u8; length u8; text25 with canonical zero padding',
        interior_neighbor='rejected native uninitialized segment read for all four fills',cases=rows,unique_instructions=len(visited),combined_fnv1a=fnv(b''.join(packets))),indent=2)+'\n',encoding='utf-8')
    print(f'{len(rows)} repeated label cases; {len(visited)} instructions; FNV{fnv(b"".join(packets))}; interior uninitialized reads rejected')

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--exe',type=Path,required=True);p.add_argument('--out',type=Path,required=True)
    a=p.parse_args();run(a.exe,a.out)
