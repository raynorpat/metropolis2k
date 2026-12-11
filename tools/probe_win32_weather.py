"""Native weather tail00459181..004591FF, including original CRT and epilogue."""
import argparse
import hashlib
import json
from pathlib import Path
import struct
import capstone
import pefile
from unicorn import UC_HOOK_CODE,UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX,UC_X86_REG_EBP,UC_X86_REG_EBX,UC_X86_REG_ESI,UC_X86_REG_EDI,UC_X86_REG_EIP,UC_X86_REG_ESP
from probe_win32_census_history import machine,fnv
from probe_win32_dispatch import HASH,put,u32
from probe_win32_power import function_instructions

START,END,STOP,STACK,TLS=0x459181,0x459200,0x200f000,0x2008000,0x2001000
SEEDS=(3,1,6,4,9,2,0,10)
CASE_COUNT=1156


def fixture(case):
    if case<1152:
        bucket=case%8;pattern=(case//8)%3;condition=(case//24)%12;season=case//288
    else:
        season,condition=((0,12),(-1,12),(-20,255),(0,47))[case-1152];bucket=0;pattern=2
    return dict(season=season,condition=condition,supports=((0,0,0),(255,255,255),(17,129,254))[pattern],
                seed=SEEDS[bucket],bucket=bucket,pattern=pattern)


def execute(pe,case):
    f=fixture(case);row=f['season']*12+f['condition']
    if not 0<=row<48:raise ValueError('unverified weather transition row')
    cpu=machine(pe)
    for address,value in zip((0x4b39e0,0x4b3a0c,0x4b3fd4,0x4b400c),(*f['supports'],f['condition'])):put(cpu,address,value,1)
    put(cpu,0x4b3fe8,f['season'],2);put(cpu,TLS+20,f['seed'])
    preserved=((UC_X86_REG_EBX,0x24681357),(UC_X86_REG_ESI,0x12344321),(UC_X86_REG_EDI,0x76543210))
    for offset,(_,value) in zip((0x3c,0x40,0x44),preserved):put(cpu,STACK-offset,value)
    put(cpu,STACK,0x13572468);put(cpu,STACK+4,STOP)
    cpu.reg_write(UC_X86_REG_EBP,STACK);cpu.reg_write(UC_X86_REG_ESP,STACK-0x44)
    decoder=capstone.Cs(capstone.CS_ARCH_X86,capstone.CS_MODE_32)
    block=list(decoder.disasm(pe.get_data(START-0x400000,END-START),START))
    if not block or block[-1].address+block[-1].size!=END:raise ValueError('weather boundary')
    allowed={i.address for i in block}|function_instructions(pe,0x479d15);visited=set();draws=0
    def instruction(m,a,n,data):
        nonlocal draws
        if a==0x47f4ab:
            sp=m.reg_read(UC_X86_REG_ESP);target=u32(m,sp)
            m.reg_write(UC_X86_REG_EAX,TLS);m.reg_write(UC_X86_REG_ESP,sp+4);m.reg_write(UC_X86_REG_EIP,target);return
        if a not in allowed:raise RuntimeError(f'weather escape {a:08X}')
        visited.add((a,n))
        if a==0x479d15:draws+=1
    def written(m,access,a,n,value,data):
        if not ((STACK-0x200<=a and a+n<=STACK-0x44)or(TLS+20<=a and a+n<=TLS+24)or
            (a in (0x4b39e0,0x4b3a0c,0x4b3fd4,0x4b400c)and n==1)):raise RuntimeError(f'weather write {a:08X}/{n}')
    cpu.hook_add(UC_HOOK_CODE,instruction);cpu.hook_add(UC_HOOK_MEM_WRITE,written)
    cpu.emu_start(START,STOP,count=10000)
    if(cpu.reg_read(UC_X86_REG_EIP)!=STOP or cpu.reg_read(UC_X86_REG_ESP)!=STACK+8 or cpu.reg_read(UC_X86_REG_EBP)!=0x13572468 or
       any(cpu.reg_read(reg)!=value for reg,value in preserved)or draws!=1):raise RuntimeError('weather endpoint/register/draw count')
    next_state=u32(cpu,TLS+20)
    if ((next_state>>16)&0x7fff)&7!=f['bucket']:raise RuntimeError('weather seed does not cover requested bucket')
    output=b''.join(bytes(cpu.mem_read(a,n)) for a,n in ((0x4b39e0,1),(0x4b3a0c,1),(0x4b3fd4,1),(0x4b400c,1),(TLS+20,4)))
    return dict(case=case,input_sha256=hashlib.sha256(json.dumps(f,sort_keys=True).encode()).hexdigest(),row=row,crt_draws=draws,output_fnv1a=fnv(output)),output,visited


def run(exe,out):
    exe,out=exe.resolve(),out.resolve();root=Path('work/m1').resolve()
    if not out.is_relative_to(root):raise ValueError('references must stay under work/m1')
    targets=[out/'weather.json',out/'weather.bin']
    if any(p.resolve()==exe or(p.exists()and p.samefile(exe))for p in targets):raise ValueError('cannot overwrite executable')
    if any(not p.resolve().is_relative_to(root)or p.is_symlink()or(p.exists()and p.stat().st_nlink!=1)for p in targets):raise ValueError('reference targets must be unaliased under work/m1')
    payload=exe.read_bytes()
    if hashlib.sha256(payload).hexdigest()!=HASH:raise ValueError('unsupported executable SHA-256')
    pe=pefile.PE(data=payload);results=[];outputs=[];visited=set()
    for case in range(CASE_COUNT):
        result,output,instructions=execute(pe,case)
        if(result,output,instructions)!=execute(pe,case):raise AssertionError('native weather repeat differs')
        results.append(result);outputs.append(output);visited.update(instructions)
    groups=[fnv(b''.join(outputs[c]for c in range(1152)if c//288==season and(c//8)%3==pattern))for season in range(4)for pattern in range(3)]
    out.mkdir(parents=True,exist_ok=True);targets[1].write_bytes(b''.join(outputs))
    targets[0].write_text(json.dumps(dict(exe_sha256=HASH,scope='weather tail00459181..004591FF',environment_adapters=['0047F4AB private CRT TLS pointer'],
        packing='supportA, supportB, supportC, condition (u8), CRTu32;8 bytes per case',unique_instructions=len(visited),season_pattern_hashes=groups,cases=results),indent=2)+'\n',encoding='utf-8')
    print(f'{len(results)} repeated weather cases, {len(visited)} instructions; all48 rows/eight draw buckets/three support profiles and four aliases verified')


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--exe',type=Path,required=True);p.add_argument('--out',type=Path,required=True)
    a=p.parse_args();run(a.exe,a.out)
