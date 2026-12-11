"""Original004623EE advisory prefix through004626D1, including actual notice insertion.

CString load/clear are captured as status-text intents; CRT TLS is adapted.
Status refresh and random-event selection after the cut are not executed.
"""
import argparse
import hashlib
import json
from pathlib import Path
import struct

import capstone
import pefile
from unicorn import UC_HOOK_CODE,UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX,UC_X86_REG_ECX,UC_X86_REG_EIP,UC_X86_REG_ESI,UC_X86_REG_ESP
from probe_win32_census_history import machine,fnv,words
from probe_win32_dispatch import HASH,put,u32,resolve
from probe_win32_power import function_instructions

START,END,STACK,TLS=0x4623ee,0x4626d1,0x2008000,0x2001000
COUNTS,ACCOUNTS,QUEUE,PRIORITY=0x3000000,0x3010000,0x3020000,0x3030000
FILLS=(0,0x5a,0xa5,0xff)
CASE_COUNT=128


def fixture(case):
    f=dict(weather=0,power=0,water=0,population=10000,feedback=0,connections=0,marked=0,
        support_a=0,support_b=0,mask=0,seed=7,disabled=0,suppressed=0,counts=[0]*256,accounts=[0]*16)
    c,a=f['counts'],f['accounts'];a[10]=1000
    for i in (0xd1,0xd2,0xd3,0xd6):c[i]=9
    if case==1:f['power']=99
    elif case==2:a[10]=0
    elif case==3:f['population']=999
    elif case==4:c[0xd2]=0
    elif case==5:c[0xd3]=0
    elif case==6:f['water']=99
    elif case==7:f['population']=2999
    elif case==8:c[0xd1]=0
    elif case==9:c[0xd6]=0
    elif case==10:f['population']=7999
    elif case in (11,12):a[2]=1000000;f['support_a']=case==11
    elif case in (13,14):a[1]=1000000;f['mask']=2 if case==13 else 0
    elif 15<=case<=18:a[0]=1000000;f['seed']=(3,1,0,4)[case-15]
    elif 19<=case<=21:f['weather']=case-10
    elif 22<=case<=33:f['population']=(0,999,1000,2999,3000,7999,8000,19999,20000,24999,25000,0xffffffff)[case-22]
    elif 34<=case<=39:f['feedback']=(0x7fffffff,0x80000000,0xffffffff,11,12,13)[case-34]
    elif 40<=case<=89:
        family,value=divmod(case-40,5)
        c[(0xe9,0xed,0xd2,0xd8,0xd3,0xd1,0xd6,0xe0,0xdd,0xda)[family]]=(-32768,-9,-1,8,32767)[value]
    elif 90<=case<=116:
        family,value=divmod(case-90,9);amount,feedback=divmod(value,3)
        a[(2,1,0)[family]]=(-2147483648,2147483647,0)[amount]
        f['feedback']=(0,0x80000000,0x7fffffff)[feedback]
        if family>0:c[0xe0]=32767;f['connections']=65535
        if family>1:c[0xdd]=c[0xde]=32767;f['marked']=65535
    elif case==117:c[0xe0]=-32768;f['connections']=65535;a[2]=1000000
    elif case==118:c[0xdd]=c[0xde]=-32768;f['marked']=65535
    elif case in (119,120):a[1]=1000000;f['mask']=0xffffffff if case==119 else 0x80000000
    elif case==121:a[2]=1000000;f['support_b']=0x80000000
    elif case==122:f['power']=0xffffffff
    elif case==123:f['water']=0xffffffff
    elif case in (124,125):a[0]=1000000;f['seed']=3;f['disabled'if case==124 else'suppressed']=0x80000000
    elif case==126:a[0]=1000000;f['seed']=3
    elif case==127:f['weather']=10
    return f


