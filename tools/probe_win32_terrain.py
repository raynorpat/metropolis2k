"""Native tile writer00435488 and phase21 tile evolution00458D84..00458EBA.

Original count bookkeeping and CRT execute. Coordinate calculations below only
place fixture inputs; original draws independently verify the selected tile.
"""
import argparse
import hashlib
import json
from pathlib import Path
import struct
import capstone
import pefile
from unicorn import UC_HOOK_CODE,UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX,UC_X86_REG_EBX,UC_X86_REG_ESI,UC_X86_REG_EDI,UC_X86_REG_EBP,UC_X86_REG_EIP,UC_X86_REG_ESP
from probe_win32_census_history import machine,words,fnv
from probe_win32_dispatch import HASH,put,u32,resolve
from probe_win32_power import function_instructions

WRITE,WRITE_END,START,END=0x435488,0x4356c8,0x458d84,0x458eba
STOP,STACK,TLS=0x200f000,0x2008000,0x2001000
BUILD,FLAGS,ZONES,COUNTS,SECTORS=(0x3000000+i*0x10000 for i in range(5))
HELPER_CASES,TERRAIN_CASES=1040,2386
SEEDS=(0,4,10,16,11,13,15,23484)
EDGES=(968,694,118,474)


def coordinates(seed):
    result=[]
    for _ in range(2):
        seed=(seed*214013+2531011)&0xffffffff;result.append(((seed>>16)&32767)&127)
    return tuple(result)


def helper_fixture(case):
    f=dict(x=17,y=29,old=5,new=6,zone=0)
    if case<256:f['old']=case
    elif case<512:f['new']=case-256
    elif case<768:f.update(old=case-512,zone=7)
    elif case<1024:f.update(new=case-768,zone=7)
    else:
        values=((17,29,5,0x1dd,7),(17,29,0xdd,-35,7),(17,29,0xdd,-1,7),(17,29,5,32767,7),(17,29,0xdd,-32768,7),
            (17,29,0xdd,0xde,0xf7),(17,29,0xde,0xdd,0x17),(17,29,0xdd,0xdd,7),(17,29,5,5,0),
            (-1,29,5,-32768,0),(128,29,5,256,0),(17,-1,5,32767,0),(17,128,5,-1,0),(-32768,32767,5,-32768,0),
            (0,0,255,0,0),(127,127,255,0xdd,7))
        f=dict(zip(('x','y','old','new','zone'),values[case-1024]))
    return f


