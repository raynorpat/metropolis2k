"""Execute complete00459429, including actual notice, industry and cohort work.

Shared scalar inputs and RNG state are explicit, rather than chaining isolated
oracle results. Only CRT TLS and the mapped SEH environment are supplied.
"""
import argparse
import hashlib
import json
from pathlib import Path
import struct

import capstone
import pefile
from unicorn import UcError,UC_ERR_EXCEPTION,UC_HOOK_CODE,UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX,UC_X86_REG_EBX,UC_X86_REG_ECX,UC_X86_REG_EDX,UC_X86_REG_ESI,UC_X86_REG_EDI,UC_X86_REG_EBP,UC_X86_REG_EIP,UC_X86_REG_ESP,UC_X86_REG_FPCW
from probe_win32_census_history import machine,words,fnv
from probe_win32_dispatch import HASH,put,u32,resolve
from probe_win32_power import function_instructions
from probe_win32_regional import fixture as regional_fixture
from probe_win32_industry import fixture as industry_fixture
from probe_win32_cohorts import fixture as cohort_fixture

START,END,STOP,STACK,TLS=0x459429,0x45a257,0x200f000,0x2008000,0x2001000
QUEUE,PRIORITY,NA,NB,SCORES,TAXES,QUANTITIES,SECTORS,POP,A,B,COUNTS,ACCOUNTS,SCAN=(0x3000000+i*0x1000 for i in range(14))
CASE_COUNT=30
FILLS=(0,0x5a,0xa5,0xff)
REGIONAL=(0,27,112,43,44,42,46,47,48,49,40,41,4,7,26,39,8,20,36,27,27,112,27,0,50,51,0,0,0,0)
INDUSTRY=(0,26,27,32,34,36,37,39,40,7,48,49,19,23,42,43,38,45,47,0,0,36,37,0,0,0,41,0,0,0)
COHORTS=(0,0,0,0,0,33,34,54,55,2,62,63,1,57,51,53,7,8,61,28,31,15,56,64,0,0,0,58,59,60)


def fixture(case):
    r,i,c=regional_fixture(REGIONAL[case]),industry_fixture(INDUSTRY[case]),cohort_fixture(COHORTS[case])
    # The native owners are shared. Publish each shared value once, explicitly.
    seed=c.pop('crt') if COHORTS[case]==62 else r['seed']
    c.pop('crt',None);i.pop('crt');c['policy']|=i.pop('policy')
    c['increase']=c['increase'] or i.pop('increase')
    c['selected'][1]=c['selected'][1] if c['selected'][1]!=80 else i.pop('support_b')
    i.pop('support_b',None)
    return dict(regional=r,industry=i,cohorts=c,crt=seed)


