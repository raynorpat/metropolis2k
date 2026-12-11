"""Execute original January00440A94 XMIC producer and its integer/RNG helpers.

ASCII CharLowerA and CRT TLS are adapted. Reached map-removal/newspaper boundaries
are classified before execution, never substituted with numeric no-ops. Full output
packets exist only when the actual original routine returns normally.
"""
import argparse
import hashlib
import json
from pathlib import Path
import struct
import capstone
import pefile
from unicorn import UcError, UC_ERR_EXCEPTION, UC_HOOK_CODE, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_ESP
from probe_win32_census_history import machine, fnv, words
from probe_win32_dispatch import HASH, put, u32, resolve
from probe_win32_power import function_instructions

START, STOP, STACK, TLS = 0x440a94, 0x200f000, 0x2008000, 0x2001000
COUNTS, ACCOUNTS, MICRO, COHORTS = 0x3000000, 0x3010000, 0x3020000, 0x3030000
QUEUE, PRIORITIES, TEXT, LOCALE = 0x3040000, 0x3050000, 0x3060000, 0x3070000
KINDS = tuple(range(0xc6,0xdc))+(0xe9,0xec,0xed,0xf3,0xf4,0xf5,0xf8,0xfa,0xfb,0xfc,0xfd,0xfe,0xff,0,1)
CASE_COUNT = 203


def fixture(case):
    counts=[0]*256
    for i in range(0xc6,0xff):counts[i]=16
    counts[0xd1]=counts[0xd2]=counts[0xd3]=counts[0xd6]=9
    records=bytearray(1200)
    # Slot0 is a canary: this producer visits only1..149.
    records[:8]=bytes.fromhex('fffe0123456789ab')
    kinds=KINDS if case<8 else (KINDS[(case-8)%len(KINDS)],)
    slots=range(1,150) if case<8 else (1,)
    for slot in slots:
        kind=kinds[(slot-1)%len(kinds)];age=12
        records[slot*8:slot*8+8]=struct.pack('<BBHHH',kind,age,600,400,3)
    f=dict(records=bytes(records),counts=counts,rates=[80]*16,population=100000,
        feedback=12345,crime=100000,modifier=1,crime_support=1200,power=88,water=77,
        utility=[0x12345,0x23456,0x34567],cohorts=[1000+i*33 for i in range(20)],
        game=7,crt=case+1,feedback_rng=9,treasury=1000000,suppressed=0,
        locale='AUS' if case&1 else 'USA',special=123,disabled=0,notice_suppressed=0,newspaper_extra=0)
    if 45<=case<82:
        v=(-32768,-1,0,1,8,9,15,16,32767)[case%9]
        f['counts']=[v]*256
    if 82<=case<119:f['rates']=[(-2147483648,-100,-1,0,1,50,100,101,2147483647)[case%9]]*16
    if 119<=case<156:
        f.update(population=(0,1,0x7fffffff,0x80000000,0xffffffff)[case%5],
                 feedback=(0,0x7fffffff,0x80000000,0xffffffff)[case%4],
                 crime=(0,0x7fffffff,0x80000000,0xffffffff)[case%4],
                 modifier=(-32768,-1,0,5,32767)[case%5],crime_support=65535)
    if case>=156:
        data=bytearray(1200);data[:8]=records[:8]
        if case<164:
            # Expiring plant: wrapped age, warnings, absent/found XTXT owner,
            # unaffordable replacement and automatic renewal.
            data[8:16]=struct.pack('<BBHHH',0xc9,(47,48,49,50,51,255,50,50)[case-156],1,2,3)
            f.update(suppressed=0 if case<162 else 1,treasury=0 if case==162 else 2147483647)
        elif case<172:
            data[8:16]=struct.pack('<BBHHH',0xd8,12,(0,100,10000,65535)[case%4],400,3)
            f['crime_support']=(0,90,10000,65535)[case%4];f['rates'][5]=(0,90,100,2147483647)[case%4]
        elif case<180:
            data[8:16]=struct.pack('<BBHHH',0xf3,255,100,200,(0,1,32768,65535)[case%4])
        else:
            # Final mass-removal guard: original countFE/16>300 and feedback>6m.
            for slot in range(1,150):data[slot*8:slot*8+8]=struct.pack('<BBHHH',0xfe,255,65000,45000 if case<186 else 65000,3)
            f['counts'][0xfe]=4816;f['rates']=[0]*16
        f['records']=bytes(data)
    if case in (4,5):f['disabled']=0x80000000
    if case in (6,7):f['notice_suppressed']=0x80000000
    if 192<=case<200:
        data=bytearray(1200);data[:8]=records[:8]
        if case<196:
            # Original D8 remainder divisor reaches zero at q=91 and rate110.
            data[8:16]=struct.pack('<BBHHH',0xd8,12,12134,400,3)
            f['crime_support']=0;f['rates'][5]=(110,109,111,120)[case-192]
        else:
            for slot in range(1,150):data[slot*8:slot*8+8]=struct.pack('<BBHHH',0xd2,12,600,400,3)
            f['crime']=0xffffffff;f['modifier']=32767;f['counts'][0xd2]=(1,9,32767,-32768)[case-196]
        f['records']=bytes(data)
    if case>=200:
        data=bytearray(1200);data[:8]=records[:8];data[8:16]=struct.pack('<BBHHH',0xc9,48,1,2,3)
        f.update(records=bytes(data),newspaper_extra=0x80000000,disabled=1 if case==201 else 0,notice_suppressed=1 if case==202 else 0)
    return f


