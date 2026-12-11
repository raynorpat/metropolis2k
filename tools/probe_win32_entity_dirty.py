"""Execute original00443C05 entity dirty-region expansion.

Active-view lookup and invalidation are adapters. UnionRect calls host USER32.
No graphics, model, RNG or metadata mutation is replaced by a host algorithm.
"""
import argparse,ctypes,hashlib,json,struct
from ctypes import wintypes
from pathlib import Path
import pefile
from unicorn import UC_HOOK_CODE,UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX,UC_X86_REG_ECX,UC_X86_REG_ESP,UC_X86_REG_EIP
from probe_win32_census_history import machine,fnv,words
from probe_win32_dispatch import HASH,put,u32,resolve
from probe_win32_terrain import interval
START,END,STACK,VIEW,UNION,THINGS,ALTM,FLAGS=0x443c05,0x200f000,0x2009000,0x2002000,0x200f100,0x3000000,0x3010000,0x3020000
CASE_COUNT=544
USER=ctypes.WinDLL('user32',use_last_error=True)
USER.UnionRect.argtypes=[ctypes.POINTER(wintypes.RECT)]*3;USER.UnionRect.restype=wintypes.BOOL

def fixture(case):
    kind,zv=divmod(case,32);zoom,v=divmod(zv,8)
    xs=(0,127,3,119,128,255,64,1);ys=(0,127,119,3,5,128,1,64)
    record=bytes((kind,7,11,xs[v],ys[v],(v*37)&255,31,41,51,61,71,81))
    minimum=[0]*17;minimum[kind]=zoom+1 if v==3 else -32768 if v==4 else -1 if v==5 else 0
    return dict(kind=kind,zoom=zoom,x=xs[v],y=ys[v],slot=case%40,record=record,minimum=minimum,
        upper=[(i*13+v*17)&255 for i in range(17)],lower=[(i*19+v*23)&255 for i in range(17)],half=[(i*29+v*31)&255 for i in range(17)],
        origin=((0,0),(32760,-32760),(-32768,32767),(0,0),(0,0),(0,0),(17,-23),(32000,32000))[v],
        clip=((-100000,-100000,100000,100000),(32000,-33000,33000,33000),(-33000,-33000,33000,33000),(-10,-10,10,10),(0,0,0,0),(0,0,1,1),(-1,-1,1,1),(-2147483648,-2147483648,2147483647,2147483647))[v],
        automatic=(0,1,0x80000000,0xffffffff)[v%4],altm=(v*0x1234+kind*0x321)&65535,flags=(0,4,255,2)[v%4],
        dirty=((11,22,33,44),(0,-1000,0,0),(100,100,10,10),(-2147483648,-2147483648,2147483647,2147483647))[v%4],
        bounds=((1000,1000,0,0),(0,0,65535,65535),(32768,32767,65535,1),(200,100,100,200))[v%4])

def input_packet(f):
    return struct.pack('<Ih2h4iIHB',f['slot'],f['zoom'],*f['origin'],*f['clip'],f['automatic'],f['altm'],f['flags'])+f['record']+struct.pack('<17h',*f['minimum'])+bytes(f['upper']+f['lower']+f['half'])+struct.pack('<4i4H',*f['dirty'],*f['bounds'])

