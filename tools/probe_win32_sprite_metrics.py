"""Original00429982..00429A1B keyed sprite metadata import, no I/O adapters.

Runs actual memcpy and endian helpers after the original index-read boundary.
Unknown malloc slots stay unknown; only native-written dimensions are emitted.
"""
import argparse
import hashlib
import json
from pathlib import Path
import struct
import pefile
from unicorn import UC_HOOK_CODE,UC_HOOK_MEM_WRITE,UC_HOOK_MEM_READ
from unicorn.x86_const import UC_X86_REG_EBP,UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_ESI
from probe_win32_census_history import machine,fnv
from probe_win32_dispatch import HASH,put,resolve
from probe_win32_power import function_instructions

START,STOP,STACK,FRAME,SOURCE,METADATA=0x429982,0x429a1b,0x2007000,0x2007100,0x3000000,0x3100000
FILLS=(0,0x5a,0xa5,0xff)
SOURCE_SIZE=0x60000
STACK_BASE=STACK-0x1000
STACK_SIZE=FRAME+0x100-STACK_BASE
HASHES={'SPECIAL.DAT':'c1d4e4d8a2d18ab96a46c9d1ee24c0ca02e1ec7a2f03588e6db61ba3bd101a25',
    'LARGE.DAT':'82855409f35f0ead2118b6de5961a5576086601eededb391a2d504b8b050404a',
    'SMALLMED.DAT':'d9a24ba5168b2eb10100acc63848122bf6cb508d1611c04d67b86067b54bf686'}


def banks(directory):
    result=[]
    for name,digest in HASHES.items():
        raw=(directory/name).read_bytes()
        if hashlib.sha256(raw).hexdigest()!=digest:raise ValueError('unsupported sprite bank SHA-256: '+name)
        count=struct.unpack_from('>H',raw)[0];result.append(list(struct.iter_unpack('>HIHH',raw[2:2+count*10])))
    return result


def fixture(case,original):
    if case<3:return [original[i]if i==case else[]for i in range(3)]
    if case==3:return original
    synthetic=[[(7,0x12345678,0,0),(0,0x89abcdef,65535,65535),(7,0,4,5),(1,0xaabbccdd,0,0)],
        [(1499,1,1,2),(7,0x80000000,6,7)],[(500,0xfffffff0,8,9),(7,0xffffffff,10,11)]]
    if case==4:return synthetic
    if case==5:return synthetic[::-1]
    if case==7:return [[(7,i,i,65535-i)for i in range(32767)],[],[]]
    return [[],[],[]]


