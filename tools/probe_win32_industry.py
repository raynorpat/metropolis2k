"""Original industry block004597C0..00459B91, excluding regional/cohort work.

Actual feedback/CRT arithmetic, x87 conversions and table reads execute. Only
CRT TLS access is adapted. Explicit frame-fill profiles test transient reads
before each local industry weight receives its own initialized value.
"""
import argparse
import hashlib
import json
from pathlib import Path
import struct

import capstone
import pefile
from unicorn import UcError,UC_ERR_EXCEPTION,UC_HOOK_CODE,UC_HOOK_MEM_READ,UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX,UC_X86_REG_ECX,UC_X86_REG_EDX,UC_X86_REG_EBP,UC_X86_REG_EIP,UC_X86_REG_ESP,UC_X86_REG_FPCW
from probe_win32_census_history import machine,fnv,words
from probe_win32_dispatch import HASH,put,u32,resolve
from probe_win32_power import function_instructions

START,END,STACK,TLS=0x4597c0,0x459b91,0x2008000,0x2001000
SCORES,TAXES,QUANTITIES,SECTORS=0x3000000,0x3001000,0x3002000,0x3003000
CASE_COUNT=50
FILLS=(0,0x5a,0xa5,0xff)


def fixture(case):
    f=dict(base=1950,elapsed=34,scores=[25+i*3 for i in range(11)],taxes=[7]*11,
           quantities=[11+i*3 for i in range(11)],sector=500,policy=0,increase=0,support_b=80,crt=1,feedback=1)
    if case==1:f['sector']=sum(f['quantities'])
    elif case==2:f['sector']=sum(f['quantities'])//2
    elif case==3:f['sector']=0
    elif case==4:f.update(quantities=[0]*11,sector=0)
    elif case==5:f.update(scores=[0]*11,taxes=[32767]*11)
    elif case==6:f.update(scores=[-32768]*11,taxes=[-32768]*11)
    elif case==7:f.update(scores=[0]*11,taxes=[0]*11,feedback=0)
    elif case==8:f['feedback']=0xffffffff
    elif case==9:f['feedback']=0x8000
    elif 10<=case<=25:
        f['base'],f['elapsed']=((1900,0),(1900,49),(1900,50),(1950,0),(1950,49),(1950,50),
            (2000,49),(2050,49),(2050,50),(2100,0),(2150,0),(1899,0),
            (1900,-1),(1900,-49),(1950,-49),(1950,-1))[case-10]
    elif case==26:f['policy']=0x80000
    elif case==27:f['increase']=1
    elif 28<=case<=35:f['support_b']=(0,59,60,100,101,130,131,0xffffffff)[case-28]
    elif case==36:f.update(policy=0x80000,increase=1,support_b=131)
    elif case==37:f.update(policy=0x80000,increase=1,support_b=101)
    elif case==38:f.update(quantities=[0xffffffff,1]+[0]*9,sector=500)
    elif case==39:f.update(quantities=[0xffffffff]*11,sector=0)
    elif case==40:f.update(quantities=[0]*11,sector=0xfffffffe)
    elif case==41:f['sector']=0xffffffff
    elif case==42:f.update(scores=[32767]*11,taxes=[-32768]*11,support_b=131)
    elif case==43:f.update(scores=[-32768]*11,taxes=[32767]*11)
    elif case==44:f.update(quantities=[0]*11,sector=500)
    elif case==45:f.update(base=32767,elapsed=32767)
    elif case==46:f.update(base=1900,elapsed=199)
    elif case==47:f.update(base=1900,elapsed=200)
    elif case==48:f.update(crt=0xf01bf641,feedback=0x1234)
    elif case==49:f.update(increase=0xffffffff,policy=0x80000,support_b=130,feedback=0xabcd1234)
    return f


