"""Execute0043A199 terrain reconstruction with real building/underground writers.

Active-view lookup is adapted. Recursive0044A2B1 is either an observed boundary
or an explicit supplied post-child snapshot; no child-removal parity is claimed.
The normal corpus covers returns and untouched recursive entry boundaries.
"""
import argparse,hashlib,json,struct
from pathlib import Path
import pefile
from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE,UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX,UC_X86_REG_ECX,UC_X86_REG_ESP,UC_X86_REG_EIP
from probe_win32_census_history import fnv,words
from probe_win32_dispatch import HASH,put,u32,resolve
from probe_win32_terrain import interval,counters,BUILD,FLAGS,ZONES,COUNTS,SECTORS
START,STOP,STACK,VIEW=0x43a199,0x200f000,0x2009000,0x2002000
ALTM,TERRAIN,UNDER=(0x3050000+i*0x10000 for i in range(3))
CASE_COUNT=832
DX=(-1,0,1,1,1,0,-1,-1);DY=(-1,-1,-1,0,1,1,1,0)
def fixture(case):
    x,y=17,29;mask=case%256;ground=8 if case<256 else 15
    shape=list(range(256))if case<256 else[50]*256
    old=case%13;water=(0,ground+1,ground+3,-1)[case%4];mode=(0,1,0x8000,65535)[case%4]
    if 512<=case<576:
        j=case-512;edge=(-32768,-1,0,1,126,127,128,32767);x,y=edge[j%8],edge[j//8];ground=(0,30,31,15)[j%4];shape=[(0,1,14,50)[j%4]]*256;water=(-32768,-1,0,1,31,32,32767,15)[j%8];old=(0,5,12)[j%3]
    if case>=576:old=case-576;water=9;ground=8;shape=[1]*256
    altitude=ground|(((case*7)&31)<<5)|((case*0x1400)&0xfc00)
    neighbours=[((ground+1 if mask&(1<<i)and ground<31 else max(0,ground-1))|((i*0x421)&0xffe0))for i in range(8)]
    return dict(x=x,y=y,old=old,mode=mode,water=water,altitude=altitude,zone=(0xa7,0xf0,0x17,0xa6)[case%4],pipe=(0,1,16,31,35,255)[case%6],terrain=(case*13)&255,flags=(case*17)&255,count=(0,65535,32768,7)[case%4],neighbours=neighbours,dx=list(DX),dy=list(DY),bits=[1<<i for i in range(8)],shape=shape,view=VIEW)
def input_packet(f):
    return struct.pack('<2hHhBH4BHI',f['x'],f['y'],f['mode'],f['water'],f['old'],f['altitude'],f['zone'],f['pipe'],f['terrain'],f['flags'],f['count'],f['view'])+struct.pack('<8H16h',*f['neighbours'],*(f['dx']+f['dy']))+bytes(f['bits']+f['shape'])+b''.join(counters())
def context(pe):return dict(image=pe.get_memory_mapped_image(),allowed=interval(pe,START,0x43a544)|interval(pe,0x435488,0x4356c8)|interval(pe,0x435840,0x4358da))
def post_packet(post):
    return struct.pack('<BH4BHh8H',post['old'],post['altitude'],post['zone'],post['pipe'],post['terrain'],post['flags'],post['mode'],post['water'],*post['neighbours'])
def resume_fixture(case):
    f=fixture(589);f.update(mode=0,water=0)
    shape=(None,None,None,50,50,128,0,14)[case]
    f['shape']=list(range(256))if shape is None else[shape]*256
    altitude=(8,8,8,31,31,65535,0,0)[case];ground=altitude&31
    neighbours=[(ground+1 if 0xa5&(1<<i)and ground<31 else max(0,ground-1))for i in range(8)]
    post=dict(old=(5,5,5,12,0,5,6,5)[case],zone=(0,0,7,7,7,0xf6,0xa0,0xf7)[case],mode=(0,1,1,0,65535,0,1,0)[case],water=(9,9,9,-1,32767,32767,-32768,1)[case],altitude=altitude,pipe=(31,31,31,1,35,255,31,255)[case],terrain=0xde,flags=0xa0,neighbours=neighbours)
    return f,post
def execute(pe,case,fill,cache=None,post_child=None,fixture_data=None):
    f=fixture(case)if fixture_data is None else fixture_data;cache=context(pe)if cache is None else cache;cpu=Uc(UC_ARCH_X86,UC_MODE_32)
    cpu.mem_map(0x400000,0x200000);cpu.mem_write(0x400000,cache['image']);cpu.mem_map(0x2000000,0x10000)
    for base in(BUILD,FLAGS,ZONES,COUNTS,SECTORS,ALTM,TERRAIN,UNDER):cpu.mem_map(base,0x10000)
    cpu.mem_write(STACK-0x1000,bytes([fill])*0x1000)
    for pointers,base,stride in((0x4b50f0,BUILD,128),(0x4b3710,FLAGS,128),(0x4b2df0,ZONES,128),(0x4b3a10,ALTM,256),(0x4b2b58,TERRAIN,128),(0x4b3dd0,UNDER,128)):
        cpu.mem_write(pointers,words([base+i*stride for i in range(128)]))
    valid=0<=f['x']<128 and 0<=f['y']<128;index=f['x']*128+f['y']if valid else 17*128+29
    put(cpu,ALTM+index*2,f['altitude'],2)
    for base,key in((BUILD,'old'),(FLAGS,'flags'),(ZONES,'zone'),(TERRAIN,'terrain'),(UNDER,'pipe')):put(cpu,base+index,f[key],1)
    if valid:
        for dx,dy,alt in zip(f['dx'],f['dy'],f['neighbours']):
            x,y=f['x']+dx,f['y']+dy
            if 0<=x<128 and 0<=y<128:put(cpu,ALTM+(x*128+y)*2,alt,2)
    count_bytes,sector_bytes=counters();cpu.mem_write(COUNTS,count_bytes);cpu.mem_write(SECTORS,sector_bytes)
    for a,v,n in((0x4b30c8,COUNTS,4),(0x4b3534,SECTORS,4),(0x4b301c,f['count'],2),(0x4b302c,f['mode'],2),(0x4b3418,f['water'],2)):put(cpu,a,v,n)
    cpu.mem_write(0x4cf8f8,struct.pack('<8h',*f['dx']));cpu.mem_write(0x4cf910,struct.pack('<8h',*f['dy']));cpu.mem_write(0x4cf950,bytes(f['bits']));cpu.mem_write(0x4cf7e8,bytes(f['shape']))
    put(cpu,STACK,STOP);put(cpu,STACK+4,f['x'],2);put(cpu,STACK+8,f['y'],2);cpu.reg_write(UC_X86_REG_ESP,STACK)
    seen=set();boundary=False;resumed=False
    def instruction(m,a,size,data):
        nonlocal boundary,resumed
        if 0x401000<=a<0x403000:
            if resolve(pe,a)not in(0x477937,0x435488,0x435840,0x44a2b1):raise RuntimeError('unexpected terrain reconstruction thunk')
            seen.add(a);return
        if a==0x477937:
            sp=m.reg_read(UC_X86_REG_ESP);ret=u32(m,sp);m.reg_write(UC_X86_REG_EAX,f['view']);m.reg_write(UC_X86_REG_ESP,sp+4);m.reg_write(UC_X86_REG_EIP,ret);return
        if a==0x44a2b1:
            sp=m.reg_read(UC_X86_REG_ESP)
            if m.reg_read(UC_X86_REG_ECX)!=f['view']or any((u32(m,sp+offset)&65535)!=value for offset,value in((4,f['x']),(8,f['y']),(12,1))):raise RuntimeError('unexpected nested removal request')
            if post_child is None:boundary=True;m.emu_stop();return
            if resumed:raise RuntimeError('repeated terrain child boundary')
            resumed=True
            for base,key,n in((BUILD,'old',1),(FLAGS,'flags',1),(ZONES,'zone',1),(TERRAIN,'terrain',1),(UNDER,'pipe',1),(ALTM,'altitude',2)):
                if key in post_child:put(m,base+index*(2 if base==ALTM else 1),post_child[key],n)
            for a,key in((0x4b302c,'mode'),(0x4b3418,'water')):
                if key in post_child:put(m,a,post_child[key],2)
            if 'neighbours'in post_child:
                for dx,dy,alt in zip(f['dx'],f['dy'],post_child['neighbours']):
                    x,y=f['x']+dx,f['y']+dy
                    if 0<=x<128 and 0<=y<128:put(m,ALTM+(x*128+y)*2,alt,2)
            m.reg_write(UC_X86_REG_ESP,sp+16);m.reg_write(UC_X86_REG_EIP,u32(m,sp));return
        if a not in cache['allowed']:raise RuntimeError(f'terrain reconstruction escape {a:08X}')
        seen.add(a)
    def written(m,access,a,n,value,data):
        if not((STACK-0x1000<=a and a+n<=STACK)or(a==ALTM+index*2 and n==2)or(a in(BUILD+index,FLAGS+index,ZONES+index,TERRAIN+index,UNDER+index)and n==1)or(COUNTS<=a and a+n<=COUNTS+512)or(SECTORS<=a and a+n<=SECTORS+32)or(a==0x4b301c and n==2)):
            raise RuntimeError(f'terrain reconstruction write{a:08X}/{n}')
    cpu.hook_add(UC_HOOK_CODE,instruction);cpu.hook_add(UC_HOOK_MEM_WRITE,written);cpu.emu_start(START,STOP,count=10000)
    if boundary:
        if cpu.reg_read(UC_X86_REG_EIP)!=0x44a2b1:raise RuntimeError('wrong terrain boundary')
    elif cpu.reg_read(UC_X86_REG_EIP)!=STOP or cpu.reg_read(UC_X86_REG_ESP)!=STACK+4:raise RuntimeError('incomplete terrain frame')
    output=bytes((boundary,))+bytes(cpu.mem_read(ALTM+index*2,2))+b''.join(bytes(cpu.mem_read(a+index,1))for a in(BUILD,ZONES,UNDER,TERRAIN,FLAGS))+bytes(cpu.mem_read(0x4b301c,2))+bytes(cpu.mem_read(COUNTS,512))+bytes(cpu.mem_read(SECTORS,32))
    return dict(case=case,input_fnv1a=fnv(input_packet(f)+(post_packet(post_child)if post_child is not None else b'')),output_fnv1a=fnv(output),boundary=boundary),output,seen
def run(exe,out,resume=False):
    exe,out=exe.resolve(),out.resolve();root=Path('work/m1').resolve();targets=[out/'terrain-reconstruction.json',out/'terrain-reconstruction.bin']
    if not out.is_relative_to(root)or any(not p.resolve().is_relative_to(root)or p.is_symlink()or(p.exists()and p.stat().st_nlink!=1)for p in targets):raise ValueError('unaliased outputs must stay under work/m1')
    if any(p==exe or(p.exists()and p.samefile(exe))for p in targets):raise ValueError('source overwrite')
    raw=exe.read_bytes()
    if hashlib.sha256(raw).hexdigest()!=HASH:raise ValueError('unsupported executable SHA256')
    pe=pefile.PE(data=raw);cache=context(pe);rows=[];packets=[];seen=set()
    for case in range(8 if resume else CASE_COUNT):
        baseline=None
        f,post=resume_fixture(case)if resume else(None,None)
        for fill in(0,90,165,255):
            row,packet,visited=execute(pe,case,fill,cache,post,f);again,repeated,_=execute(pe,case,fill,cache,post,f)
            if row!=again or packet!=repeated or(baseline is not None and baseline!=packet):raise RuntimeError('unstable terrain reconstruction')
            baseline=packet;rows.append(dict(row,fill=fill));packets.append(packet);seen.update(visited)
        if case%64==63:print('Captured',case+1,'terrain reconstruction profiles',flush=True)
    packed=b''.join(packets);out.mkdir(parents=True,exist_ok=True);targets[1].write_bytes(packed)
    targets[0].write_text(json.dumps(dict(exe_sha256=HASH,scope=__doc__,resume=resume,cases=rows,unique_instructions=len(seen),combined_fnv1a=fnv(packed)),indent=2)+'\n',encoding='utf-8')
    print(len(rows),'repeated terrain reconstruction cases;',len(seen),'instructions; FNV',fnv(packed))
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--exe',type=Path,required=True);p.add_argument('--out',type=Path,required=True);p.add_argument('--resume',action='store_true');a=p.parse_args();run(a.exe,a.out,a.resume)
