"""Native signed-year unlock scan plus full numeric availability refresh.

Actual setter004353DD executes, including mask5 bit4. Only its toolbar/menu
presentation leaves and CRT TLS/SEH environment are adapted explicitly.
"""
import argparse
import hashlib
import json
from pathlib import Path
import struct
import capstone
import pefile
from unicorn import UC_HOOK_CODE,UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX,UC_X86_REG_ECX,UC_X86_REG_ESI,UC_X86_REG_EBP,UC_X86_REG_EIP,UC_X86_REG_ESP
from probe_win32_census_history import machine,fnv,words
from probe_win32_dispatch import HASH,put,u32,resolve
from probe_win32_power import function_instructions
from extract_win32_simulation_tables import notice_priorities

START,END,STACK,TLS=0x45911d,0x459181,0x2008000,0x2001000
QUEUE,PRIORITY,UI=0x3000000,0x3001000,0x3004000
SEEDS=(3,1,6,4,9,2,0,10)
CASE_COUNT=54


def fixture(case):
    f=dict(base=1950,elapsed=34,seed=3,years=[2100]*17,policy=0,special=0,milestone=0,mask5=0x12345678,
        disabled=0,suppressed=0,priorities=[6,5,4,3,2,1,0,0x8000,0x7fff])
    f['years'][0]=1984
    if case<8:f['seed']=SEEDS[case]
    elif case<25:f['years']=[2100]*17;f['years'][case-8]=1984
    elif case==25:f['years']=[0]*17
    elif case==26:f['years']=[2100]*17
    elif case==27:f['years'][0]=-1
    elif case==28:f.update(base=-32768,elapsed=-32768,years=[-32768]*17)
    elif case==29:f.update(base=32767,elapsed=32767,years=[32767]*17)
    elif case==30:f.update(base=1900,elapsed=-1,years=[1900]*16+[-1])
    elif 31<=case<=38:
        f.update(milestone=(5,6,65535,32768,32767,6,6,6)[case-31],mask5=(0,0,0,0,0,1,16,0xffffffff)[case-31],years=[2100]*17)
        f['years'][12]=0;f['years'][13]=1984
    elif case==39:f.update(milestone=6,mask5=0)
    elif case==40:f['disabled']=1
    elif case==41:f['suppressed']=1
    elif case==43:f['policy']=0x20000;f['years'][1]=0
    elif 44<=case<=47:f['special']=(2,3,4,255)[case-44]
    elif case==48:f.update(milestone=6,mask5=0x80000000);f['years'][12]=0
    elif case==49:f['priorities']=[0xffff,0x8000,0x7fff,0,1,2,3,0xffff,0x8000]
    elif case in (50,51):
        f.update(milestone=32768 if case==50 else 6,mask5=0,years=[2100]*17)
        for i in range(12,16):f['years'][i]=0
        f['years'][16]=1984
    elif case==52:f.update(base=0,elapsed=0,years=[-1]*17)
    elif case==53:f.update(seed=0,years=[-32768]*17)
    return f


