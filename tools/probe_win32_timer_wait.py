"""0044C72D timer wait with specified syscall/framework callbacks.

Complete original loop executes. API call results and callback mutations are
explicit inputs; this is protocol parity, not emulated Windows queue behavior.
Separate actual Win32/MFC tests exercise the real queue and idle integration.
"""
import argparse,hashlib,json,struct
from pathlib import Path
import pefile
from unicorn import UC_HOOK_CODE,UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX,UC_X86_REG_ECX,UC_X86_REG_EIP,UC_X86_REG_ESP
from probe_win32_census_history import machine,words,fnv
from probe_win32_dispatch import HASH,put,u32,resolve
from probe_win32_terrain import interval

ENTRY,END,STACK,CHILD_STACK,STOP,CHILD_STOP=0x44c72d,0x44c7b6,0x2008000,0x200c000,0x200f000,0x200f010
TICK,PEEK,TRANSLATE,DISPATCH=0x200e000,0x200e010,0x200e020,0x200e030
BUSY=0x4b6b64
CASE_COUNT=88


def fixture(case):
    busy=(0,1,0x80000000,0xffffffff)[case%4]
    if case>=80:
        controls=[(100,[0xfffffff0,0xfffffff1,0x54,0x54,0x54]),(-1,[100,101,101,101,101]),
            (-2147483648,[0,0x7fffffff,0x80000000,0x80000000,0x80000000]),
            (0,[0xffffffff,0,1,0xffffffff,0xffffffff]),(-2147483648,[0xffffffff]*5),
            (2147483647,[100,0x80000062,0x80000063,0x80000063,0x80000063]),(1,[0,0,1,1,1]),(1,[0,2,2,2,2])]
        duration,ticks=controls[case-80]
        return dict(duration=duration,ticks=ticks,busy=busy,peek=1,filtered=0,mutations=case%8,nested=0)
    if case<64:
        duration=(0,1,10,100,-1,-2147483648,2147483647,100)[case%8]
        start=(0,100,0xfffffff0,0xffffffff)[(case//8)%4];deadline=(start+duration)&0xffffffff
        return dict(duration=duration,ticks=[start,(deadline-1)&0xffffffff,deadline,deadline,deadline],busy=busy,
            peek=case%4,filtered=(0,1,0x80000000,0xffffffff)[(case//4)%4],mutations=case//8,nested=0)
    return dict(duration=10,ticks=[100,101,104,105,110],busy=busy,peek=1,filtered=0,mutations=case%8,nested=1)


def execute(pe,allowed,case,fill):
    f=fixture(case);cpu=machine(pe)
    for stack in (STACK,CHILD_STACK):cpu.mem_write(stack-0x2000,bytes([fill])*0x2000)
    for address,value in ((0x4d7a98,TICK),(0x4d7c5c,PEEK),(0x4d7c60,TRANSLATE),(0x4d7c64,DISPATCH),(BUSY,f['busy'])):put(cpu,address,value)
    trace=bytearray();tick_count=peeks=0;depth=1;saved=None;entered=False;visited=set()
    def record(kind,value=0,message=None):
        trace.extend(struct.pack('<BIII7I',kind,depth,u32(cpu,BUSY),value,*(message or [0]*7)))
    def read_message(pointer):return list(struct.unpack('<7I',cpu.mem_read(pointer,28)))
    def instruction(m,a,n,d):
        nonlocal tick_count,peeks,depth,saved,entered
        if a==CHILD_STOP:
            if m.reg_read(UC_X86_REG_ESP)!=CHILD_STACK+4:raise RuntimeError('nested wait stack mismatch')
            record(5);registers,sp,ret,pointer=saved;m.context_restore(registers);depth=1;saved=None
            record(6,message=read_message(pointer));m.reg_write(UC_X86_REG_ESP,sp+8);m.reg_write(UC_X86_REG_EIP,ret);m.reg_write(UC_X86_REG_EAX,0);return
        if a in (TICK,PEEK,TRANSLATE,DISPATCH,0x476a8b):
            sp=m.reg_read(UC_X86_REG_ESP);ret=u32(m,sp);result=0;cleanup=0
            if a==TICK:
                result=f['ticks'][min(tick_count,4)];tick_count+=1;record(0,result)
            elif a==PEEK:
                if [u32(m,sp+i)for i in (8,12,16,20)]!=[0,0x113,0x113,1]:raise RuntimeError('wrong PeekMessage filter')
                peeks+=1;result=0 if f['peek']==0 or(f['peek']==2 and peeks%2==0)else 0x80000000 if f['peek']==3 else 1
                message=[0x1234,0x12 if f['peek']==3 else 0x113,peeks,0x4567,0x89abcdef,0x80000000,0x7fffffff]
                record(1,result,message if result else None)
                if result:cpu.mem_write(u32(m,sp+4),words(message))
                if f['mutations']&1:put(cpu,BUSY,0x1111+depth)
                cleanup=20
            else:
                pointer=u32(m,sp+4);message=read_message(pointer);cleanup=4
                if a==0x476a8b:
                    if m.reg_read(UC_X86_REG_ECX)!=0x4b6a70:raise RuntimeError('wrong PreTranslate owner')
                    result=f['filtered'];record(2,result,message)
                    if f['mutations']&2:
                        put(cpu,BUSY,0x2222+depth);message=[message[0]^65535,0x404,(message[2]+10)&0xffffffff,message[3]^0xffffffff,(message[4]+1)&0xffffffff,message[5],message[6]]
                        cpu.mem_write(pointer,words(message))
                elif a==TRANSLATE:
                    record(3,message=message)
                    if f['mutations']&4:put(cpu,BUSY,0x3333+depth);message[6]=(message[6]+1)&0xffffffff;cpu.mem_write(pointer,words(message))
                else:
                    record(4,message=message)
                    if f['mutations']&4:put(cpu,BUSY,0x4444+depth)
                    if f['nested']and not entered and depth==1:
                        entered=True;saved=(m.context_save(),sp,ret,pointer);depth=2
                        cpu.mem_write(CHILD_STACK,words([CHILD_STOP,3]));m.reg_write(UC_X86_REG_ESP,CHILD_STACK);m.reg_write(UC_X86_REG_EIP,ENTRY);return
            m.reg_write(UC_X86_REG_EAX,result);m.reg_write(UC_X86_REG_ESP,sp+4+cleanup);m.reg_write(UC_X86_REG_EIP,ret);return
        if a not in allowed:raise RuntimeError(f'timer wait escape {a:08X}')
        visited.add(a)
    def written(m,access,a,n,value,d):
        if any(stack-0x2000<=a and a+n<=stack for stack in (STACK,CHILD_STACK)):return
        if a==BUSY and n==4:return
        raise RuntimeError(f'timer wait write {a:08X}/{n}')
    cpu.hook_add(UC_HOOK_CODE,instruction);cpu.hook_add(UC_HOOK_MEM_WRITE,written)
    cpu.mem_write(CHILD_STOP,b'\x90');cpu.mem_write(STACK,words([STOP,f['duration']]))
    cpu.reg_write(UC_X86_REG_ESP,STACK);cpu.emu_start(ENTRY,STOP,count=10000)
    if cpu.reg_read(UC_X86_REG_EIP)!=STOP or cpu.reg_read(UC_X86_REG_ESP)!=STACK+4 or saved or u32(cpu,BUSY)!=f['busy']:raise RuntimeError('incomplete wait/restoration')
    record(5)
    return dict(case=case,output_fnv1a=fnv(trace),tick_calls=tick_count,peek_calls=peeks),bytes(trace),visited


def header_text(rows):
    lines=['// Native0044C72D protocol; generated by probe_win32_timer_wait.py.','#pragma once',
        'struct TimerWaitExpected { int duration; unsigned ticks[5],busy,peek,filtered,mutations,nested,output; };',
        'inline constexpr TimerWaitExpected timerWaitExpected[] = {']
    for row in rows:
        f=fixture(row['case']);duration='(-2147483647-1)'if f['duration']==-2147483648 else str(f['duration'])
        lines.append('    {'+duration+',{'+','.join(str(v)+'u'for v in f['ticks'])+'},'+','.join(str(f[k])+'u'for k in ('busy','peek','filtered','mutations','nested'))+',0x'+row['output_fnv1a']+'u},')
    return '\n'.join(lines+['};',''])


def run(exe,out):
    exe,out=exe.resolve(),out.resolve();targets=[out/'timer-wait.json',out/'timer-wait.bin',out/'timer_wait_expected.h']
    if not out.is_relative_to(Path('work/m1').resolve())or any(p.is_symlink()or(p.exists()and p.stat().st_nlink!=1)for p in targets):raise ValueError('unaliased outputs must stay under work/m1')
    if any(p==exe or(p.exists()and p.samefile(exe))for p in targets):raise ValueError('source overwrite')
    raw=exe.read_bytes()
    if hashlib.sha256(raw).hexdigest()!=HASH:raise ValueError('unsupported executable SHA256')
    pe=pefile.PE(data=raw);allowed=interval(pe,ENTRY,END)|{0x401136}
    if resolve(pe,0x401136)!=0x476a8b:raise ValueError('wrong PreTranslate binding')
    rows=[];packets=[];visited=set()
    for case in range(CASE_COUNT):
        baseline=None
        for fill in (0,0x5a,0xa5,0xff):
            row,packet,seen=execute(pe,allowed,case,fill);again,repeated,_=execute(pe,allowed,case,fill)
            if row!=again or packet!=repeated or(baseline is not None and baseline!=packet):raise RuntimeError('unstable timer wait')
            baseline=packet;packets.append(packet);visited.update(seen)
        rows.append(row)
    out.mkdir(parents=True,exist_ok=True);combined=fnv(b''.join(packets))
    targets[0].write_text(json.dumps(dict(exe_sha256=HASH,scope=__doc__,cases=rows,unique_instructions=len(visited),combined_fnv1a=combined),indent=2)+'\n',encoding='utf-8')
    targets[1].write_bytes(b''.join(packets));targets[2].write_text(header_text(rows),encoding='utf-8')
    print(f'{len(rows)} profiles, four fills plus repeat; {len(visited)} instructions; FNV {combined}')


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--exe',type=Path,required=True);p.add_argument('--out',type=Path,required=True);a=p.parse_args();run(a.exe,a.out)