def execute(pe,case,fill):
    f=fixture(case);cpu=machine(pe);cpu.mem_map(0,0x1000);put(cpu,0,0xffffffff)
    for base in (COUNTS,ACCOUNTS,QUEUE,PRIORITY):cpu.mem_map(base,0x1000)
    for address,value,size in ((0x4b400c,f['weather'],1),(0x4b3650,f['power'],4),(0x4b50b8,f['water'],4),
        (0x4b3674,f['population'],4),(0x4b20c4,f['feedback'],4),(0x4b2ff0,f['connections'],2),
        (0x4b50d8,f['marked'],2),(0x4b20c0,f['support_a'],4),(0x4b3ff8,f['support_b'],4),
        (0x4d18c0,f['mask'],4),(TLS+20,f['seed'],4),(0x4b6b74,f['disabled'],4),(0x4b3914,f['suppressed'],4),
        (0x4b30c8,COUNTS,4),(0x4b50cc,ACCOUNTS,4),(0x4b2dc0,QUEUE,4),(0x4b621c,PRIORITY,4)):
        put(cpu,address,value,size)
    cpu.mem_write(0x4b400d,bytes([fill])*3) # Adjacent-byte canaries for weather's byte read.
    cpu.mem_write(COUNTS,struct.pack('<256h',*f['counts']))
    for i,v in enumerate(f['accounts']):put(cpu,ACCOUNTS+i*112+96,v)
    priorities=[0 if case==126 else(i*7)%31-15 for i in range(80)]
    queue=b''.join(struct.pack('<HH4B',100+i,(8-i)*3,50+i,0,1,2)for i in range(9))
    cpu.mem_write(PRIORITY,struct.pack('<80h',*priorities));cpu.mem_write(QUEUE,queue)
    if case!=127:
        cpu.mem_write(0x4d1748,words([0x4000+i for i in range(15)]))
        cpu.mem_write(0x4d1788,words([0x5000+i for i in range(3)]))
    resource_bytes=bytes(cpu.mem_read(0x4d1748,60))+bytes(cpu.mem_read(0x4d1788,12))
    packet=struct.pack('<BIIIIHHIIIIII',f['weather'],f['power'],f['water'],f['population'],f['feedback'],
        f['connections'],f['marked'],f['support_a'],f['support_b'],f['mask'],f['seed'],f['disabled'],f['suppressed'])
    packet+=struct.pack('<256h',*f['counts'])+words(f['accounts'])+resource_bytes+struct.pack('<80h',*priorities)+queue
    cpu.mem_write(STACK-0x2000,bytes([fill])*0x2000);cpu.reg_write(UC_X86_REG_ESP,STACK)
    decoder=capstone.Cs(capstone.CS_ARCH_X86,capstone.CS_MODE_32)
    allowed={i.address for i in decoder.disasm(pe.get_data(START-0x400000,END-START),START)}
    for entry in (0x479d15,0x46b500):allowed.update(function_instructions(pe,entry))
    if resolve(pe,0x40297d)!=0x46b500:raise ValueError('notice thunk binding')
    allowed.add(0x40297d);visited=set();draws=0;resource=None;status_calls=0;notice_ids=[]
    def instruction(m,address,size,data):
        nonlocal draws,resource,status_calls
        if address in (0x48fcb0,0x48f4f2,0x47f4ab):
            sp=m.reg_read(UC_X86_REG_ESP);ret=u32(m,sp)
            if address==0x47f4ab:result=TLS;adjust=4
            else:
                if m.reg_read(UC_X86_REG_ECX)!=0x4b3dc0:raise RuntimeError('unexpected string receiver')
                status_calls+=1
                resource=u32(m,sp+4)if address==0x48fcb0 else None
                result=1;adjust=8 if address==0x48fcb0 else 4
            m.reg_write(UC_X86_REG_EAX,result);m.reg_write(UC_X86_REG_ESP,sp+adjust);m.reg_write(UC_X86_REG_EIP,ret);return
        if address not in allowed:raise RuntimeError(f'city-advice escape {address:08X}')
        visited.add(address)
        if address==0x479d15:draws+=1
        if address==0x46b500:
            sp=m.reg_read(UC_X86_REG_ESP);identifier=u32(m,sp+4)&65535
            if not 46<=identifier<=60 or u32(m,sp+8)!=0:raise RuntimeError('unexpected city-advice notice')
            notice_ids.append(identifier)
    def written(m,access,address,size,value,data):
        if not((STACK-0x2000<=address and address+size<=STACK)or(QUEUE<=address and address+size<=QUEUE+56)or
            (TLS+20<=address and address+size<=TLS+24)or(address==0 and size==4)):
            raise RuntimeError(f'city-advice write {address:08X}/{size}')
    cpu.hook_add(UC_HOOK_CODE,instruction);cpu.hook_add(UC_HOOK_MEM_WRITE,written)
    cpu.emu_start(START,END,count=100000)
    if cpu.reg_read(UC_X86_REG_EIP)!=END or cpu.reg_read(UC_X86_REG_ESP)!=STACK-24 or u32(cpu,0)!=0xffffffff:
        raise RuntimeError('city-advice frame/SEH boundary')
    if status_calls!=1:raise RuntimeError('city-advice must load or explicitly clear status exactly once')
    code=cpu.reg_read(UC_X86_REG_ESI)&65535
    code=code-65536 if code>=32768 else code-46
    output=struct.pack('<IIhBI',u32(cpu,TLS+20),draws,code,resource is not None,resource or 0)+bytes(cpu.mem_read(QUEUE,72))
    return dict(case=case,input_fnv1a=fnv(packet),output_fnv1a=fnv(output),code=code,crt_draws=draws,
        status_action='load'if resource is not None else'clear',notices=notice_ids),output,visited


def run(exe,out):
    exe,out=exe.resolve(),out.resolve();root=Path('work/m1').resolve();targets=[out/'city-advice.json',out/'city-advice.bin']
    if not out.is_relative_to(root)or any(not p.resolve().is_relative_to(root)or p.is_symlink()or(p.exists()and p.stat().st_nlink!=1)for p in targets):
        raise ValueError('unaliased outputs must stay under work/m1')
    if any(p==exe or(p.exists()and p.samefile(exe))for p in targets):raise ValueError('source overwrite')
    raw=exe.read_bytes()
    if hashlib.sha256(raw).hexdigest()!=HASH:raise ValueError('unsupported PE SHA256')
    pe=pefile.PE(data=raw);rows=[];packets=[];visited=set()
    for case in range(CASE_COUNT):
        baseline=None
        for fill in FILLS:
            row,packet,seen=execute(pe,case,fill);again,repeated,_=execute(pe,case,fill)
            if row!=again or packet!=repeated or(baseline is not None and baseline!=packet):raise RuntimeError('unstable city-advice prefix')
            baseline=packet;rows.append(dict(row,fill=fill));packets.append(packet);visited.update(seen)
        if case%32==31:print(f'Captured{case+1} city-advice profiles',flush=True)
    if sorted({r['code']for r in rows})!=list(range(-2,15)):raise RuntimeError('incomplete city-advice branch coverage')
    out.mkdir(parents=True,exist_ok=True);targets[1].write_bytes(b''.join(packets))
    targets[0].write_text(json.dumps(dict(exe_sha256=HASH,scope=__doc__,cases=rows,unique_instructions=len(visited),
        combined_fnv1a=fnv(b''.join(packets))),indent=2)+'\n',encoding='utf-8')
    print(f'{len(rows)} repeated city-advice cases; {len(visited)} instructions; FNV{fnv(b"".join(packets))}')


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--exe',type=Path,required=True);parser.add_argument('--out',type=Path,required=True)
    args=parser.parse_args();run(args.exe,args.out)
