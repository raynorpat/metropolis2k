"""Original phase21 regional prefix00459429..004597C0, including notice writes.

Only the CRT TLS accessor is adapted. Default priorities/queue are synthetic;
an optional profile supplies verified original resource1004 priorities. Full demographics and
industry/cohort updates after004597C0 are outside this probe.
"""
import argparse
import hashlib
import json
from pathlib import Path
import struct

import capstone
import pefile
from unicorn import UcError,UC_ERR_EXCEPTION,UC_HOOK_CODE,UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX,UC_X86_REG_EIP,UC_X86_REG_ESP,UC_X86_REG_FPCW
from probe_win32_census_history import machine,fnv,words
from probe_win32_dispatch import HASH,put,u32,resolve
from probe_win32_power import function_instructions
from extract_win32_simulation_tables import notice_priorities

START,END,STACK,TLS=0x459429,0x4597c0,0x2008000,0x2001000
QUEUE,PRIORITY,NEIGHBOUR_A,NEIGHBOUR_B=0x3000000,0x3001000,0x3002000,0x3003000
CASE_COUNT=115


def fixture(case):
    f=dict(a=10000,b=10000,control_a=1,control_b=0,seed=1,disabled=0,suppressed=0,
           neighbour_a=[10000,20000,0,5000001],neighbour_b=[3000,5000,98765,3500001])
    if case==1:f.update(a=0,b=0,neighbour_a=[0]*4,neighbour_b=[0]*4)
    elif 2<=case<=7:
        f.update(a=(4999999,5000000,5000001,4999999,5000000,5000001)[case-2],
                 b=(3499999,3500000,3500001,3500001,3500000,3499999)[case-2],control_b=1)
    elif 8<=case<=39:
        f.update(seed=case-8,control_b=(case-8)%4,control_a=2,
                 a=10000+(case-8)*7,b=(case-8)*100000,
                 neighbour_a=[1,999,5000000,5000001],neighbour_b=[1,3499999,3500000,3500001])
    elif case==40:f.update(disabled=1,seed=9)
    elif case==41:f.update(suppressed=1,seed=9)
    elif case==42:f.update(a=0xffffffff,b=0xffffffff,control_b=3,seed=9)
    elif case==43:f.update(control_a=0,seed=9)
    elif case==44:f.update(control_a=0xffff,seed=9)
    elif case==45:f.update(control_a=0x7fff,seed=9)
    elif case==46:f.update(neighbour_a=[0xffffffff]*4,neighbour_b=[0xffffffff]*4,seed=9)
    elif case==47:f.update(neighbour_a=[1]*4,neighbour_b=[0]*4,seed=9)
    elif case==48:f.update(control_a=2,b=0,seed=19)
    elif case==49:f.update(control_a=1,b=0,seed=19)
    elif case==50:f.update(control_a=0,seed=19)
    elif case==51:f.update(control_a=0xffff,seed=19)
    elif case==52:f.update(control_a=0x7fff,seed=19)
    elif 53<=case<=55:
        f=fixture(27)
        if case==54:f['disabled']=1
        if case==55:f['suppressed']=1
    elif case==112:f['seed']=43
    elif case in (113,114):f=fixture(27)
    elif 56<=case<CASE_COUNT:
        f.update(seed=case-24,control_b=case%4,control_a=2)
    return f