def execute(pe,case,original=None):
    f=fixture(case);cpu=machine(pe);cpu.mem_map(0,0x1000);put(cpu,0,0xffffffff)
    for address in (QUEUE,PRIORITY):cpu.mem_map(address,0x1000)
    priorities=list(original) if case==42 and original is not None else [(i*3)%17-8 for i in range(80)]
    if case==42 and original is None:raise ValueError('original unlock profile requires priorities')
    queue=b''.join(struct.pack('<HH4B',i,f['priorities'][i],50+i,0,1,2)for i in range(9))
    priority_bytes=struct.pack('<80h',*priorities);cpu.mem_write(QUEUE,queue);cpu.mem_write(PRIORITY,priority_bytes)
    cpu.mem_write(0x4b4030,struct.pack('<17h',*f['years']));cpu.mem_write(0x4d18a0,words([f['mask5'] if i==5 else 0xa5a5a5a5 for i in range(18)]))
    for address,value in ((0x4b2dc0,QUEUE),(0x4b621c,PRIORITY),(0x4b6b74,f['disabled']),(0x4b3914,f['suppressed']),
                          (0x4b3640,f['policy']),(0x4b6a8c,UI),(TLS+20,f['seed'])):put(cpu,address,value)
    for address,value in ((0x4b31f4,f['base']),(0x4b3c20,f['elapsed']),(0x4b3c10,f['milestone']),
                          (0x4d1d18,0x5a5a),(0x4b672c,0x6b6b)):put(cpu,address,value,2)
    put(cpu,0x4b50e4,f['special'],1)
    cpu.reg_write(UC_X86_REG_EBP,STACK);cpu.reg_write(UC_X86_REG_ESP,STACK-0x44)
    decoder=capstone.Cs(capstone.CS_ARCH_X86,capstone.CS_MODE_32)
    block=list(decoder.disasm(pe.get_data(START-0x400000,END-START),START))
    if not block or block[-1].address+block[-1].size!=END:raise ValueError('unlock boundary')
    allowed={i.address for i in block}
    for entry in (0x479d15,0x46b500,0x45a5e2,0x4353dd):allowed.update(function_instructions(pe,entry))
    for thunk,target in ((0x40297d,0x46b500),(0x402487,0x45a5e2),(0x401640,0x4353dd),(0x40169f,0x406d3c),(0x4012f8,0x406d93)):
        if resolve(pe,thunk)!=target:raise ValueError('unlock thunk binding')
        allowed.add(thunk)
    visited=set();draws=0;calls=[];ui=[];unlocked=None
    def instruction(m,a,n,data):
        nonlocal draws,unlocked
        if a==0x47f4ab:
            sp=m.reg_read(UC_X86_REG_ESP);target=u32(m,sp)
            m.reg_write(UC_X86_REG_EAX,TLS);m.reg_write(UC_X86_REG_ESP,sp+4);m.reg_write(UC_X86_REG_EIP,target);return
        if a in (0x406d3c,0x406d93):
            sp=m.reg_read(UC_X86_REG_ESP);target=u32(m,sp)
            if m.reg_read(UC_X86_REG_ECX)!=UI:raise RuntimeError('unexpected unlock UI object')
            if a==0x406d3c:
                if target!=0x435455 or u32(m,sp+4)!=5:raise RuntimeError('unexpected toolbar presentation request')
                ui.append(['toolbar',5]);adjust=8
            else:
                if target not in (0x435462,0x45a6e5):raise RuntimeError('unexpected menu presentation request')
                ui.append(['menu']);adjust=4
            m.reg_write(UC_X86_REG_ESP,sp+adjust);m.reg_write(UC_X86_REG_EIP,target);return
        if a not in allowed:raise RuntimeError(f'unlock escape {a:08X}')
        visited.add((a,n))
        if a==0x479d15:draws+=1
        if a==0x46b500:
            sp=m.reg_read(UC_X86_REG_ESP);id=u32(m,sp+4)&65535;parameter=u32(m,sp+8)&255
            if id not in (4,5):raise RuntimeError('unexpected unlock notice')
            calls.append([id,parameter])
        if a==0x45916f:
            index=m.reg_read(UC_X86_REG_ESI)
            if unlocked is not None or index>=17:raise RuntimeError('unexpected multiple unlocks')
            unlocked=index
    def written(m,access,a,n,value,data):
        ranges=((STACK-0x800,STACK),(QUEUE,QUEUE+56),(TLS+20,TLS+24),(0,4),(0x4b4030,0x4b4052),
                (0x4d18a0,0x4d18e8),(0x4d1d18,0x4d1d1a),(0x4b672c,0x4b672e))
        if not any(lo<=a and a+n<=hi for lo,hi in ranges):raise RuntimeError(f'unlock write {a:08X}/{n}')
    cpu.hook_add(UC_HOOK_CODE,instruction);cpu.hook_add(UC_HOOK_MEM_WRITE,written)
    cpu.emu_start(START,END,count=100000)
    if(cpu.reg_read(UC_X86_REG_EIP)!=END or cpu.reg_read(UC_X86_REG_ESP)!=STACK-0x44 or
       cpu.reg_read(UC_X86_REG_EBP)!=STACK or u32(cpu,0)!=0xffffffff or draws!=1):raise RuntimeError('unlock endpoint/frame/SEH/draw count')
    if(len(calls)!=(unlocked is not None)or(bool(ui)!=(unlocked is not None))):raise RuntimeError('unlock notice/refresh correspondence')
    menus=ui.count(['menu']);toolbar=['toolbar',5]in ui
    if ui not in ([],[['menu']],[['menu'],['menu']],[['toolbar',5],['menu'],['menu']]):raise RuntimeError('unlock presentation order')
    output=b''.join(bytes(cpu.mem_read(a,n))for a,n in ((0x4b4030,34),(0x4d18a0,72),(0x4d1d18,2),(0x4b672c,2),(QUEUE,72),(TLS+20,4)))
    output+=struct.pack('<IBh',menus,toolbar,-1 if unlocked is None else unlocked)
    if len(output)!=193 or output[166:182]!=queue[56:72]:raise RuntimeError('unlock packing/inactive notices')
    return dict(case=case,input_sha256=hashlib.sha256(json.dumps(f,sort_keys=True).encode()+queue+priority_bytes).hexdigest(),
                output_fnv1a=fnv(output),crt_draws=draws,unlocked_index=unlocked,notices=calls,presentation=ui),output,visited


