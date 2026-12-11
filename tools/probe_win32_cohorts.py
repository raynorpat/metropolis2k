"""Execute native cohort tail00459B91..0045A250 with original CRT/x87 math.

The only adapter supplies CRT TLS. Counts, account offsets, census deltas and
parent frame fill are explicit. Instruction/write guards and bounded execution
reject unverified escapes; undefined native divide cases publish no binary.
"""
import argparse
import hashlib
import json
from pathlib import Path
import struct

import capstone
import pefile
from unicorn import UcError,UC_ERR_EXCEPTION,UC_HOOK_CODE,UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX,UC_X86_REG_ECX,UC_X86_REG_EDX,UC_X86_REG_EBP,UC_X86_REG_EIP,UC_X86_REG_ESP,UC_X86_REG_FPCW
from probe_win32_census_history import machine,words,fnv
from probe_win32_dispatch import HASH,put,u32
from probe_win32_power import function_instructions

START,END,STACK,TLS=0x459b91,0x45a250,0x2008000,0x2001000
POP,A,B,COUNTS,ACCOUNTS,SCAN=(0x3000000+i*0x1000 for i in range(6))
CASE_COUNT=65
FILLS=(0,0x5a,0xa5,0xff)


def fixture(case):
    pop=[100+i*7 for i in range(20)]
    f=dict(pop=pop,a=[n*(50+i) for i,n in enumerate(pop)],b=[n*(30+i*3) for i,n in enumerate(pop)],
           population=sum(pop),increase=0,decrease=0,policy=0,counts=[9,9,16],rates=[100,100,100],
           amount=1000,pollution=1000,abandoned=7,selected=[0x12345678,80,0x87654321],crt=1)
    if case==1:f['population']=0
    elif case==2:f.update(pop=[0]*20,a=[0]*20,b=[0]*20,population=1)
    elif case in (3,4,5,6):
        pos=(0,19,4,10)[case-3];f.update(pop=[0]*20,a=[0]*20,b=[0]*20,population=600)
        f['pop'][pos]=600;f['a'][pos]=30000;f['b'][pos]=36000
    elif case==7:f['b']=[0]*20
    elif case==8:f['b']=[n*200 for n in pop]
    elif case==9:f['a']=[0]*20
    elif 10<=case<=15:f['policy']=(0x100,0x200,0x400,0x20,0x40,0x760)[case-10]
    elif 16<=case<=21:f['pollution']=(0,1,10000,100000,0x80000000,0xffffffff)[case-16]
    elif 22<=case<=26:f['increase']=(1,10,100,1000,0xffffffff)[case-22]
    elif 27<=case<=31:f['decrease']=(1,10,100,500,1000)[case-27]
    elif case==32:f.update(increase=100,decrease=100)
    elif case==33:f.update(increase=500,decrease=100)
    elif case==34:f.update(increase=100,decrease=500)
    elif 35<=case<=42:f['crt']=case-35
    elif case==43:f.update(pop=[1]*20,a=[17]*20,b=[65]*20,population=20)
    elif case==44:f.update(pop=[59]*20,a=[59*17]*20,b=[59*65]*20,population=1180)
    elif case==45:f.update(pop=[60]*20,a=[60*17]*20,b=[60*65]*20,population=1200)
    elif case==46:f.update(pop=[61]*20,a=[61*17]*20,b=[61*65]*20,population=1220)
    elif case==47:f['counts']=[0,0,0]
    elif case==48:f['rates']=[0,0,0]
    elif case==49:f.update(counts=[-9,-9,-16],rates=[-100,-100,-100])
    elif case==50:f['counts']=[-32768,32767,-32768]
    elif case==51:f['rates']=[-2147483648,2147483647,-1]
    elif case==52:f.update(policy=0x40,amount=-2147483648)
    elif case==53:f.update(policy=0x760,amount=2147483647,rates=[2147483647]*3)
    elif case==54:f['a']=[0xffffffff]*20
    elif case==55:f['b']=[0xffffffff]*20
    elif case==56:f.update(increase=0xffffffff,decrease=0xffffffff)
    elif case==57:f.update(population=0,policy=0xffffffff,increase=0x12345678,decrease=0x87654321)
    elif case==58:f.update(population=0xffffffff,abandoned=0)
    elif case==59:f.update(population=0xffffffff,abandoned=1)
    elif case==60:f.update(population=1,abandoned=0x33333333)
    elif case==61:f.update(pop=[0]*20,a=[0xffffffff]*20,b=[0xffffffff]*20,population=0xffffffff,abandoned=1)
    elif case==62:f.update(crt=0xf01bf641,policy=0x760,increase=123,decrease=456)
    elif case==63:f.update(selected=[0xffffffff]*3,policy=0xffffffff,counts=[0]*3,rates=[-1]*3)
    elif case==64:f.update(pop=[0]*20,a=[0]*20,b=[0]*20,population=1,decrease=1)
    return f