def execute(pe,case,original_priorities=None):
    f=fixture(case);cpu=machine(pe);cpu.mem_map(0,0x1000);put(cpu,0,0xffffffff)
    for address in (QUEUE,PRIORITY,NEIGHBOUR_A,NEIGHBOUR_B):cpu.mem_map(address,0x1000)
    priorities=list(original_priorities) if original_priorities is not None else [(i*3)%17-8 for i in range(64)]
    if original_priorities is None:
        if case==53:priorities[7]=priorities[9]=priorities[10]=32767
        if case==113:priorities[9]=9
        if case==114:priorities[9]=-32768
    priority_bytes=struct.pack('<'+str(len(priorities))+'h',*priorities)
    cpu.mem_write(PRIORITY,priority_bytes)
    queue=b''.join(struct.pack('<hh4B',100+i,(8-i)*3,50+i,0,1,2) for i in range(9))
    cpu.mem_write(QUEUE,queue);cpu.mem_write(NEIGHBOUR_A,words(f['neighbour_a']));cpu.mem_write(NEIGHBOUR_B,words(f['neighbour_b']))
    for address,value in ((0x4b3528,f['a']),(0x4b3c14,f['b']),(0x4b3910,NEIGHBOUR_A),
                          (0x4b3404,NEIGHBOUR_B),(0x4b621c,PRIORITY),(0x4b2dc0,QUEUE),
                          (0x4b6b74,f['disabled']),(0x4b3914,f['suppressed']),(TLS+20,f['seed']),(0x4d3b9c,0)):
        put(cpu,address,value)
    put(cpu,0x4b3538,f['control_a'],2);put(cpu,0x4b2dbc,f['control_b'],2)
    cpu.reg_write(UC_X86_REG_ESP,STACK);cpu.reg_write(UC_X86_REG_FPCW,0x027f)
    allowed=function_instructions(pe,0x479d15)|function_instructions(pe,0x47aa40)
    allowed.update(function_instructions(pe,0x46b500))
    decoder=capstone.Cs(capstone.CS_ARCH_X86,capstone.CS_MODE_32)
    prefix=list(decoder.disasm(pe.get_data(START-0x400000,END-START),START))
    if not prefix or prefix[-1].address+prefix[-1].size!=END:raise ValueError('regional instruction boundary')
    allowed.update(i.address for i in prefix)
    if resolve(pe,0x40297d)!=0x46b500:raise ValueError('notice thunk binding')
    allowed.add(0x40297d)
    calls=[];draws=0;shock=False;visited=set()

    def instruction(m,a,n,data):
        nonlocal draws,shock
        if a==0x47f4ab:
            sp=m.reg_read(UC_X86_REG_ESP);target=u32(m,sp)
            m.reg_write(UC_X86_REG_EAX,TLS);m.reg_write(UC_X86_REG_ESP,sp+4);m.reg_write(UC_X86_REG_EIP,target);return
        if a not in allowed:raise RuntimeError(f'regional escape {a:08X}')
        visited.add((a,n))
        if a==0x479d15:draws+=1
        if a==0x45976f:shock=True
        if a==0x46b500:
            sp=m.reg_read(UC_X86_REG_ESP);notice=u32(m,sp+4)&0xffff;parameter=u32(m,sp+8)&255
            if notice not in (7,9,10):raise RuntimeError('unexpected regional notice')
            calls.append([notice,parameter])

    def written(m,access,a,n,value,data):
        ranges=((STACK-0x800,STACK),(QUEUE,QUEUE+72),(NEIGHBOUR_A,NEIGHBOUR_A+16),(NEIGHBOUR_B,NEIGHBOUR_B+16),
                (0x4b3528,0x4b352c),(0x4b3c14,0x4b3c18),(0x4b3538,0x4b353a),(0x4b2dbc,0x4b2dbe),(TLS+20,TLS+24),(0,4))
        if not any(lo<=a and a+n<=hi for lo,hi in ranges):raise RuntimeError(f'regional write {a:08X}/{n}')

    cpu.hook_add(UC_HOOK_CODE,instruction);cpu.hook_add(UC_HOOK_MEM_WRITE,written)
    input_bytes=json.dumps(f,sort_keys=True).encode()+priority_bytes+queue
    result=dict(case=case,input_sha256=hashlib.sha256(input_bytes).hexdigest())
    try:cpu.emu_start(START,END,count=100000)
    except UcError as error:
        address=cpu.reg_read(UC_X86_REG_EIP)
        if error.errno!=UC_ERR_EXCEPTION or address not in (0x459552,0x459583):raise
        return dict(result,native_divide_fault=f'{address:08X}',native_exception='UC_ERR_EXCEPTION',draws=draws,notices=calls),None,visited
    if cpu.reg_read(UC_X86_REG_EIP)!=END or cpu.reg_read(UC_X86_REG_ESP)!=STACK-0x88 or u32(cpu,0)!=0xffffffff:
        raise RuntimeError('regional bounds/SEH restoration')
    output=b''.join(bytes(cpu.mem_read(a,n)) for a,n in ((0x4b3528,4),(0x4b3c14,4),(0x4b3538,2),(0x4b2dbc,2),
                   (NEIGHBOUR_A,16),(NEIGHBOUR_B,16),(TLS+20,4),(QUEUE,72)))
    return dict(result,draws=draws,notices=calls,shock=shock,output_fnv1a=fnv(output),
                regional=[u32(cpu,0x4b3528),u32(cpu,0x4b3c14)],
                controls=[int.from_bytes(cpu.mem_read(a,2),'little') for a in (0x4b3538,0x4b2dbc)]),output,visited