def run(exe,out):
    exe,out=exe.resolve(),out.resolve();root=Path('work/m1').resolve()
    if not out.is_relative_to(root):raise ValueError('references must stay under work/m1')
    targets=[out/'unlocks.json',out/'unlocks.bin']
    if any(p.resolve()==exe or(p.exists()and p.samefile(exe))for p in targets):raise ValueError('cannot overwrite executable')
    if any(not p.resolve().is_relative_to(root)or p.is_symlink()or(p.exists()and p.stat().st_nlink!=1)for p in targets):raise ValueError('reference targets must be unaliased under work/m1')
    payload=exe.read_bytes()
    if hashlib.sha256(payload).hexdigest()!=HASH:raise ValueError('unsupported executable SHA-256')
    priorities,metadata=notice_priorities(exe.parent)
    if priorities is None:raise ValueError('original unlock priorities unavailable')
    pe=pefile.PE(data=payload);results=[];outputs=[];visited=set()
    for case in range(CASE_COUNT):
        result,output,instructions=execute(pe,case,priorities)
        if(result,output,instructions)!=execute(pe,case,priorities):raise AssertionError('native unlock repeat differs')
        results.append(result);outputs.append(output);visited.update(instructions)
    if sorted({r['unlocked_index']for r in results if r['unlocked_index']is not None})!=list(range(17)):raise AssertionError('incomplete unlock index coverage')
    out.mkdir(parents=True,exist_ok=True);targets[1].write_bytes(b''.join(outputs))
    targets[0].write_text(json.dumps(dict(exe_sha256=HASH,scope='unlock0045911D..00459181 plus numeric0045A5E2/004353DD',
        environment_adapters=['0047F4AB private CRT TLS pointer','mapped SEH chain at FS:0','00406D3C toolbar marking request','00406D93 menu presentation request'],
        packing='years34,masks72,additional2,groups2,notices72,CRT4,menus4,toolbar1,index2 (193 bytes)',original_priorities=metadata,
        unique_instructions=len(visited),cases=results),indent=2)+'\n',encoding='utf-8')
    print(f'{len(results)} repeated unlock cases, {len(visited)} instructions; all17 indices, signed dates and numeric mask5 setter verified')


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--exe',type=Path,required=True);p.add_argument('--out',type=Path,required=True)
    a=p.parse_args();run(a.exe,a.out)