class BoundaryReached(Exception):pass


def execute(pe,case,fill):
    f=fixture(case);cpu=machine(pe);cpu.mem_map(0,0x1000);put(cpu,0,0xffffffff)
    for base in (COUNTS,ACCOUNTS,MICRO,COHORTS,QUEUE,PRIORITIES,LOCALE):cpu.mem_map(base,0x1000)
    cpu.mem_map(TEXT,0x4000)
    cpu.mem_write(COUNTS,struct.pack('<256h',*f['counts']));cpu.mem_write(MICRO,f['records'])
    for i,rate in enumerate(f['rates']):cpu.mem_write(ACCOUNTS+i*112,words([0]*24+[0,rate,0,0]))
    cpu.mem_write(COHORTS,words(f['cohorts']));locale=f['locale'].encode()+b'\0';cpu.mem_write(LOCALE,locale)
    queue=b''.join(struct.pack('<HH4B',100+i,(8-i)*3,50+i,0,1,2)for i in range(9))
    cpu.mem_write(QUEUE,queue);priorities=struct.pack('<80h',*[(i*7)%31-15 for i in range(80)]);cpu.mem_write(PRIORITIES,priorities)
    for x in range(128):put(cpu,0x4b3200+x*4,TEXT+x*128)
    if case in (159,160,162,163):cpu.mem_write(TEXT+2*128+3,b'\x34')
    if case>=180:cpu.mem_write(TEXT+2*128+3,b'\xfe') # XTXT scan is separate from XBLD removal.
    globals_=[(0x4b30c8,COUNTS,4),(0x4b50cc,ACCOUNTS,4),(0x4b3fec,MICRO,4),(0x4b20b4,COHORTS,4),
        (0x4b2dc0,QUEUE,4),(0x4b621c,PRIORITIES,4),(0x4b6ba4,LOCALE,4),(0x4d403c,0,4),
        (0x4b3674,f['population'],4),(0x4b20c4,f['feedback'],4),(0x4b4054,f['crime'],4),
        (0x4b2ddc,f['modifier'],2),(0x4b3030,f['crime_support'],2),(0x4b3650,f['power'],4),(0x4b50b8,f['water'],4),
        (0x4b11a0,f['utility'][0],4),(0x4b11a4,f['utility'][1],4),(0x4b1200,f['utility'][2],4),
        (0x4b3044,f['treasury'],4),(0x4b50d4,f['suppressed'],4),(0x4b31d8,0,4),(0x4d1794,f['special'],2),
        (0x4b6b74,f['disabled'],4),(0x4b3914,f['notice_suppressed'],4),(0x4b50bc,f['newspaper_extra'],4),
        (0x4b6780,f['game'],4),(0x4b677c,f['feedback_rng'],4),(TLS+20,f['crt'],4),(0x4ce6f4,0xdeadbeef,4)]
    for address,value,size in globals_:put(cpu,address,value,size)
    cpu.mem_write(STACK-0x2000,bytes([fill])*0x2000);put(cpu,STACK,STOP);cpu.reg_write(UC_X86_REG_ESP,STACK)
    decoder=capstone.Cs(capstone.CS_ARCH_X86,capstone.CS_MODE_32)
    allowed={i.address for i in decoder.disasm(pe.get_data(START-0x400000,0x44194c-START),START)}
    for entry in (0x477937,0x441dc9,0x441e67,0x46f4dd,0x46f51f,0x46f63a,0x479d15,0x46b500,0x479b6c):
        allowed.update(function_instructions(pe,entry))
    # The locator has a found-result return before its final not-found path.
    allowed.update(i.address for i in decoder.disasm(pe.get_data(0x41e67,0x441ec7-0x441e67),0x441e67))
    for thunk,target in ((0x402725,0x477937),(0x401afa,0x441dc9),(0x401c35,0x441e67),
        (0x40115e,0x46f4dd),(0x401d2a,0x46f51f),(0x4013e8,0x46f63a),(0x40297d,0x46b500),
        (0x4019b0,0x4348fc),(0x4022a2,0x44a2b1),(0x401fc3,0x467a2b)):
        if resolve(pe,thunk)!=target:raise ValueError('helper thunk mismatch')
        allowed.add(thunk)
    visited=set();draws=[0,0,0];notices=[];caps=[];lower_calls=0
    lower=struct.unpack('<I',pe.get_data(0xd7c40,4))[0]
    cpu.mem_map(lower&~0xfff,0x1000) # Import stub must be fetchable before the code hook adapts it.
    def instruction(m,address,size,data):
        nonlocal lower_calls
        if address==0x47f4ab or address==lower:
            sp=m.reg_read(UC_X86_REG_ESP);ret=u32(m,sp)
            if address==0x47f4ab:
                if ret!=0x479d1a:raise RuntimeError('unexpected TLS caller')
                result=TLS;adjust=4
            else:
                if ret!=0x4417ad or u32(m,sp+4)!=LOCALE:raise RuntimeError('unexpected CharLowerA call')
                m.mem_write(LOCALE,locale.lower());result=LOCALE;adjust=8;lower_calls+=1
            m.reg_write(UC_X86_REG_EAX,result);m.reg_write(UC_X86_REG_ESP,sp+adjust);m.reg_write(UC_X86_REG_EIP,ret);return
        if address in (0x4348fc,0x44a2b1):raise BoundaryReached('plant_removal')
        if address==0x467a2b:raise BoundaryReached('notice_newspaper')
        if address==0x49bd69:
            if u32(m,m.reg_read(UC_X86_REG_ESP)+4)!=0x211:raise RuntimeError('unexpected message box')
            raise BoundaryReached('mass_removal')
        if address not in allowed:raise RuntimeError(f'annual micro escape {address:08X}')
        visited.add(address)
        if address==0x46f4dd:draws[0]+=1
        if address==0x479d15:draws[1]+=1
        if address in (0x46f51f,0x46f63a):draws[2]+=1
        if address==0x46b500:
            sp=m.reg_read(UC_X86_REG_ESP);notices.append([u32(m,sp+4)&65535,u32(m,sp+8)&255])
        if address==0x441dc9:
            sp=m.reg_read(UC_X86_REG_ESP);caps.append([u32(m,sp+4)&65535,u32(m,sp+8)&65535])
    def written(m,access,address,size,value,data):
        if not ((STACK-0x2000<=address and address+size<=STACK) or
                (MICRO+8<=address and address+size<=MICRO+1200) or
                (QUEUE<=address and address+size<=QUEUE+56) or
                (LOCALE<=address and address+size<=LOCALE+len(locale)) or
                (address in (0,0x4b6780,0x4b677c,TLS+20,0x4b20c4,0x4b11a0,0x4b11a4,0x4b1200,0x4b3044) and size==4) or
                (address in (0x4b2ddc,0x4b3030) and size==2)):
            raise RuntimeError(f'annual micro write {address:08X}/{size}')
    cpu.hook_add(UC_HOOK_CODE,instruction);cpu.hook_add(UC_HOOK_MEM_WRITE,written)
    inputs=struct.pack('<256h',*f['counts'])+f['records']+words(f['rates'])+words(f['cohorts'])
    inputs+=b''.join(words([a,v,size])for a,v,size in globals_)+queue+priorities+locale+bytes(cpu.mem_read(TEXT,0x4000))
    row=dict(case=case,input_fnv1a=fnv(inputs));boundary=None
    try:cpu.emu_start(START,STOP,count=1000000)
    except BoundaryReached as error:boundary=str(error)
    except UcError as error:
        if error.errno!=UC_ERR_EXCEPTION:raise
        # A native divide trap is observable, never a normal-output fixture.
        ip=cpu.reg_read(UC_X86_REG_EIP);inst=next(decoder.disasm(bytes(cpu.mem_read(ip,15)),ip))
        if inst.mnemonic not in ('div','idiv'):raise
        boundary=f'native_divide_fault:{ip:08X}'
    row.update(draws=draws,notices=notices,caps=caps,lower_calls=lower_calls)
    if boundary:return dict(row,boundary=boundary),None,visited
    if cpu.reg_read(UC_X86_REG_EIP)!=STOP or cpu.reg_read(UC_X86_REG_ESP)!=STACK+4 or u32(cpu,0)!=0xffffffff:raise RuntimeError('incomplete annual micro')
    if bytes(cpu.mem_read(MICRO,8))!=f['records'][:8]:raise RuntimeError('slot0 changed')
    output=bytes(cpu.mem_read(MICRO,1200))+bytes(cpu.mem_read(QUEUE,72))
    output+=words([u32(cpu,a) for a in (0x4b6780,0x4b677c,TLS+20,0x4b20c4,0x4b11a0,0x4b11a4,0x4b1200,0x4b3044)])
    output+=bytes(cpu.mem_read(0x4b2ddc,2))+bytes(cpu.mem_read(0x4b3030,2))+words(draws)+words([len(notices)])
    output+=b''.join(words(n)for n in notices)+bytes(cpu.mem_read(LOCALE,len(locale)))
    return dict(row,output_fnv1a=fnv(output),output_bytes=len(output)),output,visited