def terrain_fixture(case):
    f=dict(seed=0,old=6,neighbour=0,source_flags=0,neighbour_flags=0,zone=0)
    if case<2048:f.update(seed=SEEDS[case%8],old=case//8)
    elif case<2304:f.update(seed=11,neighbour=case-2048)
    elif case<2368:
        j=case-2304;group=j//16;f.update(seed=EDGES[j%4],old=(6,10,11,12)[(j//4)%4])
        if group==1:f['source_flags']=4
        elif group==2:f.update(seed=11,neighbour_flags=4)
        elif group==3:f['zone']=7
    elif case<2384:
        j=case-2368;f.update(seed=23484,old=5,neighbour=(0,5,6,11,12,13,255,0)[j%8],source_flags=4 if j>=8 else 0)
    elif case==2384:f.update(seed=63056,zone=0xf7)
    else:f.update(seed=11,source_flags=128,neighbour_flags=128,zone=0x17)
    return f


def counters():
    counts=[(0x7ff0+i*257)&65535 for i in range(256)];counts[0]=0x8000;counts[5]=0x7fff;counts[6]=0xffff
    return struct.pack('<256H',*counts),struct.pack('<16H',*[(0xffff+i)&65535 for i in range(16)])


def setup(pe,building,flags,zones):
    cpu=machine(pe)
    for address in (BUILD,FLAGS,ZONES):cpu.mem_map(address,0x4000)
    for address in (COUNTS,SECTORS):cpu.mem_map(address,0x1000)
    for address,data in ((BUILD,building),(FLAGS,flags),(ZONES,zones)):cpu.mem_write(address,bytes(data))
    for pointers,base in ((0x4b50f0,BUILD),(0x4b3710,FLAGS),(0x4b2df0,ZONES)):
        cpu.mem_write(pointers,words([base+i*128 for i in range(128)]))
    count_bytes,sector_bytes=counters();cpu.mem_write(COUNTS,count_bytes);cpu.mem_write(SECTORS,sector_bytes)
    put(cpu,0x4b30c8,COUNTS);put(cpu,0x4b3534,SECTORS)
    return cpu


def interval(pe,start,end):
    decoder=capstone.Cs(capstone.CS_ARCH_X86,capstone.CS_MODE_32)
    instructions=list(decoder.disasm(pe.get_data(start-0x400000,end-start),start))
    if not instructions or instructions[-1].address+instructions[-1].size!=end:raise ValueError('tile code interval')
    return {i.address for i in instructions}


def helper(pe,case):
    f=helper_fixture(case);valid=0<=f['x']<128 and 0<=f['y']<128
    if valid and(f['zone']&15)!=7 and not 0<=f['new']<256:raise ValueError('unverified normal-zone replacement count index')
    tile=f['x']*128+f['y']if valid else 17*128+29
    building=bytearray(16384);building[tile]=f['old'];zones=bytearray(16384);zones[tile]=f['zone']
    cpu=setup(pe,building,bytearray(16384),zones)
    for offset,value in ((0,STOP),(4,f['x']),(8,f['y']),(12,f['new'])):put(cpu,STACK+offset,value)
    preserved=((UC_X86_REG_EBP,0x13572468),(UC_X86_REG_EBX,0x24681357),(UC_X86_REG_ESI,0x12344321),(UC_X86_REG_EDI,0x76543210))
    for reg,value in preserved:cpu.reg_write(reg,value)
    cpu.reg_write(UC_X86_REG_ESP,STACK);allowed=interval(pe,WRITE,WRITE_END);visited=set()
    def instruction(m,a,n,data):
        if a not in allowed:raise RuntimeError(f'tile writer escape {a:08X}')
        visited.add((a,n))
    def written(m,access,a,n,value,data):
        ranges=((STACK-0x200,STACK),(BUILD+tile,BUILD+tile+1),(COUNTS,COUNTS+512),(SECTORS,SECTORS+32))
        if not any(lo<=a and a+n<=hi for lo,hi in ranges):raise RuntimeError(f'tile writer write {a:08X}/{n}')
    cpu.hook_add(UC_HOOK_CODE,instruction);cpu.hook_add(UC_HOOK_MEM_WRITE,written)
    cpu.emu_start(WRITE,STOP,count=10000)
    if(cpu.reg_read(UC_X86_REG_EIP)!=STOP or cpu.reg_read(UC_X86_REG_ESP)!=STACK+4 or
       any(cpu.reg_read(reg)!=value for reg,value in preserved)):raise RuntimeError('tile writer return/registers')
    output=bytes(cpu.mem_read(BUILD+tile,1))+bytes(cpu.mem_read(COUNTS,512))+bytes(cpu.mem_read(SECTORS,32))
    return dict(case=case,input_sha256=hashlib.sha256(json.dumps(f,sort_keys=True).encode()+b''.join(counters())).hexdigest(),output_fnv1a=fnv(output)),output,visited


def terrain(pe,case):
    f=terrain_fixture(case);x,y=coordinates(f['seed']);tile=x*128+y
    building=bytearray([f['neighbour']])*16384;building[tile]=f['old']
    flags=bytearray([f['neighbour_flags']])*16384;flags[tile]=f['source_flags']
    cpu=setup(pe,building,flags,bytearray([f['zone']])*16384);put(cpu,TLS+20,f['seed'])
    cpu.reg_write(UC_X86_REG_EBP,STACK);cpu.reg_write(UC_X86_REG_ESP,STACK-0x44)
    allowed=interval(pe,START,END)|interval(pe,WRITE,WRITE_END)|function_instructions(pe,0x479d15)
    if resolve(pe,0x40175d)!=WRITE:raise ValueError('tile writer thunk binding')
    allowed.add(0x40175d);visited=set();draws=0;writes=[]
    def instruction(m,a,n,data):
        nonlocal draws
        if a==0x47f4ab:
            sp=m.reg_read(UC_X86_REG_ESP);target=u32(m,sp)
            m.reg_write(UC_X86_REG_EAX,TLS);m.reg_write(UC_X86_REG_ESP,sp+4);m.reg_write(UC_X86_REG_EIP,target);return
        if a not in allowed:raise RuntimeError(f'terrain escape {a:08X}')
        visited.add((a,n))
        if a==0x479d15:draws+=1
        if a==0x458db1 and(m.reg_read(UC_X86_REG_ESI),m.reg_read(UC_X86_REG_EDI))!=(x,y):raise RuntimeError('terrain fixture does not match original coordinate draws')
        if a==WRITE:
            sp=m.reg_read(UC_X86_REG_ESP);args=[u32(m,sp+i)&65535 for i in (4,8,12)]
            if not(0<=args[0]<128 and 0<=args[1]<128 and 0<=args[2]<=12):raise RuntimeError('unverified terrain writer arguments')
            writes.append(args)
    def written(m,access,a,n,value,data):
        ranges=((STACK-0x800,STACK),(BUILD,BUILD+16384),(COUNTS,COUNTS+512),(SECTORS,SECTORS+32),(TLS+20,TLS+24))
        if not any(lo<=a and a+n<=hi for lo,hi in ranges):raise RuntimeError(f'terrain write {a:08X}/{n}')
    cpu.hook_add(UC_HOOK_CODE,instruction);cpu.hook_add(UC_HOOK_MEM_WRITE,written)
    cpu.emu_start(START,END,count=100000)
    if(cpu.reg_read(UC_X86_REG_EIP)!=END or cpu.reg_read(UC_X86_REG_ESP)!=STACK-0x44 or cpu.reg_read(UC_X86_REG_EBP)!=STACK or
       draws not in (2,3,4,5)or len(writes)>2):raise RuntimeError('terrain endpoint/frame/draw/write count')
    output=bytes(cpu.mem_read(BUILD,16384))+bytes(cpu.mem_read(COUNTS,512))+bytes(cpu.mem_read(SECTORS,32))+bytes(cpu.mem_read(TLS+20,4))
    return dict(case=case,input_sha256=hashlib.sha256(json.dumps(f,sort_keys=True).encode()+b''.join(counters())).hexdigest(),
                coordinate=[x,y],output_fnv1a=fnv(output),crt_draws=draws,tile_writes=writes),output,visited


def run(exe,out):
    exe,out=exe.resolve(),out.resolve();root=Path('work/m1').resolve()
    if not out.is_relative_to(root):raise ValueError('references must stay under work/m1')
    targets=[out/'terrain.json',out/'tile-writer.bin',out/'terrain.bin']
    if any(p.resolve()==exe or(p.exists()and p.samefile(exe))for p in targets):raise ValueError('cannot overwrite executable')
    if any(not p.resolve().is_relative_to(root)or p.is_symlink()or(p.exists()and p.stat().st_nlink!=1)for p in targets):raise ValueError('reference targets must be unaliased under work/m1')
    payload=exe.read_bytes()
    if hashlib.sha256(payload).hexdigest()!=HASH:raise ValueError('unsupported executable SHA-256')
    pe=pefile.PE(data=payload);helper_results=[];helper_outputs=[];terrain_results=[];terrain_outputs=[];visited=set()
    for capture,count,results,outputs in ((helper,HELPER_CASES,helper_results,helper_outputs),(terrain,TERRAIN_CASES,terrain_results,terrain_outputs)):
        for case in range(count):
            result,output,instructions=capture(pe,case)
            if(result,output,instructions)!=capture(pe,case):raise AssertionError('native tile repeat differs')
            results.append(result);outputs.append(output);visited.update(instructions)
    if{r['crt_draws']for r in terrain_results}!={2,3,4,5}:raise AssertionError('terrain draw branch coverage')
    if{len(r['tile_writes'])for r in terrain_results}!={0,1,2}:raise AssertionError('terrain write branch coverage')
    out.mkdir(parents=True,exist_ok=True);targets[1].write_bytes(b''.join(helper_outputs));targets[2].write_bytes(b''.join(terrain_outputs))
    helper_groups=[fnv(b''.join(helper_outputs[i:i+256]))for i in range(0,1024,256)]+[fnv(b''.join(helper_outputs[1024:]))]
    terrain_groups=[fnv(b''.join(terrain_outputs[i:i+512]))for i in range(0,2048,512)]+[fnv(b''.join(terrain_outputs[2048:2304])),fnv(b''.join(terrain_outputs[2304:]))]
    targets[0].write_text(json.dumps(dict(exe_sha256=HASH,scope='writer00435488..004356C7 and terrain00458D84..00458EBA; later phase21 effects excluded',
        environment_adapters=['0047F4AB private CRT TLS pointer for terrain only'],unique_instructions=len(visited),
        helper_packing='selected building byte,256 count words,16 sector-count words (545 bytes)',terrain_packing='XBLD16384,count words512,sector words32,CRT4 (16932 bytes)',
        helper_group_hashes=helper_groups,terrain_group_hashes=terrain_groups,helper_cases=helper_results,terrain_cases=terrain_results),indent=2)+'\n',encoding='utf-8')
    print(f'{len(helper_results)} repeated writer and {len(terrain_results)} repeated terrain cases, {len(visited)} instructions; draw/write branches verified')


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--exe',type=Path,required=True);p.add_argument('--out',type=Path,required=True)
    a=p.parse_args();run(a.exe,a.out)
