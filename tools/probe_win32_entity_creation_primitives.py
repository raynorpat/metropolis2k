"""Execute complete00442CAD/0044389C without adapters or numeric substitutions."""
import argparse, hashlib, json, struct
from pathlib import Path
import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EBX, UC_X86_REG_ESI, UC_X86_REG_EDI, UC_X86_REG_EBP, UC_X86_REG_ESP, UC_X86_REG_EIP
from probe_win32_dispatch import HASH, put
from probe_win32_growth_access import fnv

STACK, STOP, THINGS = 0x2008000, 0x200f000, 0x3000000
DELTAS = (-32768,-32767,-129,-128,-127,-3,-2,-1,0,1,2,3,63,64,65,126,127,128,129,32766,32767)
ORIGINS = ((0,0),(17,29),(127,126),(-1,-2),(-32768,32767),(32767,-32768))

def capture(pe):
    cpu=Uc(UC_ARCH_X86,UC_MODE_32)
    cpu.mem_map(0x400000,0x200000);cpu.mem_write(0x400000,pe.get_memory_mapped_image())
    cpu.mem_map(0x2000000,0x10000);cpu.mem_map(THINGS,0x1000)
    put(cpu,0x4b3034,THINGS)
    visited=set();entry=0
    preserved=(UC_X86_REG_EBX,UC_X86_REG_ESI,UC_X86_REG_EDI,UC_X86_REG_EBP)
    def instruction(machine,address,size,data):
        if address==STOP:machine.emu_stop();return
        lo,hi=(0x442cad,0x442cde) if entry==0x442cad else (0x44389c,0x443935)
        if not lo<=address<hi:raise RuntimeError(f'escaped {address:08X}')
        visited.add(address)
    def write(machine,access,address,size,value,data):
        if not STACK-12<=address<=STACK-size:raise RuntimeError(f'unexpected write {address:08X}/{size}')
    cpu.hook_add(UC_HOOK_CODE,instruction);cpu.hook_add(UC_HOOK_MEM_WRITE,write)
    def execute(start,args=()):
        nonlocal entry
        entry=start;results=[]
        for fill in (0,0xa5,0x5a,0xff):
            cpu.mem_write(STACK-256,bytes([fill])*512)
            put(cpu,STACK,STOP)
            for i,value in enumerate(args):put(cpu,STACK+4+i*4,((fill*0x101)<<16)|(value&65535))
            canaries=[(0x13572468+i*0x12121212)^(fill*0x1010101) for i in range(4)]
            for reg,value in zip(preserved,canaries):cpu.reg_write(reg,value)
            cpu.reg_write(UC_X86_REG_EAX,fill*0x1010101);cpu.reg_write(UC_X86_REG_ESP,STACK)
            before=bytes(cpu.mem_read(STACK,256))
            cpu.emu_start(entry,STOP,count=1000)
            if cpu.reg_read(UC_X86_REG_EIP)!=STOP or cpu.reg_read(UC_X86_REG_ESP)!=STACK+4:raise RuntimeError('incomplete function/stack')
            if [cpu.reg_read(r) for r in preserved]!=canaries:raise RuntimeError('callee canary changed')
            if bytes(cpu.mem_read(STACK,256))!=before:raise RuntimeError('root arguments changed')
            results.append(cpu.reg_read(UC_X86_REG_EAX)&65535)
        if len(set(results))!=1:raise RuntimeError('fill-dependent lowword')
        return results[0]
    slots=[]
    for case in range(42):
        records=bytearray((i*37+case*11)&255 for i in range(480))
        if case==40:records=bytearray(480)
        for i in range(40):records[i*12]=(1,0x7f,0x80,0xfe,0xff)[(i+case)%5]
        if case<40:records[case*12]=0
        if case==41:records[0]=0;records[12]=0;records[22*12]=0;records[39*12]=0
        cpu.mem_write(THINGS,bytes(records));result=execute(0x442cad)
        if bytes(cpu.mem_read(THINGS,480))!=records:raise RuntimeError('allocator mutation')
        slots.append(result)
    headings=[]
    for x,y in ORIGINS:
        packet=bytearray()
        for dx in DELTAS:
            for dy in DELTAS:
                result=execute(0x44389c,(x,y,x+dx,y+dy))
                if result>7:raise RuntimeError('invalid heading')
                packet.append(result)
        headings.append(dict(origin=(x,y),results=packet.hex(),hash=fnv(packet)))
    return dict(slots=slots,headings=headings,unique_instructions=len(visited))

def run(exe,out):
    exe,out=exe.resolve(),out.resolve();root=Path('work/m1').resolve()
    targets=[out/'entity-primitives.json',out/'entity_primitives_expected.h']
    if not out.is_relative_to(root) or any(not p.resolve().is_relative_to(root) or p.is_symlink() or (p.exists() and p.stat().st_nlink!=1) or p==exe or (p.exists() and p.samefile(exe)) for p in targets):raise ValueError('output must stay unaliased under work/m1')
    raw=exe.read_bytes()
    if hashlib.sha256(raw).hexdigest()!=HASH:raise ValueError('unsupported executable')
    result=capture(pefile.PE(data=raw));out.mkdir(parents=True,exist_ok=True)
    targets[0].write_text(json.dumps(dict(exe_sha256=HASH,scope=__doc__,**result),indent=2)+'\n',encoding='utf-8')
    header='// Original00442CAD/0044389C, probe_win32_entity_creation_primitives.py.\n#pragma once\n'
    header+='inline constexpr short entityDeltas[]={'+','.join(map(str,DELTAS))+'};\n'
    header+='struct EntityHeadingReference{short x,y;unsigned hash;};\n'
    header+='inline constexpr EntityHeadingReference entityHeadingReferences[]={'+','.join('{'+f'{r["origin"][0]},{r["origin"][1]},{hex(r["hash"])}u'+'}' for r in result['headings'])+'};\n'
    header+='inline constexpr unsigned entitySlotReferences[]={'+','.join(map(str,result['slots']))+'};\n'
    targets[1].write_text(header,encoding='utf-8')
    print(f'42 slot cases, {len(ORIGINS)*len(DELTAS)**2} headings, four fills, {result["unique_instructions"]} instructions')

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--exe',type=Path,required=True);p.add_argument('--out',type=Path,required=True);a=p.parse_args();run(a.exe,a.out)
