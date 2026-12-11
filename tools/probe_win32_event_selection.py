"""Execute004626DD event-selection tail through its common epilogue004629FD.

Original CRT/feedback/coordinate helpers execute; only CRT TLS is adapted.
Read-before-write coordinate scratch and reached native divide faults are
reported separately, without inventing canonical outputs for undefined paths.
"""
import argparse
import hashlib
import json
from pathlib import Path
import struct

import capstone
import pefile
from unicorn import UcError,UC_ERR_EXCEPTION,UC_HOOK_CODE,UC_HOOK_MEM_READ,UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX,UC_X86_REG_EIP,UC_X86_REG_ESP
from probe_win32_census_history import machine,fnv,words
from probe_win32_dispatch import HASH,put,u32,resolve
from probe_win32_power import function_instructions

START,END,STACK,TLS=0x4626dd,0x4629fd,0x2008000,0x2001000
COUNTS,ACCOUNTS,POLLUTION=0x3000000,0x3010000,0x3020000
TYPE_SEEDS=(35,23,17,5,6,0,28,22,10,4,32,20,8,2,3,37,25,13,1)
FILLS=(0,0x5a,0xa5,0xff)
CASE_COUNT=122


def fixture(case):
    f=dict(crt=TYPE_SEEDS[case]if case<19 else TYPE_SEEDS[6],feedback=0,steps=1000000,
        x=0x12345678,y=-987654321,suppressed=0,pending=0,difficulty=0,divisors=[1]*4,
        weather=9,eligibility=255,population=50000,abandonment=10,support_a=1,support_b=1,
        centre_x=64,centre_y=64,count_cb=1,count_cd=1,count_dd=1,amount=10000,plane=0,original=False)
    def kind(k):f['crt']=TYPE_SEEDS[k]
    if case==19:f.update(suppressed=0x80000000,difficulty=65535)
    elif case==20:f.update(pending=0x8000,difficulty=32768)
    elif case in (21,22,23):f.update(steps=(24,49,50)[case-21],divisors=[2]*4)
    elif case==24:f.update(steps=0,divisors=[0]*4)
    elif case==25:f.update(steps=-25,divisors=[0]*4)
    elif case==26:f.update(steps=0,divisors=[-1]*4)
    elif case==27:f['divisors']=[-32768]*4
    elif case==28:f.update(difficulty=1,divisors=[2,1,3,4])
    elif case==29:f.update(difficulty=2,divisors=[2,3,1,4])
    elif 30<=case<=38:
        f.update(weather=11 if case in (33,34,35,38)else 10,divisors=[100]*4,
            crt=54 if case in(30,32,33)else 146 if case in(31,34)else 662)
        if case in (32,37,38):f['support_a']=0
        if case==38:f['support_b']=0
    elif case==39:f.update(pending=65535,difficulty=65535)
    elif 40<=case<=45:
        kind(1);s=f['crt']
        for _ in range(3):s=(s*0x343fd+0x269ec3)&0xffffffff
        threshold=(((s>>16)&32767)&127)+127
        f['eligibility']=(126,255,threshold-1,threshold,threshold+1,255)[case-40]
        if case==45:f['crt']|=0x80000000
    elif 46<=case<=49:
        kind(2);f['weather']=2 if case==46 else 3
        if case>=47:f.update(support_a=0,support_b=0)
        if case==48:f['support_b']=0x80000000
        if case==49:f['support_a']=0x80000000
    elif 50<=case<=57:
        kind(3)
        if case<=55:
            f['abandonment']=(9,10,10,0x7fffffff,0x80000000,0xffffffff)[case-50]
            f['eligibility']=169 if case==51 else 170 if case==52 else 255
        else:f.update(centre_x=32767 if case==56 else -32768,centre_y=-32768 if case==56 else 32767)
    elif 58<=case<=69:
        kind(4)
        if case<=63:f['plane']=(1,2,3,4,5,6)[case-58]
        elif case in(64,65):f['feedback']=1 if case==64 else 32768
        elif case in(66,67,68):f.update(plane=7 if case!=67 else 8,feedback=1)
        else:f.update(plane=6,feedback=16390)
    elif 70<=case<=73:f['crt']=(2472,1521,2493,1521)[case-70]
    elif case in(74,75):kind(7);f['weather']=7 if case==74 else 8
    elif 76<=case<=79:
        kind(8)
        if case<78:f['population']=44999 if case==76 else 45000
        else:f['centre_x']=f['centre_y']=32767 if case==78 else-32768
    elif case in(80,81):kind(9);f['count_cb']=0 if case==80 else-1
    elif case in(82,83):kind(10);f['count_cd']=0 if case==82 else-32768
    elif 84<=case<=88:
        kind(13);f['population']=29999 if case==84 else 0xffffffff if case==88 else 30000
        f['abandonment']=9 if case==85 else 10;f['eligibility']=169 if case==86 else 170
    elif 89<=case<=91:
        kind(14);f['weather']=8 if case==89 else 9
        if case==91:f.update(support_a=0,support_b=0)
    elif 92<=case<=95:kind(15);f['amount']=(9999,10000,-2147483648,2147483647)[case-92]
    elif 96<=case<=98:
        kind(16);f['weather']=7 if case==96 else 8;f['support_a']=0x80000000 if case==98 else 0
    elif 99<=case<=101:kind(18);f['count_dd']=(0,-1,-32768)[case-99]
    elif case==102:f.update(pending=32768,suppressed=0xffffffff,difficulty=65535)
    elif case in(103,104):f.update(difficulty=2,divisors=[1,1,0,1],steps=0 if case==103 else-25)
    elif case==105:f['steps']=-2147483648
    elif 106<=case<=108:f.update(divisors=[32767]*4,steps=(2147483647,25*32767-1,25*32767)[case-106])
    elif case==109:f.update(divisors=[-32768]*4,weather=10)
    elif 110<=case<=115:
        kind(4);f.update(feedback=(65535,65535,32767,32768,61440,0)[case-110],plane=0 if case==111 else 8 if case==112 else 7)
    elif case==116:kind(14);f['weather']=255
    elif case==121:f.update(difficulty=3,divisors=[2,3,4,1])
    elif case>=117:f.update(difficulty=case-117,original=True,steps=2147483647)
    return f