def execute(pe,case,fill):
    f=fixture(case);cpu=machine(pe)
    for address in (SCORES,TAXES,QUANTITIES,SECTORS):cpu.mem_map(address,0x1000)
    cpu.mem_write(SCORES,struct.pack('<11h',*f['scores']));cpu.mem_write(TAXES,struct.pack('<11h',*f['taxes']))
    cpu.mem_write(QUANTITIES,words(f['quantities']));cpu.mem_write(SECTORS,words([123,456,f['sector']]))
    for address,value in ((0x4b2ff4,SCORES),(0x4b3fe0,TAXES),(0x4b3ff0,QUANTITIES),(0x4b3530,SECTORS),
                          (0x4b3640,f['policy']),(0x4b30cc,f['increase']),(0x4b50b4,f['support_b']),
                          (TLS+20,f['crt']),(0x4b677c,f['feedback'])):put(cpu,address,value)
    for address,value in ((0x4b31f4,f['base']),(0x4b3c20,f['elapsed']),(0x4b2028,0x7ace),(0x4b2de8,0x1357)):
        put(cpu,address,value,2)
    cpu.mem_write(STACK-0x78,bytes([fill])*0x78)
    cpu.reg_write(UC_X86_REG_EBP,STACK);cpu.reg_write(UC_X86_REG_ESP,STACK-0x84);cpu.reg_write(UC_X86_REG_FPCW,0x027f)
    decoder=capstone.Cs(capstone.CS_ARCH_X86,capstone.CS_MODE_32)
    block=list(decoder.disasm(pe.get_data(START-0x400000,END-START),START))
    if not block or block[-1].address+block[-1].size!=END:raise ValueError('industry block boundary')
    allowed={i.address for i in block}
    for entry in (0x479d15,0x46f668,0x47aa40):allowed.update(function_instructions(pe,entry))
    if resolve(pe,0x402bb7)!=0x46f668:raise ValueError('feedback thunk binding')
    allowed.add(0x402bb7);visited=set();initialized=set();early_reads=set();crt_draws=feedback_draws=0
    calendar={}

    def instruction(m,a,n,data):
        nonlocal crt_draws,feedback_draws
        if a==0x47f4ab:
            sp=m.reg_read(UC_X86_REG_ESP);target=u32(m,sp)
            m.reg_write(UC_X86_REG_EAX,TLS);m.reg_write(UC_X86_REG_ESP,sp+4);m.reg_write(UC_X86_REG_EIP,target);return
        if a not in allowed:raise RuntimeError(f'industry escape {a:08X}')
        visited.add((a,n))
        if a==0x4597ee:
            bucket=m.reg_read(UC_X86_REG_EAX)
            if bucket&0x80000000:raise ValueError('unverified negative industry target row')
            calendar['bucket']=bucket
        if a==0x459808:
            remainder=m.reg_read(UC_X86_REG_ECX)
            calendar['elapsed_remainder']=remainder if remainder<0x80000000 else remainder-0x100000000
        if a==0x479d15:crt_draws+=1
        if a==0x46f668:feedback_draws+=1
        if a==0x4598d2:initialized.add(m.reg_read(UC_X86_REG_EDX)//4)

    def read(m,access,a,n,value,data):
        if STACK-0x4c<=a and a+n<=STACK-0x20:
            slot=(a-(STACK-0x4c))//4
            if slot not in initialized:early_reads.add(slot)

    def written(m,access,a,n,value,data):
        ranges=((STACK-0x300,STACK),(SCORES,SCORES+22),(QUANTITIES,QUANTITIES+44),
                (0x4b2028,0x4b202a),(0x4b2de8,0x4b2dea),(TLS+20,TLS+24),(0x4b677c,0x4b6780))
        if not any(lo<=a and a+n<=hi for lo,hi in ranges):raise RuntimeError(f'industry write {a:08X}/{n}')

    cpu.hook_add(UC_HOOK_CODE,instruction);cpu.hook_add(UC_HOOK_MEM_READ,read);cpu.hook_add(UC_HOOK_MEM_WRITE,written)
    result=dict(case=case,fill=f'{fill:02X}',input_sha256=hashlib.sha256(json.dumps(f,sort_keys=True).encode()+bytes([fill])*0x78).hexdigest())
    try:cpu.emu_start(START,END,count=100000)
    except UcError as error:
        address=cpu.reg_read(UC_X86_REG_EIP)
        if (error.errno!=UC_ERR_EXCEPTION or address!=0x459b28 or case!=41 or
                u32(cpu,SECTORS+8)!=0xffffffff or cpu.reg_read(UC_X86_REG_ECX)!=0 or
                cpu.reg_read(UC_X86_REG_EBP)!=STACK or cpu.reg_read(UC_X86_REG_ESP)!=STACK-0x84 or
                crt_draws!=11 or feedback_draws!=44):raise
        return dict(result,native_divide_fault=f'{address:08X}',calendar=calendar,crt_draws=crt_draws,feedback_draws=feedback_draws),None,visited
    if cpu.reg_read(UC_X86_REG_EIP)!=END or cpu.reg_read(UC_X86_REG_ESP)!=STACK-0x84 or feedback_draws!=44:
        raise RuntimeError('industry endpoint/stack/feedback count')
    output=b''.join(bytes(cpu.mem_read(a,n)) for a,n in ((SCORES,22),(TAXES,22),(QUANTITIES,44),(0x4b2028,2),
                    (0x4b2de8,2),(TLS+20,4),(0x4b677c,4)))
    return dict(result,output_fnv1a=fnv(output),calendar=calendar,crt_draws=crt_draws,feedback_draws=feedback_draws,
                reads_before_slot_initialization=sorted(early_reads),
                final_weights=list(struct.unpack('<11i',cpu.mem_read(STACK-0x4c,44))),
                final_local_18=u32(cpu,STACK-0x18)),output,visited


def run(exe,out):
    exe,out=exe.resolve(),out.resolve();root=Path('work/m1').resolve()
    if not out.is_relative_to(root):raise ValueError('references must stay under work/m1')
    cases=[(case,fill) for case in range(CASE_COUNT) for fill in FILLS]
    targets=[out/'industry.json']+[out/f'industry-{case}-{fill:02X}.bin' for case,fill in cases]
    if any(p.resolve()==exe or(p.exists() and p.samefile(exe)) for p in targets):raise ValueError('cannot overwrite executable')
    if any(not p.resolve().is_relative_to(root) or p.is_symlink() or(p.exists() and p.stat().st_nlink!=1) for p in targets):raise ValueError('reference targets must be unaliased under work/m1')
    payload=exe.read_bytes()
    if hashlib.sha256(payload).hexdigest()!=HASH:raise ValueError('unsupported executable SHA-256')
    pe=pefile.PE(data=payload);results=[];outputs=[];visited=set();baseline={};baseline_meta={}
    for case,fill in cases:
        result,output,instructions=execute(pe,case,fill)
        if (result,output,instructions)!=execute(pe,case,fill):raise AssertionError('native repeat differs')
        if case in baseline and baseline[case]!=output:raise AssertionError('published output depends on frame fill')
        meta=(result['crt_draws'],result['feedback_draws'],result.get('native_divide_fault'),
              result.get('final_weights'),result.get('final_local_18'))
        if case in baseline_meta and baseline_meta[case]!=meta:raise AssertionError('industry draws/working results depend on frame fill')
        baseline_meta[case]=meta
        baseline[case]=output;results.append(result);outputs.append(output);visited.update(instructions)
    faults=[(r['case'],r['fill']) for r in results if 'native_divide_fault' in r]
    if faults!=[(41,f'{fill:02X}') for fill in FILLS] or sum(x is not None for x in outputs)!=196:
        raise AssertionError('unexpected industry defined/fault partition')
    if any(output is None and p.exists() for p,output in zip(targets[1:],outputs)):raise ValueError('stale binary exists for undefined native case')
    out.mkdir(parents=True,exist_ok=True)
    for p,output in zip(targets[1:],outputs):
        if output is not None:p.write_bytes(output)
    targets[0].write_text(json.dumps(dict(exe_sha256=HASH,scope='industry004597C0..00459B91 only; regional/cohort work excluded',
        environment_adapters=['0047F4AB private CRT TLS pointer'],environment='CW027F; explicit parent frame fill00/5A/A5/FF',
        packing='smoothed11i16,tax11i16,quantity11u32,pollutionModifieri16,peakModifieri16,CRTu32,feedbacku32 (100 bytes)',
        unique_instructions=len(visited),cases=results),indent=2)+'\n',encoding='utf-8')
    print(f'{len(results)} repeated cases, {len(visited)} instructions, {sum(x is not None for x in outputs)} defined outputs; all four frame fills agree')


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--exe',type=Path,required=True);p.add_argument('--out',type=Path,required=True)
    a=p.parse_args();run(a.exe,a.out)