def execute(pe,case,fill):
    f=fixture(case);cpu=machine(pe)
    for address in (POP,A,B,COUNTS,ACCOUNTS,SCAN):cpu.mem_map(address,0x1000)
    for address,key in ((POP,'pop'),(A,'a'),(B,'b')):cpu.mem_write(address,words(f[key]))
    for address,value in ((0x4b20b4,POP),(0x4b20bc,A),(0x4b3670,B),(0x4b30c8,COUNTS),
                          (0x4b50cc,ACCOUNTS),(0x4b3028,SCAN),(0x4b3674,f['population']),
                          (0x4b30cc,f['increase']),(0x4b3da8,f['decrease']),(0x4b3640,f['policy']),
                          (0x4b5510,f['pollution']),(SCAN+28,f['abandoned']),(0x4d3b9c,0),
                          (ACCOUNTS+0x60,f['amount']),(TLS+20,f['crt'])):put(cpu,address,value)
    for offset,value in zip((0x1a2,0x1ac,0x1b2),f['counts']):put(cpu,COUNTS+offset,value,2)
    for offset,value in zip((0x374,0x3e4,0x454),f['rates']):put(cpu,ACCOUNTS+offset,value)
    for address,value in zip((0x4b4060,0x4b50b4,0x4b4010),f['selected']):put(cpu,address,value)
    cpu.mem_write(STACK-0x78,bytes([fill])*0x78)
    cpu.reg_write(UC_X86_REG_EBP,STACK);cpu.reg_write(UC_X86_REG_ESP,STACK-0x84);cpu.reg_write(UC_X86_REG_FPCW,0x027f)
    decoder=capstone.Cs(capstone.CS_ARCH_X86,capstone.CS_MODE_32)
    block=list(decoder.disasm(pe.get_data(START-0x400000,END-START),START))
    if not block or block[-1].address+block[-1].size!=END:raise ValueError('cohort block boundary')
    allowed={i.address for i in block}
    for entry in (0x479d15,0x47aa40):allowed.update(function_instructions(pe,entry))
    visited=set();draws=0;stages=[]

    def instruction(m,a,n,data):
        nonlocal draws
        if a==0x47f4ab:
            sp=m.reg_read(UC_X86_REG_ESP);target=u32(m,sp)
            m.reg_write(UC_X86_REG_EAX,TLS);m.reg_write(UC_X86_REG_ESP,sp+4);m.reg_write(UC_X86_REG_EIP,target);return
        if a not in allowed:raise RuntimeError(f'cohort escape {a:08X}')
        visited.add((a,n))
        if a==0x479d15:draws+=1
        if a in (0x459d8d,0x459ea2,0x459f30,0x45a1b6):
            stages.append(dict(site=f'{a:08X}',draws=draws,population_total=sum(struct.unpack('<20I',m.mem_read(POP,80)))&0xffffffff,
                increase=u32(m,0x4b30cc),decrease=u32(m,0x4b3da8)))

    def written(m,access,a,n,value,data):
        ranges=((STACK-0x300,STACK),(POP,POP+80),(A,A+80),(B,B+80),(TLS+20,TLS+24),
                (0x4b30cc,0x4b30d0),(0x4b3da8,0x4b3dac),(0x4b4060,0x4b4064),
                (0x4b50b4,0x4b50b8),(0x4b4010,0x4b4014))
        if not any(lo<=a and a+n<=hi for lo,hi in ranges):raise RuntimeError(f'cohort write {a:08X}/{n}')

    cpu.hook_add(UC_HOOK_CODE,instruction);cpu.hook_add(UC_HOOK_MEM_WRITE,written)
    result=dict(case=case,fill=f'{fill:02X}',input_sha256=hashlib.sha256(json.dumps(f,sort_keys=True).encode()+bytes([fill])*0x78).hexdigest())
    try:cpu.emu_start(START,END,count=1000000)
    except UcError as error:
        address=cpu.reg_read(UC_X86_REG_EIP)
        expected={58:(0x459da6,4),59:(0x45a249,24),60:(0x459da6,4)}
        divisor=cpu.reg_read(UC_X86_REG_ECX)
        if (error.errno!=UC_ERR_EXCEPTION or expected.get(case)!=(address,draws) or divisor!=0 or
            cpu.reg_read(UC_X86_REG_EDX)!=0 or cpu.reg_read(UC_X86_REG_EBP)!=STACK or
            cpu.reg_read(UC_X86_REG_ESP)!=STACK-0x84):raise
        return dict(result,native_divide_fault=f'{address:08X}',crt_draws=draws,stages=stages),None,visited
    if cpu.reg_read(UC_X86_REG_EIP)!=END:
        if (case==64 and 0x45a05c<=cpu.reg_read(UC_X86_REG_EIP)<0x45a1b6 and draws==1 and
            bytes(cpu.mem_read(POP,80))==bytes(80) and u32(cpu,0x4b3da8)==1 and
            cpu.reg_read(UC_X86_REG_EBP)==STACK and cpu.reg_read(UC_X86_REG_ESP)==STACK-0x84):
            return dict(result,native_instruction_limit=1000000,site=f'{cpu.reg_read(UC_X86_REG_EIP):08X}',crt_draws=draws,stages=stages),None,visited
        raise RuntimeError(f'cohort endpoint limit case{case} at {cpu.reg_read(UC_X86_REG_EIP):08X}')
    if cpu.reg_read(UC_X86_REG_EBP)!=STACK or cpu.reg_read(UC_X86_REG_ESP)!=STACK-0x84:
        raise RuntimeError(f'cohort endpoint/stack limit case{case} at {cpu.reg_read(UC_X86_REG_EIP):08X}')
    output=b''.join(bytes(cpu.mem_read(a,n)) for a,n in ((POP,80),(A,80),(B,80),(0x4b30cc,4),(0x4b3da8,4),
                    (0x4b4060,4),(0x4b50b4,4),(0x4b4010,4),(TLS+20,4)))
    return dict(result,output_fnv1a=fnv(output),crt_draws=draws,stages=stages),output,visited