def execute(pe,case,fill):
    f=fixture(case);r,i,c=(f[k] for k in ('regional','industry','cohorts'));cpu=machine(pe)
    cpu.mem_map(0,0x1000);put(cpu,0,0xffffffff)
    for address in (QUEUE,PRIORITY,NA,NB,SCORES,TAXES,QUANTITIES,SECTORS,POP,A,B,COUNTS,ACCOUNTS,SCAN):cpu.mem_map(address,0x1000)
    priorities=struct.pack('<80h',*[(j*3)%17-8 for j in range(80)])
    cpu.mem_write(PRIORITY,priorities)
    queue=b''.join(struct.pack('<hh4B',100+j,(8-j)*3,50+j,0,1,2) for j in range(9))
    cpu.mem_write(QUEUE,queue)
    for address,values in ((NA,r['neighbour_a']),(NB,r['neighbour_b']),(QUANTITIES,i['quantities']),
                           (SECTORS,[123,456,i['sector']]),(POP,c['pop']),(A,c['a']),(B,c['b'])):cpu.mem_write(address,words(values))
    cpu.mem_write(SCORES,struct.pack('<11h',*i['scores']));cpu.mem_write(TAXES,struct.pack('<11h',*i['taxes']))
    for address,value in ((0x4b3528,r['a']),(0x4b3c14,r['b']),(0x4b3910,NA),(0x4b3404,NB),(0x4b621c,PRIORITY),
        (0x4b2dc0,QUEUE),(0x4b6b74,r['disabled']),(0x4b3914,r['suppressed']),(TLS+20,f['crt']),(0x4d3b9c,0),
        (0x4b2ff4,SCORES),(0x4b3fe0,TAXES),(0x4b3ff0,QUANTITIES),(0x4b3530,SECTORS),(0x4b677c,i['feedback']),
        (0x4b20b4,POP),(0x4b20bc,A),(0x4b3670,B),(0x4b30c8,COUNTS),(0x4b50cc,ACCOUNTS),(0x4b3028,SCAN),
        (0x4b3674,c['population']),(0x4b30cc,c['increase']),(0x4b3da8,c['decrease']),(0x4b3640,c['policy']),
        (0x4b5510,c['pollution']),(SCAN+28,c['abandoned']),(ACCOUNTS+0x60,c['amount'])):put(cpu,address,value)
    for address,value in ((0x4b3538,r['control_a']),(0x4b2dbc,r['control_b']),(0x4b31f4,i['base']),
                          (0x4b3c20,i['elapsed']),(0x4b2028,0x7ace),(0x4b2de8,0x1357)):put(cpu,address,value,2)
    for offset,value in zip((0x1a2,0x1ac,0x1b2),c['counts']):put(cpu,COUNTS+offset,value,2)
    for offset,value in zip((0x374,0x3e4,0x454),c['rates']):put(cpu,ACCOUNTS+offset,value)
    for address,value in zip((0x4b4060,0x4b50b4,0x4b4010),c['selected']):put(cpu,address,value)
    cpu.mem_write(STACK-0x100,bytes([fill])*0x100);put(cpu,STACK,STOP)
    preserved=((UC_X86_REG_EBP,0x13572468),(UC_X86_REG_EBX,0x24681357),(UC_X86_REG_ESI,0x12344321),(UC_X86_REG_EDI,0x76543210))
    for reg,value in preserved:cpu.reg_write(reg,value)
    cpu.reg_write(UC_X86_REG_ESP,STACK);cpu.reg_write(UC_X86_REG_FPCW,0x027f)
    decoder=capstone.Cs(capstone.CS_ARCH_X86,capstone.CS_MODE_32)
    block=list(decoder.disasm(pe.get_data(START-0x400000,END-START),START))
    if not block or block[-1].address+block[-1].size!=END:raise ValueError('demographic function boundary')
    allowed={x.address for x in block}
    for entry in (0x479d15,0x47aa40,0x46f668,0x46b500):allowed.update(function_instructions(pe,entry))
    for thunk,target in ((0x402bb7,0x46f668),(0x40297d,0x46b500)):
        if resolve(pe,thunk)!=target:raise ValueError('demographic thunk binding')
        allowed.add(thunk)
    visited=set();crt=feedback=0;stages=[];notices=[]

    def instruction(m,a,n,data):
        nonlocal crt,feedback
        if a==0x47f4ab:
            sp=m.reg_read(UC_X86_REG_ESP);target=u32(m,sp)
            m.reg_write(UC_X86_REG_EAX,TLS);m.reg_write(UC_X86_REG_ESP,sp+4);m.reg_write(UC_X86_REG_EIP,target);return
        if a not in allowed:raise RuntimeError(f'demographic escape {a:08X}')
        visited.add((a,n))
        if a==0x479d15:crt+=1
        if a==0x46f668:feedback+=1
        if a in (0x4597c0,0x459b91):stages.append(dict(site=f'{a:08X}',crt_draws=crt,feedback_draws=feedback))
        if a==0x46b500:
            sp=m.reg_read(UC_X86_REG_ESP);notice=u32(m,sp+4)&0xffff;parameter=u32(m,sp+8)&255
            if notice not in (7,9,10):raise RuntimeError('unexpected demographic notice')
            notices.append([notice,parameter])

    def written(m,access,a,n,value,data):
        ranges=((STACK-0x800,STACK),(QUEUE,QUEUE+72),(NA,NA+16),(NB,NB+16),(SCORES,SCORES+22),(QUANTITIES,QUANTITIES+44),
            (POP,POP+80),(A,A+80),(B,B+80),(TLS+20,TLS+24),(0,4),(0x4b3528,0x4b352c),(0x4b3c14,0x4b3c18),
            (0x4b3538,0x4b353a),(0x4b2dbc,0x4b2dbe),(0x4b677c,0x4b6780),(0x4b2028,0x4b202a),(0x4b2de8,0x4b2dea),
            (0x4b30cc,0x4b30d0),(0x4b3da8,0x4b3dac),(0x4b4060,0x4b4064),(0x4b50b4,0x4b50b8),(0x4b4010,0x4b4014))
        if not any(lo<=a and a+n<=hi for lo,hi in ranges):raise RuntimeError(f'demographic write {a:08X}/{n}')

    cpu.hook_add(UC_HOOK_CODE,instruction);cpu.hook_add(UC_HOOK_MEM_WRITE,written)
    result=dict(case=case,fill=f'{fill:02X}',input_sha256=hashlib.sha256(json.dumps(f,sort_keys=True).encode()+priorities+queue+bytes([fill])*0x100).hexdigest())
    try:cpu.emu_start(START,STOP,count=1000000)
    except UcError as error:
        site=cpu.reg_read(UC_X86_REG_EIP)
        expected={24:(0x459552,3,0),25:(0x459583,4,0),26:(0x459b28,19,44),27:(0x459da6,23,44),28:(0x45a249,43,44),29:(0x459da6,23,44)}
        if(error.errno!=UC_ERR_EXCEPTION or expected.get(case)!=(site,crt,feedback) or cpu.reg_read(UC_X86_REG_ECX)!=0 or
           cpu.reg_read(UC_X86_REG_EDX)!=0 or cpu.reg_read(UC_X86_REG_EBP)!=STACK-4 or cpu.reg_read(UC_X86_REG_ESP)!=STACK-0x88):raise
        return dict(result,native_divide_fault=f'{site:08X}',crt_draws=crt,feedback_draws=feedback,stages=stages,notices=notices),None,visited
    if cpu.reg_read(UC_X86_REG_EIP)!=STOP:
        if(case==23 and 0x45a05c<=cpu.reg_read(UC_X86_REG_EIP)<0x45a1b6 and bytes(cpu.mem_read(POP,80))==bytes(80) and
           u32(cpu,0x4b3da8)==1 and crt==20 and feedback==44 and cpu.reg_read(UC_X86_REG_EBP)==STACK-4 and cpu.reg_read(UC_X86_REG_ESP)==STACK-0x88):
            return dict(result,native_instruction_limit=1000000,site=f'{cpu.reg_read(UC_X86_REG_EIP):08X}',crt_draws=crt,feedback_draws=feedback,stages=stages,notices=notices),None,visited
        raise RuntimeError(f'demographic endpoint limit case{case} at {cpu.reg_read(UC_X86_REG_EIP):08X}')
    if(cpu.reg_read(UC_X86_REG_ESP)!=STACK+4 or any(cpu.reg_read(reg)!=value for reg,value in preserved) or u32(cpu,0)!=0xffffffff):
        raise RuntimeError('demographic return/register/SEH restoration')
    output=b''.join(bytes(cpu.mem_read(a,n)) for a,n in ((0x4b3528,4),(0x4b3c14,4),(0x4b3538,2),(0x4b2dbc,2),(NA,16),(NB,16),(QUEUE,72),
        (SCORES,22),(TAXES,22),(QUANTITIES,44),(0x4b2028,2),(0x4b2de8,2),(POP,80),(A,80),(B,80),
        (0x4b30cc,4),(0x4b3da8,4),(0x4b4060,4),(0x4b50b4,4),(0x4b4010,4),(TLS+20,4),(0x4b677c,4)))
    if len(output)!=476 or feedback!=44:raise RuntimeError('demographic output packing/feedback count')
    return dict(result,output_fnv1a=fnv(output),crt_draws=crt,feedback_draws=feedback,stages=stages,notices=notices),output,visited


