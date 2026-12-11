"""Native00458EBA..0045911D: actual aging, insertion and conditional CRT draws."""
import argparse
import hashlib
import json
from pathlib import Path
import struct
import capstone
import pefile
from unicorn import UC_HOOK_CODE,UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX,UC_X86_REG_EBP,UC_X86_REG_EIP,UC_X86_REG_ESP
from probe_win32_census_history import machine,fnv,words
from probe_win32_dispatch import HASH,put,u32,resolve
from probe_win32_power import function_instructions
from extract_win32_simulation_tables import notice_priorities,notice_decay_rates

START,END,STACK,TLS=0x458eba,0x45911d,0x2008000,0x2001000
QUEUE,PRIORITY,RATES,COUNTS,GRAPHS=(0x3000000+i*0x1000 for i in range(5))
CASE_COUNT=89


def fixture(case):
    f=dict(seed=case if case<64 else 1,disabled=0,suppressed=0,count=1,mask=31,control=3,
        graph=[50,50,50],share=25,support_b=80,support_a=60,ids=list(range(9)),
        priorities=[6,5,4,3,2,1,0,0x8000,0x7fff],rates=[i%7 for i in range(80)])
    if case==64:f['graph']=[0x80000000]*3
    elif case==65:f['graph']=[0x7fffffff]*3
    elif case==66:f.update(graph=[-1,0,1],share=0xffffffff)
    elif case==67:f.update(graph=[15]*3,share=128)
    elif 68<=case<=75:
        f['support_b']=(0,1,79,80,81,159,160,0xffffffff)[case-68]
        f['support_a']=(0,1,59,60,61,119,120,0xffffffff)[case-68]
    elif case==76:f['count']=0
    elif case==77:f['count']=-1
    elif case==78:f.update(count=32767,mask=0)
    elif case==79:f['mask']=0x8000
    elif case==80:f['mask']=0xffff
    elif case==81:f['disabled']=1
    elif case==82:f.update(disabled=0xffffffff,ids=[0xffff]*9)
    elif case==83:f['suppressed']=1
    elif case==84:f['suppressed']=0xffffffff
    elif case==85:f['priorities']=[0xffff,0x8000,0x7fff,0,1,2,3,0xffff,0x8000]
    elif case==86:f.update(priorities=[10]*9,rates=[0]*80)
    elif case==87:f.update(graph=[0x7fffffff]*3,share=0x80000000,support_b=0xffffffff,support_a=0xffffffff)
    return f


