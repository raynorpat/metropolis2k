"""Execute complete00435840 XUND writer and raw16 support-count mutation.

No callees or host numeric adapters. Valid coordinates only; the original has
no coordinate guard. Replacement classification uses the full signed word,
while storage narrows to a byte. Zone7 bypasses both count updates.
"""
import argparse,hashlib,json,struct
from pathlib import Path
import pefile
from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE,UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_ESP,UC_X86_REG_EIP
from probe_win32_census_history import fnv,words
from probe_win32_dispatch import HASH,put
from probe_win32_terrain import interval
START,END,STACK,UNDER,ZONE=0x435840,0x200f000,0x2009000,0x3000000,0x3010000
CASE_COUNT=1088
SPECIAL=(-32768,-32767,-257,-256,-255,-1,0,1,15,16,30,31,32,33,34,35,36,255,256,257,271,272,287,288,289,290,291,32735,32736,32765,32766,32767)
def fixture(case):
    if case<1024:
        variant,old=divmod(case,256);replacement=old if variant%2==0 else old-256;zone=0xa7 if variant>=2 else 0xf6;count=65535 if old%2==0 else 0
    else:
        j=case-1024;old=(0,1,15,16,31,32,33,34,35,255)[j%10];replacement=SPECIAL[j%32];zone=0xf7 if j//32 else 0xa0;count=(0,65535,32768,7)[j%4]
    x,y=((0,0),(127,127),(17,29),(42,15))[case%4]
    return dict(x=x,y=y,old=old,replacement=replacement,zone=zone,count=count)
def input_packet(f):return struct.pack('<3hBBH',f['x'],f['y'],f['replacement'],f['old'],f['zone'],f['count'])
def context(pe):return dict(image=pe.get_memory_mapped_image(),allowed=interval(pe,START,0x4358da))
def execute(pe,case,fill,cache=None):
    f=fixture(case);cache=context(pe)if cache is None else cache;cpu=Uc(UC_ARCH_X86,UC_MODE_32)
    cpu.mem_map(0x400000,0x200000);cpu.mem_write(0x400000,cache['image']);cpu.mem_map(0x2000000,0x10000)
    cpu.mem_map(UNDER,0x10000);cpu.mem_map(ZONE,0x10000);cpu.mem_write(STACK-0x1000,bytes([fill])*0x1000)
    cpu.mem_write(0x4b3dd0,words([UNDER+i*128 for i in range(128)]));cpu.mem_write(0x4b2df0,words([ZONE+i*128 for i in range(128)]))
    index=f['x']*128+f['y'];put(cpu,UNDER+index,f['old'],1);put(cpu,ZONE+index,f['zone'],1);put(cpu,0x4b301c,f['count'],2)
    put(cpu,STACK,END);put(cpu,STACK+4,f['x']);put(cpu,STACK+8,f['y']);put(cpu,STACK+12,f['replacement'],2);cpu.reg_write(UC_X86_REG_ESP,STACK)
    seen=set()
    def instruction(m,a,size,data):
        if a not in cache['allowed']:raise RuntimeError(f'underground writer escape {a:08X}')
        seen.add(a)
    def written(m,access,address,size,value,data):
        if not((STACK-0x1000<=address and address+size<=STACK)or(address==UNDER+index and size==1)or(address==0x4b301c and size==2)):
            raise RuntimeError(f'underground writer write {address:08X}/{size}')
    cpu.hook_add(UC_HOOK_CODE,instruction);cpu.hook_add(UC_HOOK_MEM_WRITE,written);cpu.emu_start(START,END,count=1000)
    if cpu.reg_read(UC_X86_REG_EIP)!=END or cpu.reg_read(UC_X86_REG_ESP)!=STACK+4:raise RuntimeError('incomplete underground writer frame')
    output=bytes(cpu.mem_read(UNDER+index,1))+bytes(cpu.mem_read(0x4b301c,2))
    return dict(case=case,input_fnv1a=fnv(input_packet(f)),output_fnv1a=fnv(output)),output,seen
def run(exe,out):
    exe,out=exe.resolve(),out.resolve();root=Path('work/m1').resolve();targets=[out/'underground-writer.json',out/'underground-writer.bin']
    if not out.is_relative_to(root)or any(not p.resolve().is_relative_to(root)or p.is_symlink()or(p.exists()and p.stat().st_nlink!=1)for p in targets):raise ValueError('unaliased outputs must stay under work/m1')
    if any(p==exe or(p.exists()and p.samefile(exe))for p in targets):raise ValueError('source overwrite')
    raw=exe.read_bytes()
    if hashlib.sha256(raw).hexdigest()!=HASH:raise ValueError('unsupported executable SHA256')
    pe=pefile.PE(data=raw);cache=context(pe);rows=[];packets=[];seen=set()
    for case in range(CASE_COUNT):
        baseline=None
        for fill in(0,90,165,255):
            row,packet,visited=execute(pe,case,fill,cache);again,repeated,_=execute(pe,case,fill,cache)
            if row!=again or packet!=repeated or(baseline is not None and baseline!=packet):raise RuntimeError('unstable underground writer')
            baseline=packet;rows.append(dict(row,fill=fill));packets.append(packet);seen.update(visited)
        if case%128==127:print('Captured',case+1,'underground writer profiles',flush=True)
    packed=b''.join(packets);out.mkdir(parents=True,exist_ok=True);targets[1].write_bytes(packed)
    targets[0].write_text(json.dumps(dict(exe_sha256=HASH,scope=__doc__,cases=rows,unique_instructions=len(seen),combined_fnv1a=fnv(packed)),indent=2)+'\n',encoding='utf-8')
    print(len(rows),'repeated underground writer cases;',len(seen),'instructions; FNV',fnv(packed))
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--exe',type=Path,required=True);p.add_argument('--out',type=Path,required=True);a=p.parse_args();run(a.exe,a.out)
