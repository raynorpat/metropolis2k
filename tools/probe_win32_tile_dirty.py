"""Execute original0042E439 tile dirty walk with actual00443C05 entity composition.

Active-view lookup and invalidation are adapters; UnionRect calls host USER32.
Synthetic terrain/corner/entity rules and sprite metrics are explicit inputs.
No tile, metadata or RNG mutation is replaced by a host algorithm.
The optional execute(active_alias=True) control uses native004B3818 storage;
the default CLI corpus uses an independent view. Live alias initialization is
not established by this structural control.
"""
import argparse,hashlib,json,struct
from pathlib import Path
import pefile
from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE,UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX,UC_X86_REG_ECX,UC_X86_REG_ESP,UC_X86_REG_EIP
from probe_win32_entity_dirty import USER
from ctypes import wintypes
import ctypes
from probe_win32_census_history import fnv,words
from probe_win32_dispatch import HASH,put,u32,resolve
from probe_win32_terrain import interval
START,END,STACK,VIEW,UNION=0x42e439,0x200f000,0x2009000,0x2002000,0x200f100
ALTM,TERRAIN,BUILD,ZONE,UNDER,TEXT,FLAGS,THINGS,METRICS=(0x3000000+i*0x10000 for i in range(9))
CASE_COUNT=1600

