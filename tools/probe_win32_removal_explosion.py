"""Original0044B0E2..0044B23E single generic explosion frame and dirty helper.

Actual CRT479D15 and dirty expansion44C28C execute. Graphics prepare/draw/
cleanup/present, sound and100ms timer wait are explicit ordered boundaries.
The wait is recorded, never treated as a pure-delay simulation callback.
"""
import argparse,hashlib,json,struct
from pathlib import Path
import pefile
from unicorn import UC_HOOK_CODE,UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX,UC_X86_REG_ECX,UC_X86_REG_EBP,UC_X86_REG_EIP,UC_X86_REG_ESP
from probe_win32_census_history import machine,fnv
from probe_win32_dispatch import HASH,put,u32,resolve
from probe_win32_terrain import interval
from probe_win32_power import function_instructions

START,END,FRAME,TLS,VIEW,ACTIVE,METRICS,PRESENT=0x44b0e2,0x44b23e,0x2009000,0x2001000,0x2002000,0x2003000,0x3000000,0x200f000
CASE_COUNT=192

def fixture(case):
    zoom,v=divmod(case,64);size=v//16+1;v%=16
    return dict(zoom=zoom,size=size,frame=v%size,active=(0,1,2,-1,12,13,29,-32768)[v%8],
        x=(10,32767,-32768,-7)[v//4],y=(20,-32768,32767,11)[v//4],
        seed=((0,1,11,0xffffffff)[v%4]^case)&0xffffffff,sound=(0,1,0x80000000,0xffffffff)[v//4],
        automatic=(0,1,0x80000000,0xffffffff)[v%4],main=bool(v&1),prepared=bool(v&2),
        dirty=((11,22,33,44),(0,-1000,0,0),(100,100,10,10),(-2147483648,-2147483648,2147483647,2147483647))[v//4],
        heights=[(i*997+case*31)&65535 for i in range(1500)])

def input_packet(f):
    return struct.pack('<BBHhhhIIIBB',f['zoom'],f['size'],f['frame'],f['active'],f['x'],f['y'],f['seed'],f['sound'],f['automatic'],f['main'],f['prepared'])+struct.pack('<4i',*f['dirty'])+struct.pack('<1500H',*f['heights'])

def execute(pe,case,fill):
    f=fixture(case);cpu=machine(pe);cpu.mem_map(METRICS,0x10000);cpu.mem_write(FRAME-0x2000,bytes([fill])*0x2000)
    view=0x4b3818 if f['main']else VIEW
    for a,v,n in ((ACTIVE+0x140,f['active'],2),(ACTIVE+0x142,f['automatic'],4),(0x4b3db8,METRICS,4),(TLS+20,f['seed'],4),(0x4d7d48,PRESENT,4)):
        put(cpu,a,v,n)
    for i,height in enumerate(f['heights']):put(cpu,METRICS+i*8+4,height,2)
    cpu.mem_write(0x4b3948,struct.pack('<4i',*f['dirty']))
    for offset,value,n in ((-0x64,view+0x44,4),(-0x68,view+0x130,4),(-0x58,0x12345678,4),(-0x3c,view,4),
        (-0x14,f['size'],2),(-0x24,f['x'],2),(-0x44,2<<f['zoom'],4),(-0x20,4<<f['zoom'],2),(-0xc,500*f['zoom'],2),
        (-0x18,f['y'],2),(-0x30,f['frame']*(2<<f['zoom']),2),(-0x54,f['sound'],4)):
        put(cpu,FRAME+offset,value,n)
    cpu.reg_write(UC_X86_REG_EBP,FRAME);cpu.reg_write(UC_X86_REG_ESP,FRAME-0x80)
    boundaries={0x429c65:0,0x471b67:0,0x477937:0,0x40af21:8,0x429d06:0,PRESENT:4,0x41ea6f:4,0x44c72d:0}
    allowed=interval(pe,START,END)|function_instructions(pe,0x479d15)|function_instructions(pe,0x44c28c)
    visited=set();requests=[];events=[];draws=0
    def rect(address):return struct.unpack('<4i',cpu.mem_read(address,16))
    def event(kind,value=0,rectangle=None):events.append((kind,value,rectangle))
    def instruction(m,a,size,data):
        nonlocal draws
        if 0x401000<=a<0x403000:
            target=resolve(pe,a)
            if target not in boundaries and target!=0x44c28c:raise RuntimeError(f'explosion thunk escape {a:08X}')
            visited.add(a);return
        if a==0x479d15:draws+=1
        if a==0x47f4ab:
            sp=m.reg_read(UC_X86_REG_ESP)
            if u32(m,sp)!=0x479d1a:raise RuntimeError('unexpected explosion TLS caller')
            m.reg_write(UC_X86_REG_EAX,TLS);m.reg_write(UC_X86_REG_ESP,sp+4);m.reg_write(UC_X86_REG_EIP,0x479d1a);return
        if a in boundaries:
            sp=m.reg_read(UC_X86_REG_ESP);ret=u32(m,sp);result=0
            if a==0x429c65:event(0);result=f['prepared']
            elif a==0x471b67:
                values=[u32(m,sp+i)&65535 for i in(4,8,12,16,20)]
                if values[4]!=0:raise RuntimeError('unexpected explosion sprite mode')
                requests.append(tuple(values[:4]));event(1,len(requests)-1)
            elif a==0x477937:result=ACTIVE
            elif a==0x40af21:
                active=m.reg_read(UC_X86_REG_ECX)==ACTIVE;pointer=u32(m,sp+4);erase=u32(m,sp+8)
                if erase!=int(not active)or(active and pointer):raise RuntimeError('unexpected explosion invalidation')
                event(2 if active else 4,0,rect(pointer)if pointer else None)
            elif a==0x429d06:event(3)
            elif a==PRESENT:event(5)
            elif a==0x41ea6f:event(6,u32(m,sp+4))
            elif a==0x44c72d:event(7,u32(m,sp+4))
            m.reg_write(UC_X86_REG_EAX,int(result));m.reg_write(UC_X86_REG_ESP,sp+4+boundaries[a]);m.reg_write(UC_X86_REG_EIP,ret);return
        if a not in allowed:raise RuntimeError(f'explosion instruction escape {a:08X}')
        visited.add(a)
    def written(m,access,address,size,value,data):
        if not((FRAME-0x2000<=address and address+size<=FRAME)or(0x4b3948<=address and address+size<=0x4b3958)or(address==TLS+20 and size==4)):
            raise RuntimeError(f'explosion write {address:08X}/{size}')
    cpu.hook_add(UC_HOOK_CODE,instruction);cpu.hook_add(UC_HOOK_MEM_WRITE,written);cpu.emu_start(START,END,count=100000)
    if cpu.reg_read(UC_X86_REG_EIP)!=END or cpu.reg_read(UC_X86_REG_ESP)!=FRAME-0x80:raise RuntimeError('incomplete explosion frame')
    output=struct.pack('<4i4I',*rect(0x4b3948),u32(cpu,TLS+20),u32(cpu,FRAME-0x54),draws,len(requests))
    for r in requests:output+=struct.pack('<4H',*r)
    output+=struct.pack('<I',len(events))
    for kind,value,rectangle in events:output+=struct.pack('<BIB4i',kind,value,rectangle is not None,*(rectangle or(0,0,0,0)))
    return dict(case=case,input_fnv1a=fnv(input_packet(f)),output_fnv1a=fnv(output)),output,visited

def run(exe,out):
    exe,out=exe.resolve(),out.resolve();root=Path('work/m1').resolve();targets=[out/'removal-explosion.json',out/'removal-explosion.bin']
    if not out.is_relative_to(root)or any(not p.resolve().is_relative_to(root)or p.is_symlink()or(p.exists()and p.stat().st_nlink!=1)for p in targets):raise ValueError('unaliased outputs must stay under work/m1')
    if any(p==exe or(p.exists()and p.samefile(exe))for p in targets):raise ValueError('source overwrite')
    raw=exe.read_bytes()
    if hashlib.sha256(raw).hexdigest()!=HASH:raise ValueError('unsupported executable SHA256')
    pe=pefile.PE(data=raw);rows=[];packets=[];visited=set()
    for case in range(CASE_COUNT):
        baseline=None
        for fill in(0,0x5a,0xa5,0xff):
            row,packet,seen=execute(pe,case,fill);again,repeated,_=execute(pe,case,fill)
            if row!=again or packet!=repeated or(baseline is not None and baseline!=packet):raise RuntimeError('unstable explosion frame')
            baseline=packet;rows.append(dict(row,fill=fill));packets.append(packet);visited.update(seen)
        if case%16==15:print('Captured',case+1,'explosion profiles',flush=True)
    packed=b''.join(packets);out.mkdir(parents=True,exist_ok=True);targets[1].write_bytes(packed)
    targets[0].write_text(json.dumps(dict(exe_sha256=HASH,scope=__doc__,cases=rows,unique_instructions=len(visited),combined_fnv1a=fnv(packed)),indent=2)+'\n',encoding='utf-8')
    print(len(rows),'repeated explosion cases;',len(visited),'instructions; FNV',fnv(packed))

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--exe',type=Path,required=True);p.add_argument('--out',type=Path,required=True);a=p.parse_args();run(a.exe,a.out)