def run(exe,out):
    root=Path('work/m1').resolve();out=out.resolve();exe=exe.resolve();targets=[out/'annual-micro.json',out/'annual-micro.bin']
    if not out.is_relative_to(root) or any(not p.resolve().is_relative_to(root) or p.is_symlink() or (p.exists()and p.stat().st_nlink!=1)for p in targets):raise ValueError('unaliased outputs must stay under work/m1')
    if any(p==exe or (p.exists()and p.samefile(exe))for p in targets):raise ValueError('source overwrite')
    raw=exe.read_bytes()
    if hashlib.sha256(raw).hexdigest()!=HASH:raise ValueError('unsupported PE SHA256')
    pe=pefile.PE(data=raw);rows=[];packets=[];visited=set()
    for case in range(CASE_COUNT):
        baseline=None;first=True
        for fill in (0,0x5a,0xa5,0xff):
            row,packet,seen=execute(pe,case,fill);again,repeated,_=execute(pe,case,fill)
            if row!=again or packet!=repeated or (not first and baseline!=packet):raise RuntimeError('unstable annual micro')
            first=False;baseline=packet;rows.append(dict(row,fill=fill));visited.update(seen)
            if packet is not None:packets.append(packet)
        if case%16==15:print(f'Captured {case+1} annual micro profiles',flush=True)
    out.mkdir(parents=True,exist_ok=True);targets[1].write_bytes(b''.join(packets))
    targets[0].write_text(json.dumps(dict(exe_sha256=HASH,scope=__doc__,cases=rows,unique_instructions=len(visited),
        combined_fnv1a=fnv(b''.join(packets))),indent=2)+'\n',encoding='utf-8')
    print(f'{len(rows)} repeated cases; {len(visited)} instructions; FNV {fnv(b"".join(packets))}')


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('--exe',type=Path,required=True);parser.add_argument('--out',type=Path,required=True)
    args=parser.parse_args();run(args.exe,args.out)