def execute(pe,case,original_priorities=None,original_decays=None):
    f=fixture(case);priorities=[(i*3)%17-8 for i in range(80)]
    if case==88:
        if original_priorities is None or original_decays is None:raise ValueError('original advisory profile requires notice resources')
        priorities=list(original_priorities);f['rates']=list(original_decays)
    cpu=machine(pe);cpu.mem_map(0,0x1000);put(cpu,0,0xffffffff)
    for address in (QUEUE,PRIORITY,RATES,COUNTS,GRAPHS):cpu.mem_map(address,0x1000)
    queue=b''.join(struct.pack('<HH4B',f['ids'][i],f['priorities'][i],50+i,0,1,2)for i in range(9))
    priority_bytes=struct.pack('<80h',*priorities);cpu.mem_write(QUEUE,queue);cpu.mem_write(PRIORITY,priority_bytes)
    cpu.mem_write(RATES,struct.pack('<80H',*f['rates']));cpu.mem_write(GRAPHS,words(f['graph']))
    for address,value in ((0x4b2dc0,QUEUE),(0x4b621c,PRIORITY),(0x4b6220,RATES),(0x4b6b74,f['disabled']),
        (0x4b3914,f['suppressed']),(0x4b30c8,COUNTS),(0x4b5080,GRAPHS),(0x4b5084,GRAPHS+4),(0x4b508c,GRAPHS+8),
        (0x4b31f8,f['share']),(0x4b50b4,f['support_b']),(0x4b4010,f['support_a']),(TLS+20,f['seed'])):put(cpu,address,value)
    put(cpu,COUNTS+0x1ae,f['count'],2);put(cpu,0x4b50e0,f['mask'],2);put(cpu,0x4b2dbc,f['control'],2)
    cpu.reg_write(UC_X86_REG_EBP,STACK);cpu.reg_write(UC_X86_REG_ESP,STACK-0x44)
    decoder=capstone.Cs(capstone.CS_ARCH_X86,capstone.CS_MODE_32)
    block=list(decoder.disasm(pe.get_data(START-0x400000,END-START),START))
    if not block or block[-1].address+block[-1].size!=END:raise ValueError('advisory block boundary')
    allowed={i.address for i in block}
    for entry in (0x479d15,0x469dba,0x46b500):allowed.update(function_instructions(pe,entry))
    for thunk,target in ((0x402ee6,0x469dba),(0x40297d,0x46b500)):
        if resolve(pe,thunk)!=target:raise ValueError('advisory thunk binding')
        allowed.add(thunk)
    visited=set();draws=0;calls=[];lookup_ids=[]
    def instruction(m,a,n,data):
        nonlocal draws
        if a==0x47f4ab:
            sp=m.reg_read(UC_X86_REG_ESP);target=u32(m,sp)
            m.reg_write(UC_X86_REG_EAX,TLS);m.reg_write(UC_X86_REG_ESP,sp+4);m.reg_write(UC_X86_REG_EIP,target);return
        if a not in allowed:raise RuntimeError(f'advisory escape {a:08X}')
        visited.add((a,n))
        if a==0x479d15:draws+=1
        if a==0x469de6:
            index=m.reg_read(UC_X86_REG_EAX)
            if index>=80:raise ValueError('unverified signed advisory decay index')
            lookup_ids.append(index)
        if a==0x46b500:
            sp=m.reg_read(UC_X86_REG_ESP);notice=u32(m,sp+4)&0xffff;parameter=u32(m,sp+8)&255
            if notice>=80:raise ValueError('unverified advisory priority index')
            calls.append([notice,parameter])
    def written(m,access,a,n,value,data):
        if not((STACK-0x800<=a and a+n<=STACK)or(QUEUE<=a and a+n<=QUEUE+56)or(TLS+20<=a and a+n<=TLS+24)or(a==0 and n==4)):
            raise RuntimeError(f'advisory write {a:08X}/{n}')
    cpu.hook_add(UC_HOOK_CODE,instruction);cpu.hook_add(UC_HOOK_MEM_WRITE,written)
    cpu.emu_start(START,END,count=100000)
    if(cpu.reg_read(UC_X86_REG_EIP)!=END or cpu.reg_read(UC_X86_REG_ESP)!=STACK-0x44 or cpu.reg_read(UC_X86_REG_EBP)!=STACK or
        u32(cpu,0)!=0xffffffff or len(lookup_ids)!=(0 if f['disabled'] else 7)):
        raise RuntimeError('advisory endpoint/frame/SEH/aging count')
    output=bytes(cpu.mem_read(QUEUE,72))+bytes(cpu.mem_read(TLS+20,4))
    if output[56:72]!=queue[56:72]:raise RuntimeError('advisory changed inactive notice slots')
    return dict(case=case,input_sha256=hashlib.sha256(json.dumps(f,sort_keys=True).encode()+priority_bytes+queue).hexdigest(),
        output_fnv1a=fnv(output),crt_draws=draws,notices=calls,lookup_ids=lookup_ids),output,visited


def run(exe,out):
    exe,out=exe.resolve(),out.resolve();root=Path('work/m1').resolve()
    if not out.is_relative_to(root):raise ValueError('references must stay under work/m1')
    targets=[out/'advisories.json',out/'advisories.bin']
    if any(p.resolve()==exe or(p.exists()and p.samefile(exe))for p in targets):raise ValueError('cannot overwrite executable')
    if any(not p.resolve().is_relative_to(root)or p.is_symlink()or(p.exists()and p.stat().st_nlink!=1)for p in targets):raise ValueError('reference targets must be unaliased under work/m1')
    payload=exe.read_bytes()
    if hashlib.sha256(payload).hexdigest()!=HASH:raise ValueError('unsupported executable SHA-256')
    priorities,priority_metadata=notice_priorities(exe.parent);decays,decay_metadata=notice_decay_rates(exe.parent)
    if priorities is None or decays is None:raise ValueError('original advisory resources unavailable')
    pe=pefile.PE(data=payload);results=[];outputs=[];visited=set()
    for case in range(CASE_COUNT):
        result,output,instructions=execute(pe,case,priorities,decays)
        if(result,output,instructions)!=execute(pe,case,priorities,decays):raise AssertionError('native advisory repeat differs')
        results.append(result);outputs.append(output);visited.update(instructions)
    reached=sorted({id for result in results for id,_ in result['notices']})
    expected=[1,6,7,8,11,12,13,14,15,16,17,18,19,20,21,61,62,63,64,65,66]
    if reached!=expected:raise AssertionError(f'incomplete advisory notice coverage: {reached}')
    out.mkdir(parents=True,exist_ok=True);targets[1].write_bytes(b''.join(outputs))
    targets[0].write_text(json.dumps(dict(exe_sha256=HASH,scope='advisory block00458EBA..0045911D; unlock/weather excluded',
        environment_adapters=['0047F4AB private CRT TLS pointer','mapped SEH chain at FS:0'],packing='nine8-byte notice records,CRTu32;76 bytes per case',
        original_resources=[priority_metadata,decay_metadata],unique_instructions=len(visited),notice_ids=reached,cases=results),indent=2)+'\n',encoding='utf-8')
    print(f'{len(results)} repeated advisory cases, {len(visited)} instructions, all{len(reached)} reached notice IDs covered')


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--exe',type=Path,required=True);p.add_argument('--out',type=Path,required=True)
    a=p.parse_args();run(a.exe,a.out)