def run(exe,out,use_original_priorities=False):
    exe,out=exe.resolve(),out.resolve();root=Path('work/m1').resolve()
    if not out.is_relative_to(root):raise ValueError('references must stay under work/m1')
    targets=[out/'regional.json']+[out/f'regional-{i}.bin' for i in range(CASE_COUNT)]
    if any(p.resolve()==exe or (p.exists() and p.samefile(exe)) for p in targets):raise ValueError('cannot overwrite executable')
    if any(not p.resolve().is_relative_to(root) or p.is_symlink() or (p.exists() and p.stat().st_nlink!=1) for p in targets):
        raise ValueError('reference targets must be unaliased under work/m1')
    payload=exe.read_bytes()
    if hashlib.sha256(payload).hexdigest()!=HASH:raise ValueError('unsupported executable SHA-256')
    priorities=priority_metadata=None
    if use_original_priorities:
        priorities,priority_metadata=notice_priorities(exe.parent)
        if priorities is None:raise ValueError('original DATA_USA priorities unavailable')
    pe=pefile.PE(data=payload);results=[];outputs=[];visited=set()
    for case in range(CASE_COUNT):
        result,output,instructions=execute(pe,case,priorities)
        if (result,output,instructions)!=execute(pe,case,priorities):raise AssertionError('native repeat differs')
        results.append(result);outputs.append(output);visited.update(instructions)
    # A stale defined-output file must not masquerade as a newly observed fault.
    # Reject before touching any existing reference rather than deleting it.
    if any(output is None and p.exists() for p,output in zip(targets[1:],outputs)):
        raise ValueError('stale binary exists for an undefined native case')
    out.mkdir(parents=True,exist_ok=True)
    for p,output in zip(targets[1:],outputs):
        if output is not None:p.write_bytes(output)
    targets[0].write_text(json.dumps(dict(exe_sha256=HASH,scope='regional prefix00459429..004597C0; actual notice queue0046B500',
        environment_adapters=['0047F4AB private CRT TLS pointer','mapped SEH chain at FS:0'],
        supplied_inputs=('original resource1004 priorities; ' if use_original_priorities else 'synthetic priorities; ')+
                        'synthetic queue,regional quantities,controls,neighbours,CRT; CW027F/FDIVflag0',
        original_priority_metadata=priority_metadata,
        packing='A/Bu32,controlA/Bu16,neighbourA4u32,neighbourB4u32,CRTu32,notice9x8 bytes (120 bytes)',
        unique_instructions=len(visited),cases=results),indent=2)+'\n',encoding='utf-8')
    print(f'{len(results)} repeated cases, {len(visited)} instructions; {sum(x is not None for x in outputs)} defined outputs')


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--exe',type=Path,required=True);p.add_argument('--out',type=Path,required=True)
    p.add_argument('--original-priorities',action='store_true',help='use hash-verified original DATA_USA resource1004 rather than synthetic priorities')
    a=p.parse_args();run(a.exe,a.out,a.original_priorities)