def fixture(case):
    base=case%1536;zoom=base//512;underground=base//256%2;building=base%256;v=building%16
    x=(0,127,3,119,1,64,15,42)[v%8];y=(0,127,119,3,64,1,42,15)[v%8]
    if case>=1536:
        j=case-1536;edge=(-32768,-1,0,1,126,127,128,32767);x,y=edge[j%8],edge[j//8]
    raw=(0,1,0x80000000,0xffffffff);marker=(0,1,50,51,200,201,202,240,0,1,50,51,200,201,202,240)[v]
    kind=(building//16+zoom+underground)%17;slot=marker-201 if marker>200 else 0
    minimum=[0]*17;minimum[kind]=zoom+1 if v==7 else 0
    return dict(x=x,y=y,zoom=zoom,underground=raw[1+v%3]if underground else 0,building=building,
        origin=((0,0),(32760,-32760),(-32768,32767),(32000,32000))[v%4],
        clip=(-100000,-100000,100000,100000)if marker>200 or v%4 in(0,2)else(-1,-1,1,1)if v%4==1 else(-2147483648,-2147483648,2147483647,2147483647),
        automatic=raw[v%4],labels=raw[v%4],rotation=(building//16)%4,
        altitude=((v*3)&31)|(((v*7+3)&31)<<5)|((0 if v%4==0 else(v*11)&31)<<10),
        terrain=(0,15,16,69,71,33,48,64,32,46,49,62,14,1,70,69)[v],zone=(0,0x10,0xf0,0xff)[v%4],pipe=(0,1,69,255)[v%4],marker=marker,flags=(0,4,255,2)[v%4],
        record=bytes((kind,7,11,x&255,y&255,(v*37)&255,31,41,51,61,71,81)),slot=slot,minimum=minimum,
        upper=[(i*13+v*17)&255 for i in range(17)],lower=[(i*19+v*23)&255 for i in range(17)],half=[(i*29+v*31)&255 for i in range(17)],
        surface=[(i*7+case%13)%300 for i in range(72)],under=[(i*11+case%17)%300 for i in range(72)],corners=[0x10,0x20,0x40,0x80],
        heights=[(i*997+case*31)&65535 for i in range(1500)],widths=[(i*991+case*17)&65535 for i in range(1500)],
        dirty=((11,22,33,44),(0,-1000,0,0),(100,100,10,10),(-2147483648,-2147483648,2147483647,2147483647))[v%4],
        bounds=((1000,1000,0,0),(0,0,65535,65535),(32768,32767,65535,1),(200,100,100,200))[v%4])

def input_packet(f):
    output=struct.pack('<5h4i3IH',f['x'],f['y'],f['zoom'],*f['origin'],*f['clip'],f['automatic'],f['underground'],f['labels'],f['rotation'])
    output+=struct.pack('<H6B',f['altitude'],f['terrain'],f['building'],f['zone'],f['pipe'],f['marker'],f['flags'])+f['record']
    output+=struct.pack('<17h',*f['minimum'])+bytes(f['upper']+f['lower']+f['half'])
    output+=struct.pack('<144h4H',*(f['surface']+f['under']),*f['corners'])
    output+=b''.join(struct.pack('<2H',h,w)for h,w in zip(f['heights'],f['widths']))
    return output+struct.pack('<4i4H',*f['dirty'],*f['bounds'])

def context(pe):
    imports={i.name.decode():i.address for e in pe.DIRECTORY_ENTRY_IMPORT for i in e.imports if i.name}
    return dict(image=pe.get_memory_mapped_image(),union=imports['UnionRect'],allowed=interval(pe,START,0x42e860)|interval(pe,0x443c05,0x443f8c))

def execute(pe,case,fill,cache=None,active_alias=False):
    f=fixture(case);cache=context(pe)if cache is None else cache;cpu=Uc(UC_ARCH_X86,UC_MODE_32)
    view=0x4b3818 if active_alias else VIEW
    cpu.mem_map(0x400000,0x200000);cpu.mem_write(0x400000,cache['image']);cpu.mem_map(0x2000000,0x10000)
    for base in(ALTM,TERRAIN,BUILD,ZONE,UNDER,TEXT,FLAGS,THINGS,METRICS):cpu.mem_map(base,0x10000)
    cpu.mem_write(STACK-0x1000,bytes([fill])*0x1000)
    for pointers,base,stride in((0x4b3a10,ALTM,256),(0x4b2b58,TERRAIN,128),(0x4b50f0,BUILD,128),(0x4b2df0,ZONE,128),(0x4b3dd0,UNDER,128),(0x4b3200,TEXT,128),(0x4b3710,FLAGS,128)):
        cpu.mem_write(pointers,words([base+i*stride for i in range(128)]))
    if 0<=f['x']<128 and 0<=f['y']<128:
        index=f['x']*128+f['y'];put(cpu,ALTM+index*2,f['altitude'],2)
        for base,key in((TERRAIN,'terrain'),(BUILD,'building'),(ZONE,'zone'),(UNDER,'pipe'),(TEXT,'marker'),(FLAGS,'flags')):put(cpu,base+index,f[key],1)
    cpu.mem_write(THINGS+f['slot']*12,f['record'])
    for a,v,n in((0x4b3034,THINGS,4),(0x4b3db8,METRICS,4),(view+0x140,f['zoom'],2),(view+0x142,f['automatic'],4),(0x4b3918,f['origin'][0],2),(0x4b391c,f['origin'][1],2),(0x4d1cd8,f['underground'],4),(0x4d1ce4,f['labels'],4),(0x4b202c,f['rotation'],2),(cache['union'],UNION,4)):put(cpu,a,v,n)
    cpu.mem_write(view+0x130,struct.pack('<4i',*f['clip']));cpu.mem_write(0x4b3948,struct.pack('<4i',*f['dirty']))
    for a,v in zip((0x4b3a00,0x4b3c24,0x4b2de4,0x4b3420),f['bounds']):put(cpu,a,v,2)
    cpu.mem_write(0x4cff38,struct.pack('<17h',*f['minimum']));cpu.mem_write(0x4d00a0,bytes(f['upper']));cpu.mem_write(0x4d00b8,bytes(f['lower']));cpu.mem_write(0x4d00d0,bytes(f['half']))
    cpu.mem_write(0x4cf4b0,struct.pack('<72h',*f['surface']));cpu.mem_write(0x4cf540,struct.pack('<72h',*f['under']));cpu.mem_write(0x4c3f00,struct.pack('<4H',*f['corners']))
    for i,(h,w)in enumerate(zip(f['heights'],f['widths'])):cpu.mem_write(METRICS+i*8+4,struct.pack('<2H',h,w))
    put(cpu,STACK,END);put(cpu,STACK+4,f['x'],2);put(cpu,STACK+8,f['y'],2);cpu.reg_write(UC_X86_REG_ESP,STACK)
    visited=set();invalidations=0
    def rect(a):return struct.unpack('<4i',cpu.mem_read(a,16))
    def instruction(m,a,size,data):
        nonlocal invalidations
        if 0x401000<=a<0x403000:
            if resolve(pe,a)not in(0x477937,0x40af21,0x443c05):raise RuntimeError('unexpected tile dirty thunk')
            visited.add(a);return
        if a in(0x477937,0x40af21,UNION):
            sp=m.reg_read(UC_X86_REG_ESP);ret=u32(m,sp);adjust=0;result=0
            if a==0x477937:result=view
            elif a==0x40af21:
                if m.reg_read(UC_X86_REG_ECX)!=view or u32(m,sp+4)or u32(m,sp+8):raise RuntimeError('unexpected tile dirty invalidate')
                invalidations+=1;adjust=8
            else:
                dst,left,right=(u32(m,sp+i)for i in(4,8,12));ra=wintypes.RECT(*rect(left));rb=wintypes.RECT(*rect(right));out=wintypes.RECT()
                result=int(USER.UnionRect(ctypes.byref(out),ctypes.byref(ra),ctypes.byref(rb)));m.mem_write(dst,struct.pack('<4i',out.left,out.top,out.right,out.bottom));adjust=12
            m.reg_write(UC_X86_REG_EAX,result);m.reg_write(UC_X86_REG_ESP,sp+4+adjust);m.reg_write(UC_X86_REG_EIP,ret);return
        if a not in cache['allowed']:raise RuntimeError(f'tile dirty escape {a:08X}')
        visited.add(a)
    def written(m,access,address,size,value,data):
        if not((STACK-0x1000<=address and address+size<=STACK)or(0x4b3948<=address and address+size<=0x4b3958)or(address in(0x4b3a00,0x4b3c24,0x4b2de4,0x4b3420)and size==2)):
            raise RuntimeError(f'tile dirty write {address:08X}/{size}')
    cpu.hook_add(UC_HOOK_CODE,instruction);cpu.hook_add(UC_HOOK_MEM_WRITE,written);cpu.emu_start(START,END,count=10000)
    if cpu.reg_read(UC_X86_REG_EIP)!=END or cpu.reg_read(UC_X86_REG_ESP)!=STACK+4:raise RuntimeError('incomplete tile dirty frame')
    output=bytes(cpu.mem_read(0x4b3948,16))+b''.join(bytes(cpu.mem_read(a,2))for a in(0x4b3a00,0x4b3c24,0x4b2de4,0x4b3420))+struct.pack('<I',invalidations)
    return dict(case=case,input_fnv1a=fnv(input_packet(f)),output_fnv1a=fnv(output)),output,visited

def run(exe,out):
    exe,out=exe.resolve(),out.resolve();root=Path('work/m1').resolve();targets=[out/'tile-dirty.json',out/'tile-dirty.bin']
    if not out.is_relative_to(root)or any(not p.resolve().is_relative_to(root)or p.is_symlink()or(p.exists()and p.stat().st_nlink!=1)for p in targets):raise ValueError('unaliased outputs must stay under work/m1')
    if any(p==exe or(p.exists()and p.samefile(exe))for p in targets):raise ValueError('source overwrite')
    raw=exe.read_bytes()
    if hashlib.sha256(raw).hexdigest()!=HASH:raise ValueError('unsupported executable SHA256')
    pe=pefile.PE(data=raw);cache=context(pe);rows=[];packets=[];visited=set()
    for case in range(CASE_COUNT):
        baseline=None
        for fill in(0,90,165,255):
            row,packet,seen=execute(pe,case,fill,cache);again,repeated,_=execute(pe,case,fill,cache)
            if row!=again or packet!=repeated or(baseline is not None and baseline!=packet):raise RuntimeError('unstable tile dirty')
            baseline=packet;rows.append(dict(row,fill=fill));packets.append(packet);visited.update(seen)
        if case%64==63:print('Captured',case+1,'tile dirty profiles',flush=True)
    packed=b''.join(packets);out.mkdir(parents=True,exist_ok=True);targets[1].write_bytes(packed)
    targets[0].write_text(json.dumps(dict(exe_sha256=HASH,scope=__doc__,cases=rows,unique_instructions=len(visited),combined_fnv1a=fnv(packed)),indent=2)+'\n',encoding='utf-8')
    print(len(rows),'repeated tile dirty cases;',len(visited),'instructions; FNV',fnv(packed))
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--exe',type=Path,required=True);p.add_argument('--out',type=Path,required=True);a=p.parse_args();run(a.exe,a.out)