def execute(pe,records,fill):
    cpu=machine(pe);cpu.mem_map(SOURCE,SOURCE_SIZE);cpu.mem_map(METADATA,0x4000)
    cpu.mem_write(METADATA,bytes([fill])*12000);put(cpu,0x4b3db8,METADATA)
    seen=bytearray(12000);stack_seen=bytearray(STACK_SIZE);source_size=0;visited=set();input_packet=b'';writes=0
    allowed=function_instructions(pe,0x422f14)|function_instructions(pe,0x422f7a)
    for thunk,target in((0x401834,0x422f14),(0x401401,0x422f7a)):
        if resolve(pe,thunk)!=target:raise ValueError('sprite metadata endian thunk')
        allowed.add(thunk)
    def instruction(m,a,n,data):
        if not(START<=a<STOP or 0x47980c<=a<0x4799b0 or a in allowed):raise RuntimeError(f'metadata escape {a:08X}')
        visited.add((a,n))
    def written(m,access,a,n,value,data):
        nonlocal writes
        if METADATA<=a and a+n<=METADATA+12000:seen[a-METADATA:a-METADATA+n]=b'\1'*n;writes+=1
        elif STACK_BASE<=a and a+n<=STACK_BASE+STACK_SIZE:stack_seen[a-STACK_BASE:a-STACK_BASE+n]=b'\1'*n
        elif not(SOURCE<=a and a+n<=SOURCE+source_size):raise RuntimeError(f'metadata write {a:08X}/{n}')
    def read(m,access,a,n,value,data):
        if a<METADATA+12000 and a+n>METADATA:
            if not(METADATA<=a and a+n<=METADATA+12000 and all(seen[a-METADATA:a-METADATA+n])):raise RuntimeError('native metadata read before initialization or outside bounds')
        elif STACK_BASE<=a and a+n<=STACK_BASE+STACK_SIZE:
            if not all(stack_seen[a-STACK_BASE:a-STACK_BASE+n]):raise RuntimeError('native stack read before initialization')
        elif not((SOURCE<=a and a+n<=SOURCE+source_size)or(0x4b3db8<=a and a+n<=0x4b3dbc)or(0x47980c<=a and a+n<=0x4799b0)):
            raise RuntimeError(f'metadata read {a:08X}/{n}')
    cpu.hook_add(UC_HOOK_CODE,instruction);cpu.hook_add(UC_HOOK_MEM_WRITE,written);cpu.hook_add(UC_HOOK_MEM_READ,read)
    for bank in records:
        if len(bank)>32767 or any(not 0<=r[0]<1500 for r in bank):raise ValueError('metadata fixture outside verified index domain')
        raw=struct.pack('<H',len(bank))+b''.join(struct.pack('>HIHH',*r)for r in bank);input_packet+=raw
        source_size=len(raw)
        if source_size>SOURCE_SIZE:raise ValueError('metadata fixture exceeds mapped source capacity')
        cpu.mem_write(SOURCE,raw);cpu.mem_write(STACK_BASE,bytes([fill])*STACK_SIZE);stack_seen[:]=b'\0'*STACK_SIZE
        for a,n in((FRAME-0x14,4),(FRAME-0xe,2)):stack_seen[a-STACK_BASE:a-STACK_BASE+n]=b'\1'*n
        put(cpu,FRAME-0x14,SOURCE);put(cpu,FRAME-0xe,len(bank),2)
        cpu.reg_write(UC_X86_REG_EBP,FRAME);cpu.reg_write(UC_X86_REG_ESP,STACK);cpu.reg_write(UC_X86_REG_ESI,len(bank)*10)
        cpu.emu_start(START,STOP,count=100+len(bank)*200)
        if(cpu.reg_read(UC_X86_REG_EIP)!=STOP or cpu.reg_read(UC_X86_REG_ESP)!=STACK or cpu.reg_read(UC_X86_REG_EBP)!=FRAME or cpu.reg_read(UC_X86_REG_ESI)!=((len(bank)*10&0xffff0000)|len(bank))):
            raise RuntimeError('metadata loop completion/frame/count')
    output=b'';known=0
    for i in range(1500):
        mask=seen[i*8:i*8+8]
        if any(mask):
            if not all(mask):raise RuntimeError('partial native metadata slot')
            raw=bytes(cpu.mem_read(METADATA+i*8,8))
            if raw[:4]!=b'\0'*4:raise RuntimeError('metadata pointer not cleared')
            output+=b'\1'+raw[4:];known+=1
        else:
            if bytes(cpu.mem_read(METADATA+i*8,8))!=bytes([fill])*8:raise RuntimeError('untracked metadata write')
            output+=b'\0'*5
    return dict(input_sha256=hashlib.sha256(input_packet).hexdigest(),input_fnv1a=fnv(input_packet),
        output_fnv1a=fnv(output),known=known,slot_writes=writes),output,visited


def run(exe,directory,out):
    exe,directory,out=exe.resolve(),directory.resolve(),out.resolve();root=Path('work/m1').resolve();targets=[out/'sprite-metrics.json',out/'sprite-metrics.bin']
    if not out.is_relative_to(root):raise ValueError('references must stay under work/m1')
    sources=[exe]+[directory/n for n in HASHES]
    if any(p.resolve()==s or(p.exists()and p.samefile(s))for p in targets for s in sources):raise ValueError('cannot overwrite source assets')
    if any(not p.resolve().is_relative_to(root)or p.is_symlink()or(p.exists()and p.stat().st_nlink!=1)for p in targets):raise ValueError('reference targets must be unaliased under work/m1')
    payload=exe.read_bytes()
    if hashlib.sha256(payload).hexdigest()!=HASH:raise ValueError('unsupported executable SHA-256')
    pe=pefile.PE(data=payload);original=banks(directory);results=[];outputs=[];visited=set();baseline={}
    for case in range(8):
        for fill in FILLS:
            rows=fixture(case,original);result,output,instructions=execute(pe,rows,fill)
            if(result,output,instructions)!=execute(pe,rows,fill):raise AssertionError('metadata repeat differs')
            if case in baseline and baseline[case]!=output:raise AssertionError('known metadata depends on malloc/stack fill')
            baseline[case]=output;result.update(case=case,fill=f'{fill:02X}');results.append(result);outputs.append(output);visited.update(instructions)
    out.mkdir(parents=True,exist_ok=True);targets[1].write_bytes(b''.join(outputs))
    targets[0].write_text(json.dumps(dict(exe_sha256=HASH,bank_sha256=HASHES,
        scope='actual index import00429982..00429A1B with real memcpy/endian helpers; source read and pixel loading excluded',
        order='SPECIAL then LARGE then SMALLMED; original bank IDs2,0,1',packing='1500 slots of known1,height2,width2; unknown dimensions not interpreted; serialized padding0;7500 bytes',
        unique_instructions=len(visited),combined_fnv1a=fnv(b''.join(outputs)),cases=results),indent=2)+'\n',encoding='utf-8')
    print(f'{len(results)} repeated metadata cases; {len(visited)} instructions; FNV{fnv(b"".join(outputs))}')


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--exe',type=Path,required=True);p.add_argument('--banks',type=Path,required=True);p.add_argument('--out',type=Path,required=True)
    a=p.parse_args();run(a.exe,a.banks,a.out)