def execute(pe,case,fill,iterations=1):
    f=fixture(case);cpu=machine(pe)
    for base in(THINGS,ALTM,FLAGS):cpu.mem_map(base,0x10000)
    cpu.mem_write(STACK-0x1000,bytes([fill])*0x1000);cpu.mem_write(THINGS+f['slot']*12,f['record'])
    cpu.mem_write(0x4b3a10,words([ALTM+i*256 for i in range(128)]));cpu.mem_write(0x4b3710,words([FLAGS+i*128 for i in range(128)]))
    if f['x']<128 and f['y']<128:
        put(cpu,ALTM+(f['x']*128+f['y'])*2,f['altm'],2);put(cpu,FLAGS+f['x']*128+f['y'],f['flags'],1)
    for a,v,n in((0x4b3034,THINGS,4),(VIEW+0x140,f['zoom'],2),(VIEW+0x142,f['automatic'],4),(0x4b3918,f['origin'][0],2),(0x4b391c,f['origin'][1],2)):
        put(cpu,a,v,n)
    imports={i.name.decode():i.address for e in pe.DIRECTORY_ENTRY_IMPORT for i in e.imports if i.name};put(cpu,imports['UnionRect'],UNION)
    cpu.mem_write(VIEW+0x130,struct.pack('<4i',*f['clip']));cpu.mem_write(0x4b3948,struct.pack('<4i',*f['dirty']))
    for a,v in zip((0x4b3a00,0x4b3c24,0x4b2de4,0x4b3420),f['bounds']):put(cpu,a,v,2)
    cpu.mem_write(0x4cff38,struct.pack('<17h',*f['minimum']));cpu.mem_write(0x4d00a0,bytes(f['upper']));cpu.mem_write(0x4d00b8,bytes(f['lower']));cpu.mem_write(0x4d00d0,bytes(f['half']))
    put(cpu,STACK,END);put(cpu,STACK+4,f['slot']);cpu.reg_write(UC_X86_REG_ESP,STACK)
    allowed=interval(pe,START,0x443f8c);visited=set();invalidations=0
    def rect(a):return struct.unpack('<4i',cpu.mem_read(a,16))
    def instruction(m,a,size,data):
        nonlocal invalidations
        if 0x401000<=a<0x403000:
            if resolve(pe,a)not in(0x477937,0x40af21):raise RuntimeError('unexpected entity dirty thunk')
            visited.add(a);return
        if a in(0x477937,0x40af21,UNION):
            sp=m.reg_read(UC_X86_REG_ESP);ret=u32(m,sp);adjust=0;result=0
            if a==0x477937:result=VIEW
            elif a==0x40af21:
                if m.reg_read(UC_X86_REG_ECX)!=VIEW or u32(m,sp+4)or u32(m,sp+8):raise RuntimeError('unexpected entity dirty invalidate')
                invalidations+=1;adjust=8
            else:
                dst,left,right=(u32(m,sp+i)for i in(4,8,12));ra=wintypes.RECT(*rect(left));rb=wintypes.RECT(*rect(right));out=wintypes.RECT()
                result=int(USER.UnionRect(ctypes.byref(out),ctypes.byref(ra),ctypes.byref(rb)));m.mem_write(dst,struct.pack('<4i',out.left,out.top,out.right,out.bottom));adjust=12
            m.reg_write(UC_X86_REG_EAX,result);m.reg_write(UC_X86_REG_ESP,sp+4+adjust);m.reg_write(UC_X86_REG_EIP,ret);return
        if a not in allowed:raise RuntimeError(f'entity dirty escape {a:08X}')
        visited.add(a)
    def written(m,access,address,size,value,data):
        if not((STACK-0x1000<=address and address+size<=STACK)or(0x4b3948<=address and address+size<=0x4b3958)or(address in(0x4b3a00,0x4b3c24,0x4b2de4,0x4b3420)and size==2)):
            raise RuntimeError(f'entity dirty write {address:08X}/{size}')
    cpu.hook_add(UC_HOOK_CODE,instruction);cpu.hook_add(UC_HOOK_MEM_WRITE,written)
    for _ in range(iterations):
        cpu.reg_write(UC_X86_REG_ESP,STACK);cpu.emu_start(START,END,count=10000)
        if cpu.reg_read(UC_X86_REG_EIP)!=END or cpu.reg_read(UC_X86_REG_ESP)!=STACK+4:raise RuntimeError('incomplete entity dirty frame')
    output=bytes(cpu.mem_read(0x4b3948,16))+b''.join(bytes(cpu.mem_read(a,2))for a in(0x4b3a00,0x4b3c24,0x4b2de4,0x4b3420))+struct.pack('<I',invalidations)
    return dict(case=case,input_fnv1a=fnv(input_packet(f)),output_fnv1a=fnv(output)),output,visited

def run(exe,out):
    exe,out=exe.resolve(),out.resolve();root=Path('work/m1').resolve();targets=[out/'entity-dirty.json',out/'entity-dirty.bin']
    if not out.is_relative_to(root)or any(not p.resolve().is_relative_to(root)or p.is_symlink()or(p.exists()and p.stat().st_nlink!=1)for p in targets):raise ValueError('unaliased outputs must stay under work/m1')
    if any(p==exe or(p.exists()and p.samefile(exe))for p in targets):raise ValueError('source overwrite')
    raw=exe.read_bytes()
    if hashlib.sha256(raw).hexdigest()!=HASH:raise ValueError('unsupported executable SHA256')
    pe=pefile.PE(data=raw);rows=[];packets=[];visited=set()
    for case in range(CASE_COUNT):
        baseline=None
        for fill in(0,90,165,255):
            row,packet,seen=execute(pe,case,fill);again,repeated,_=execute(pe,case,fill)
            if row!=again or packet!=repeated or(baseline is not None and baseline!=packet):raise RuntimeError('unstable entity dirty')
            baseline=packet;rows.append(dict(row,fill=fill));packets.append(packet);visited.update(seen)
        if case%32==31:print('Captured',case+1,'entity dirty profiles',flush=True)
    packed=b''.join(packets);out.mkdir(parents=True,exist_ok=True);targets[1].write_bytes(packed)
    targets[0].write_text(json.dumps(dict(exe_sha256=HASH,scope=__doc__,cases=rows,unique_instructions=len(visited),combined_fnv1a=fnv(packed)),indent=2)+'\n',encoding='utf-8')
    print(len(rows),'repeated entity dirty cases;',len(visited),'instructions; FNV',fnv(packed))
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--exe',type=Path,required=True);p.add_argument('--out',type=Path,required=True);a=p.parse_args();run(a.exe,a.out)
