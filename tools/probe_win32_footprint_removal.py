"""Execute0044B2FE..0044B4AA footprint mutation loop with actual tile/metadata helpers.

The enclosing animation, special-building prefix, terrain-connection callbacks,
dirty-region walks and numeric redraw are outside this contiguous block.
"""
import argparse
import hashlib
import json
from pathlib import Path
import struct
import pefile
from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX,UC_X86_REG_EBP,UC_X86_REG_EIP,UC_X86_REG_ESP
from probe_win32_dispatch import HASH,put,u32,resolve
from probe_win32_census_history import words,fnv
from probe_win32_terrain import setup,interval,WRITE,WRITE_END,BUILD,FLAGS,ZONES,COUNTS,SECTORS
from probe_win32_power import function_instructions

START,END,FRAME,TLS=0x44b2fe,0x44b4aa,0x2009000,0x2001000
TEXT,TERRAIN,MICRO,ENTITIES,LABELS=(0x3050000+i*0x10000 for i in range(5))
CASE_COUNT=592


def fixture(case):
    x,y,size,root=17,29,1,0xc9
    if case>=256:root=(case-256)&255
    if 512<=case<528:size=(case-512)%5
    if case>=528:
        edge=(-32768,-1,0,1,126,127,128,32767);j=case-528;x,y,size=edge[j%8],edge[j//8],4
    build=bytearray((i*13+case)&255 for i in range(16384))
    flags=bytearray([0xff]*16384);zones=bytearray([0xa7 if case&1 else 0xf1]*16384)
    text=bytearray(16384);terrain=bytearray(16384)
    for dx in range(size):
        for dy in range(size):
            tx,ty=x+dx,y-dy
            if not(0<=tx<128 and 0<=ty<128):continue
            index=tx*128+ty
            text[index]=case if case<256 else 250 if case<512 else(case+dx*17+dy*31)&255
            terrain[index]=0 if (case+dx+dy)%3 else 1
    return dict(x=x,y=y,size=size,root=root,seed=case+1,connections=0 if case&1 else 65535,
        marked=65535 if case&1 else 0,build=build,flags=flags,zones=zones,text=text,terrain=terrain)


def execute(pe,case,fill):
    f=fixture(case);cpu=setup(pe,f['build'],f['flags'],f['zones'])
    for address,size in ((TEXT,0x4000),(TERRAIN,0x4000),(MICRO,0x1000),(ENTITIES,0x1000),(LABELS,0x2000)):cpu.mem_map(address,size)
    cpu.mem_write(TEXT,bytes(f['text']));cpu.mem_write(TERRAIN,bytes(f['terrain']))
    cpu.mem_write(MICRO,b'\xa5'*1200);cpu.mem_write(ENTITIES,b'\x5a'*480)
    labels=bytes((i*17+3)&255 for i in range(6400));cpu.mem_write(LABELS,labels)
    for pointers,base in ((0x4b3200,TEXT),(0x4b2b58,TERRAIN)):cpu.mem_write(pointers,words([base+i*128 for i in range(128)]))
    for address,value,size in ((0x4b3fec,MICRO,4),(0x4b3034,ENTITIES,4),(0x4b2d98,LABELS,4),
        (0x4b2ff0,f['connections'],2),(0x4b50d8,f['marked'],2),(TLS+20,f['seed'],4)):put(cpu,address,value,size)
    cpu.mem_write(FRAME-0x2000,bytes([fill])*0x2000);cpu.reg_write(UC_X86_REG_EBP,FRAME);cpu.reg_write(UC_X86_REG_ESP,FRAME-0x80)
    for offset,key in ((-8,'x'),(-6,'y'),(-20,'size'),(-16,'root')):put(cpu,FRAME+offset,f[key],2)
    allowed=interval(pe,START,END)|interval(pe,WRITE,WRITE_END)|interval(pe,0x43f7a7,0x43f814)|function_instructions(pe,0x479d15)
    for thunk,target in ((0x40175d,WRITE),(0x401e74,0x43f7a7)):
        if resolve(pe,thunk)!=target:raise ValueError('unexpected removal helper binding')
        allowed.add(thunk)
    visited=set();draws=0;tiles=0
    def instruction(m,address,size,data):
        nonlocal draws,tiles
        if address==0x47f4ab:
            sp=m.reg_read(UC_X86_REG_ESP);ret=u32(m,sp)
            if ret!=0x479d1a:raise RuntimeError('unexpected TLS caller')
            m.reg_write(UC_X86_REG_EAX,TLS);m.reg_write(UC_X86_REG_ESP,sp+4);m.reg_write(UC_X86_REG_EIP,ret);return
        if address not in allowed:raise RuntimeError(f'footprint removal escape {address:08X}')
        visited.add(address)
        if address==0x479d15:draws+=1
        if address==WRITE:tiles+=1
    regions=((BUILD,16384),(FLAGS,16384),(ZONES,16384),(TEXT,16384),(COUNTS,512),(SECTORS,32),(MICRO,1200),(ENTITIES,480),(LABELS,6400))
    def written(m,access,address,size,value,data):
        if not((FRAME-0x2000<=address and address+size<=FRAME)or
               any(base<=address and address+size<=base+length for base,length in regions)or
               (address in (0x4b2ff0,0x4b50d8)and size==2)or(address==TLS+20 and size==4)):
            raise RuntimeError(f'footprint removal write {address:08X}/{size}')
    cpu.hook_add(UC_HOOK_CODE,instruction);cpu.hook_add(UC_HOOK_MEM_WRITE,written)
    inputs=struct.pack('<4hI2H',f['x'],f['y'],f['size'],f['root'],f['seed'],f['connections'],f['marked'])
    inputs+=b''.join(bytes(cpu.mem_read(a,n))for a,n in regions)+bytes(f['terrain'])
    cpu.emu_start(START,END,count=100000)
    if cpu.reg_read(UC_X86_REG_EIP)!=END or cpu.reg_read(UC_X86_REG_ESP)!=FRAME-0x80:raise RuntimeError('incomplete footprint loop')
    output=b''.join(bytes(cpu.mem_read(a,n))for a,n in regions)
    output+=words([u32(cpu,TLS+20),draws,tiles])+bytes(cpu.mem_read(0x4b2ff0,2))+bytes(cpu.mem_read(0x4b50d8,2))
    return dict(case=case,input_fnv1a=fnv(inputs),output_fnv1a=fnv(output),crt_draws=draws,tiles=tiles),output,visited


def run(exe,out):
    exe,out=exe.resolve(),out.resolve();root=Path('work/m1').resolve();targets=[out/'footprint-removal.json',out/'footprint-removal.bin']
    if not out.is_relative_to(root)or any(not p.resolve().is_relative_to(root)or p.is_symlink()or(p.exists()and p.stat().st_nlink!=1)for p in targets):raise ValueError('unaliased outputs must stay under work/m1')
    if any(p==exe or(p.exists()and p.samefile(exe))for p in targets):raise ValueError('source overwrite')
    raw=exe.read_bytes()
    if hashlib.sha256(raw).hexdigest()!=HASH:raise ValueError('unsupported executable SHA256')
    pe=pefile.PE(data=raw);rows=[];packets=[];visited=set()
    for case in range(CASE_COUNT):
        baseline=None
        for fill in (0,0x5a,0xa5,0xff):
            row,packet,seen=execute(pe,case,fill);again,repeated,_=execute(pe,case,fill)
            if row!=again or packet!=repeated or(baseline is not None and baseline!=packet):raise RuntimeError('unstable footprint loop')
            baseline=packet;rows.append(dict(row,fill=fill));packets.append(packet);visited.update(seen)
        if case%32==31:print(f'Captured {case+1} footprint profiles',flush=True)
    packed=b''.join(packets);combined=fnv(packed)
    out.mkdir(parents=True,exist_ok=True);targets[1].write_bytes(packed)
    targets[0].write_text(json.dumps(dict(exe_sha256=HASH,scope=__doc__,cases=rows,unique_instructions=len(visited),combined_fnv1a=combined),indent=2)+'\n',encoding='utf-8')
    print(f'{len(rows)} repeated cases; {len(visited)} instructions; FNV {combined}')


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('--exe',type=Path,required=True);parser.add_argument('--out',type=Path,required=True)
    args=parser.parse_args();run(args.exe,args.out)