def run(exe,out):
    exe,out=exe.resolve(),out.resolve();root=Path('work/m1').resolve()
    if not out.is_relative_to(root):raise ValueError('references must stay under work/m1')
    cases=[(c,f) for c in range(CASE_COUNT) for f in FILLS]
    targets=[out/'cohorts.json']+[out/f'cohorts-{c}-{f:02X}.bin' for c,f in cases]
    if any(p.resolve()==exe or(p.exists() and p.samefile(exe)) for p in targets):raise ValueError('cannot overwrite executable')
    if any(not p.resolve().is_relative_to(root) or p.is_symlink() or(p.exists() and p.stat().st_nlink!=1) for p in targets):raise ValueError('reference targets must be unaliased under work/m1')
    payload=exe.read_bytes()
    if hashlib.sha256(payload).hexdigest()!=HASH:raise ValueError('unsupported executable SHA-256')
    pe=pefile.PE(data=payload);results=[];outputs=[];visited=set();baseline={}
    for case,fill in cases:
        result,output,instructions=execute(pe,case,fill)
        if(result,output,instructions)!=execute(pe,case,fill):raise AssertionError('native repeat differs')
        comparison=(output,result['crt_draws'],result['stages'],result.get('native_divide_fault'),result.get('native_instruction_limit'),result.get('site'))
        if case in baseline and baseline[case]!=comparison:raise AssertionError('cohort output/draws/stages depend on frame fill')
        baseline[case]=comparison;results.append(result);outputs.append(output);visited.update(instructions)
    if [(r['case'],r['fill']) for r in results if 'native_divide_fault' in r]!=[(c,f'{f:02X}') for c in (58,59,60) for f in FILLS]:
        raise AssertionError('unexpected native fault partition')
    if ([(r['case'],r['fill']) for r in results if 'native_instruction_limit' in r]!=[(64,f'{f:02X}') for f in FILLS] or
        sum(x is not None for x in outputs)!=244):raise AssertionError('unexpected cohort output/limit partition')
    if any(output is None and p.exists() for p,output in zip(targets[1:],outputs)):raise ValueError('stale binary exists for undefined native case')
    out.mkdir(parents=True,exist_ok=True)
    for p,output in zip(targets[1:],outputs):
        if output is not None:p.write_bytes(output)
    targets[0].write_text(json.dumps(dict(exe_sha256=HASH,scope='cohort tail00459B91..0045A250 only',
        environment_adapters=['0047F4AB private CRT TLS pointer'],environment='CW027F; FDIV workaround flag0; explicit parent frame fill00/5A/A5/FF',
        packing='population20u32,supportA20u32,supportB20u32,increase,decrease,selectedPercent,selectedB,selectedA,CRT (264 bytes)',
        unique_instructions=len(visited),cases=results),indent=2)+'\n',encoding='utf-8')
    print(f'{len(results)} repeated cases, {len(visited)} instructions, {sum(x is not None for x in outputs)} defined outputs; frame fills agree')


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--exe',type=Path,required=True);p.add_argument('--out',type=Path,required=True)
    a=p.parse_args();run(a.exe,a.out)
