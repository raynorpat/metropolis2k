"""Original surface tile prefixes through wall/top culling, before terrain drawing.

Only the wall raster leaf is adapted to an ordered numeric request. No terrain,
building, XTXT dispatcher or phase23 execution is claimed by this boundary.
"""
import argparse
import hashlib
import json
from pathlib import Path
import struct
import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE, UC_HOOK_MEM_WRITE, UC_HOOK_MEM_READ
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EBP, UC_X86_REG_EIP, UC_X86_REG_ESP
from probe_win32_dispatch import HASH, put, resolve, u32
from probe_win32_census_history import fnv

ROOTS=(0x431ec7,0x431120,0x4303b7)
BODY=(0x43205d,0x4312bd,0x430554)
RETURN=(0x4326df,0x431af8,0x430d53)
STACK,STOP=0x2008000,0x200f000
BASES=(0x3000000,0x3010000,0x3020000,0x3030000,0x3040000)
FILLS=(0,0x5a,0xa5,0xff)


def fixture(case):
    # x,y,sx,sy,altm,terrain,building,flags,wall height,top,bottom.
    rows=[(3,4,12,80,0x106,15,0,0,9,-100,200),
        (3,4,12,80,0x106,16,0,0,9,-100,200),
        (127,4,12,80,0x106,16,0,4,9,-100,200),
        (4,127,12,80,0x106,16,112,4,9,-100,200),
        (127,127,32767,-32768,0xffff,15,255,4,65535,-32768,32767),
        (127,127,-32768,32767,0x3ff,16,111,4,65535,-32768,32767),
        (127,4,0,0,0,0,0,4,65535,0,0),
        (127,4,0,-32768,1,0,112,0,1,32767,-32768),
        (4,127,0,32767,0x3e0,16,112,4,0,-32768,32767),
        (127,4,0,0,0x21,15,112,4,0,0,0),
        (127,4,0,0,0x1f,16,112,4,0,-1000,1000),
        (127,4,0,0,0x3e0,16,112,0,0,-1000,1000)]
    if case<12:return rows[case]
    if case==30:return (127,4,0,100,4,15,112,0,0,94,100)
    if case==31:return (4,127,0,100,4,15,112,0,0,80,98)
    # Top equality and +/-1; small/medium/large, building threshold111/112.
    c=case-12;z=c//6;mode=c%6;sy=100;alt=5;top=sy-alt*(3<<z)+(mode%3)-1
    return (3,4,0,sy,alt,15,111+mode//3,0,0,top,top)


def execute(image,zoom,case,fill):
    cpu=Uc(UC_ARCH_X86,UC_MODE_32);cpu.mem_map(0x400000,0x200000);cpu.mem_write(0x400000,image)
    cpu.mem_map(0x2000000,0x10000);cpu.mem_write(STACK-0x1000,bytes([fill])*0x2000)
    for base in BASES:cpu.mem_map(base,0x10000)
    terrain,building,flags,altitude,metrics=BASES
    x,y,sx,sy,alt,ter,bld,bits,height,top,bottom=fixture(case);index=x*128+y
    for row in range(128):
        for table,base,stride in ((0x4b2b58,terrain,128),(0x4b50f0,building,128),(0x4b3710,flags,128),(0x4b3a10,altitude,256)):
            put(cpu,table+row*4,base+row*stride)
    for a,v,n in ((terrain+index,ter,1),(building+index,bld,1),(flags+index,bits,1),(altitude+index*2,alt,2),
        (0x4b3db8,metrics,4),(metrics+(269+zoom*500)*8+4,height,2),(0x4b090c,top,4),(0x4b0914,bottom,4)):
        put(cpu,a,v,n)
    cpu.mem_write(STACK,struct.pack('<5I',STOP,sx&0xffffffff,sy&0xffffffff,x,y));cpu.reg_write(UC_X86_REG_ESP,STACK)
    seen=bytearray(0x2000);seen[0x1000:0x1014]=b'\1'*20;walls=[];visited=set();reached=None
    read_ranges=[(table+x*4,4)for table in (0x4b2b58,0x4b50f0,0x4b3710,0x4b3a10)]
    read_ranges += [(terrain+index,1),(building+index,1),(flags+index,1),(altitude+index*2,2),
        (0x4b3db8,4),(metrics+(269+zoom*500)*8+4,2),(0x4b090c,4),(0x4b0914,4)]
    def instruction(m,a,n,d):
        nonlocal reached
        if a in (BODY[zoom],RETURN[zoom]):reached=a==BODY[zoom];m.emu_stop();return
        if a==0x401370:
            sp=m.reg_read(UC_X86_REG_ESP);sprite,px,py,flip,mode=struct.unpack('<5I',m.mem_read(sp+4,20))
            if flip or mode:raise RuntimeError('unexpected wall flags')
            walls.append((sprite&65535,px&65535,py&65535));m.reg_write(UC_X86_REG_EAX,0)
            m.reg_write(UC_X86_REG_EIP,u32(m,sp));m.reg_write(UC_X86_REG_ESP,sp+4);return
        if not ROOTS[zoom]<=a<BODY[zoom]:raise RuntimeError(f'prefix escape {a:08X}')
        visited.add((a,n))
    def written(m,access,a,n,value,d):
        if not STACK-0x1000<=a or a+n>STACK+0x1000:raise RuntimeError('prefix write outside stack')
        seen[a-STACK+0x1000:a-STACK+0x1000+n]=b'\1'*n
    def read(m,access,a,n,value,d):
        if STACK-0x1000<=a and a+n<=STACK+0x1000:
            if not all(seen[a-STACK+0x1000:a-STACK+0x1000+n]):raise RuntimeError('uninitialized stack read')
        elif not any(start<=a and a+n<=start+size for start,size in read_ranges):raise RuntimeError(f'prefix read {a:08X}/{n}')
    cpu.hook_add(UC_HOOK_CODE,instruction);cpu.hook_add(UC_HOOK_MEM_WRITE,written);cpu.hook_add(UC_HOOK_MEM_READ,read)
    cpu.emu_start(ROOTS[zoom],STOP,count=20000)
    if reached is None:raise RuntimeError('prefix did not reach exit boundary')
    base=struct.unpack('<H',cpu.mem_read(cpu.reg_read(UC_X86_REG_EBP)-4,2))[0]if reached else 0
    packet=struct.pack('<BHI',reached,base,len(walls))+b''.join(struct.pack('<3H',*w)for w in walls)
    return dict(zoom=zoom,case=case,reached_body=reached,walls=len(walls),output_fnv1a=fnv(packet)),packet,visited


def run(exe,out):
    exe,out=exe.resolve(),out.resolve();root=Path('work/m1').resolve();targets=[out/'surface-tile-prefix.json',out/'surface-tile-prefix.bin']
    if not out.is_relative_to(root)or any(not p.resolve().is_relative_to(root)for p in targets):raise ValueError('output must stay under work/m1')
    if any(p==exe or(p.exists()and p.samefile(exe))for p in targets):raise ValueError('source overwrite')
    raw=exe.read_bytes()
    if hashlib.sha256(raw).hexdigest()!=HASH:raise ValueError('unsupported PE SHA256')
    pe=pefile.PE(data=raw)
    if resolve(pe,0x401370)!=0x471b67:raise ValueError('unexpected wall raster thunk')
    image=pe.get_memory_mapped_image();rows=[];packets=[];instructions=set()
    for z in range(3):
        for case in range(32):
            baseline=None
            for fill in FILLS:
                row,packet,seen=execute(image,z,case,fill);again,repeated,_=execute(image,z,case,fill)
                if row!=again or packet!=repeated or(baseline is not None and baseline!=packet):raise RuntimeError('unstable prefix')
                baseline=packet;rows.append(dict(row,fill=fill));packets.append(packet);instructions.update(seen)
    out.mkdir(parents=True,exist_ok=True);targets[1].write_bytes(b''.join(packets))
    targets[0].write_text(json.dumps(dict(exe_sha256=HASH,scope=__doc__,fixtures=[fixture(i)for i in range(32)],
        packing='reached-body u8, base-y u16 (0 if culled), wall count u32, walls(sprite u16,x u16,y u16)',
        cases=rows,unique_instructions=len(instructions),combined_fnv1a=fnv(b''.join(packets))),indent=2)+'\n',encoding='utf-8')
    print(f'{len(rows)} repeated surface-prefix cases; {len(instructions)} instructions; FNV{fnv(b"".join(packets))}')

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--exe',type=Path,required=True);p.add_argument('--out',type=Path,required=True)
    a=p.parse_args();run(a.exe,a.out)