def plane(variant):
    data=bytearray(4096)
    if variant==0:data[10*64+20]=200;data[30*64+40]=220
    elif variant in(2,3):data[10*64+20]=149 if variant==2 else 150
    elif variant==4:data[10*64+20]=data[30*64+40]=200
    elif variant in(5,6):data[0 if variant==5 else 4095]=255
    elif variant==7:data=bytearray(150+(x*7+y*11)%106 for x in range(64)for y in range(64))
    elif variant==8:data=bytearray([255]*4096)
    return data


class UndefinedScratch(Exception):pass


def execute(pe,case,fill):
    f=fixture(case);cpu=machine(pe)
    for address in(COUNTS,ACCOUNTS,POLLUTION):cpu.mem_map(address,0x10000)
    cpu.mem_write(0x4b3428,words([POLLUTION+x*64 for x in range(64)]));pollution=plane(f['plane']);cpu.mem_write(POLLUTION,bytes(pollution))
    for address,value,size in ((0x4b50d4,f['suppressed'],4),(0x4b3020,f['pending'],2),(0x4b4004,f['difficulty'],2),
        (0x4b3a04,f['steps'],4),(0x4b3658,f['x'],4),(0x4b365c,f['y'],4),(TLS+20,f['crt'],4),
        (0x4b677c,f['feedback'],4),(0x4b400c,f['weather'],1),(0x4b39e0,f['eligibility'],1),
        (0x4b3674,f['population'],4),(0x4b31f8,f['abandonment'],4),(0x4b20c0,f['support_a'],4),(0x4b3ff8,f['support_b'],4),
        (0x4b4058,f['centre_x'],2),(0x4b405c,f['centre_y'],2),(0x4b30c8,COUNTS,4),(0x4b50cc,ACCOUNTS,4),
        (COUNTS+0x196,f['count_cb'],2),(COUNTS+0x19a,f['count_cd'],2),(COUNTS+0x1ba,f['count_dd'],2),
        (ACCOUNTS+0x140,f['amount'],4)):
        put(cpu,address,value,size)
    for address,size in((0x4b3022,2),(0x4b400d,3),(0x4b39e1,3)):
        cpu.mem_write(address,bytes([fill])*size)
    put(cpu,0x4b2ae8,fill*0x01010101) # Active-event state is not a selection gate here.
    if not f['original']:cpu.mem_write(0x4d1798,struct.pack('<4h',*f['divisors']))
    divisor_bytes=bytes(cpu.mem_read(0x4d1798,8))
    packet=words([f['suppressed']])+struct.pack('<HHi2iIH2B4I5hi',f['pending'],f['difficulty'],f['steps'],f['x'],f['y'],
        f['crt'],f['feedback'],f['weather'],f['eligibility'],f['population'],f['abandonment'],f['support_a'],f['support_b'],
        f['centre_x'],f['centre_y'],f['count_cb'],f['count_cd'],f['count_dd'],f['amount'])+divisor_bytes+pollution
    cpu.mem_write(STACK-0x2000,bytes([fill])*0x2000);cpu.reg_write(UC_X86_REG_ESP,STACK-24)
    decoder=capstone.Cs(capstone.CS_ARCH_X86,capstone.CS_MODE_32)
    allowed={i.address for i in decoder.disasm(pe.get_data(START-0x400000,0x462ae9-START),START)}
    for entry in(0x479d15,0x46f51f,0x423a11):allowed.update(function_instructions(pe,entry))
    for thunk,target in((0x401d2a,0x46f51f),(0x40171c,0x423a11)):
        if resolve(pe,thunk)!=target:raise ValueError('event helper binding')
        allowed.add(thunk)
    visited=set();crt=feedback=0;pending_writes=[];initialized=set()
    def instruction(m,address,size,data):
        nonlocal crt,feedback
        if address==0x47f4ab:
            sp=m.reg_read(UC_X86_REG_ESP)
            if u32(m,sp)!=0x479d1a:raise RuntimeError('event TLS callsite')
            m.reg_write(UC_X86_REG_EAX,TLS);m.reg_write(UC_X86_REG_EIP,u32(m,sp));m.reg_write(UC_X86_REG_ESP,sp+4);return
        if address not in allowed:raise RuntimeError(f'event-selection escape {address:08X}')
        visited.add(address)
        if address==0x479d15:crt+=1
        if address==0x46f51f:feedback+=1
        if address==0x423a11:
            sp=m.reg_read(UC_X86_REG_ESP)
            if u32(m,sp+4)!=0x4b3658:raise RuntimeError('event location destination')
    def read(m,access,address,size,value,data):
        for a in range(max(address,STACK-6),min(address+size,STACK-2)):
            if a not in initialized:raise UndefinedScratch(f'{m.reg_read(UC_X86_REG_EIP):08X}')
    def written(m,access,address,size,value,data):
        if STACK-0x2000<=address and address+size<=STACK:initialized.update(range(address,address+size));return
        if address==0x4b3020 and size==2:pending_writes.append(value&65535);return
        if not(address in(TLS+20,0x4b677c,0x4b3658,0x4b365c)and size==4):
            raise RuntimeError(f'event-selection write {address:08X}/{size}')
    cpu.hook_add(UC_HOOK_CODE,instruction);cpu.hook_add(UC_HOOK_MEM_READ,read);cpu.hook_add(UC_HOOK_MEM_WRITE,written)
    row=dict(case=case,input_fnv1a=fnv(packet))
    try:cpu.emu_start(START,END,count=1000000)
    except UndefinedScratch as error:
        return dict(row,native_uninitialized=str(error),crt_draws=crt,feedback_draws=feedback),None,visited
    except UcError as error:
        address=cpu.reg_read(UC_X86_REG_EIP)
        if error.errno!=UC_ERR_EXCEPTION or address!=0x462725:raise
        return dict(row,native_divide_fault=f'{address:08X}',crt_draws=crt,feedback_draws=feedback),None,visited
    if cpu.reg_read(UC_X86_REG_EIP)!=END or cpu.reg_read(UC_X86_REG_ESP)!=STACK-24 or len(pending_writes)>1:
        raise RuntimeError('event-selection boundary/write count')
    pending=u32(cpu,0x4b3020)&65535
    output=words([u32(cpu,TLS+20),u32(cpu,0x4b677c),crt,feedback])+struct.pack('<H',pending)
    output+=bytes(cpu.mem_read(0x4b3658,8))+struct.pack('<BH',bool(pending_writes),pending_writes[0]if pending_writes else 0)
    return dict(row,output_fnv1a=fnv(output),pending=pending,crt_draws=crt,feedback_draws=feedback,
        location=struct.unpack('<2i',cpu.mem_read(0x4b3658,8)),queued=pending_writes),output,visited


def run(exe,out):
    exe,out=exe.resolve(),out.resolve();root=Path('work/m1').resolve();targets=[out/'event-selection.json',out/'event-selection.bin']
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
            if row!=again or packet!=repeated or(baseline is not None and baseline!=(row,packet)):raise RuntimeError('unstable event selection')
            baseline=(row,packet);rows.append(dict(row,fill=fill));visited.update(seen)
            if packet is not None:packets.append(packet)
        if case%30==29:print(f'Captured{case+1} event-selection profiles',flush=True)
    out.mkdir(parents=True,exist_ok=True);targets[1].write_bytes(b''.join(packets))
    targets[0].write_text(json.dumps(dict(exe_sha256=HASH,scope=__doc__,cases=rows,unique_instructions=len(visited),
        combined_fnv1a=fnv(b''.join(packets))),indent=2)+'\n',encoding='utf-8')
    print(f'{len(rows)} repeated event-selection cases; {len(packets)} defined outputs; {len(visited)} instructions; FNV{fnv(b"".join(packets))}')


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--exe',type=Path,required=True);parser.add_argument('--out',type=Path,required=True)
    args=parser.parse_args();run(args.exe,args.out)