def run(exe,out):
    exe,out=exe.resolve(),out.resolve();root=Path('work/m1').resolve()
    if not out.is_relative_to(root):raise ValueError('references must stay under work/m1')
    cases=[(c,f) for c in range(CASE_COUNT) for f in FILLS]
    targets=[out/'demographics.json']+[out/f'demographics-{c}-{f:02X}.bin' for c,f in cases]
    if any(p.resolve()==exe or(p.exists() and p.samefile(exe)) for p in targets):raise ValueError('cannot overwrite executable')
    if any(not p.resolve().is_relative_to(root) or p.is_symlink() or(p.exists() and p.stat().st_nlink!=1) for p in targets):raise ValueError('reference targets must be unaliased under work/m1')
    payload=exe.read_bytes()
    if hashlib.sha256(payload).hexdigest()!=HASH:raise ValueError('unsupported executable SHA-256')
    pe=pefile.PE(data=payload);results=[];outputs=[];visited=set();baseline={}
    for case,fill in cases:
        result,output,instructions=execute(pe,case,fill)
        if(result,output,instructions)!=execute(pe,case,fill):raise AssertionError('native repeat differs')
        comparison=(output,result['crt_draws'],result['feedback_draws'],result['stages'],result['notices'],result.get('native_divide_fault'),result.get('native_instruction_limit'),result.get('site'))
        if case in baseline and baseline[case]!=comparison:raise AssertionError('demographic outputs/draws depend on frame fill')
        baseline[case]=comparison;results.append(result);outputs.append(output);visited.update(instructions)
    if([(r['case'],r['fill']) for r in results if 'native_divide_fault' in r]!=[(c,f'{f:02X}') for c in range(24,30) for f in FILLS] or
       [(r['case'],r['fill']) for r in results if 'native_instruction_limit' in r]!=[(23,f'{f:02X}') for f in FILLS] or
       sum(x is not None for x in outputs)!=92):raise AssertionError('unexpected demographic result partition')
    if any(output is None and p.exists() for p,output in zip(targets[1:],outputs)):raise ValueError('stale binary exists for undefined native case')
    out.mkdir(parents=True,exist_ok=True)
    for p,output in zip(targets[1:],outputs):
        if output is not None:p.write_bytes(output)
    targets[0].write_text(json.dumps(dict(exe_sha256=HASH,scope='complete00459429..0045A256 including original RET',
        environment_adapters=['0047F4AB private CRT TLS pointer','mapped SEH chain at FS:0'],environment='CW027F; FDIVflag0; synthetic priorities/queue; explicit frame fills',
        packing='regional44,notice72,industry92,cohort264,feedback4 (476 bytes)',unique_instructions=len(visited),cases=results),indent=2)+'\n',encoding='utf-8')
    print(f'{len(results)} repeated cases, {len(visited)} instructions, {sum(x is not None for x in outputs)} defined outputs; full return/registers/SEH verified')


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--exe',type=Path,required=True);p.add_argument('--out',type=Path,required=True)
    a=p.parse_args();run(a.exe,a.out)
