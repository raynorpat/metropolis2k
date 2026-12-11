"""00407ADC heartbeat with real demo generator and explicit external callbacks.

Specified callback mutations/nested invocations prove numeric control flow, not
Windows modal message delivery or UI/audio implementation. Nested calls retain
independent CPU/stack/SEH/string contexts while sharing the native globals.
"""
import argparse,hashlib,json,struct
from pathlib import Path
import pefile
from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE,UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX,UC_X86_REG_ECX,UC_X86_REG_EIP,UC_X86_REG_ESP
from probe_win32_dispatch import HASH,put,u32,resolve
from probe_win32_census_history import words,fnv
from probe_win32_terrain import interval
from probe_win32_power import function_instructions

ENTRY,END,STACK,NESTED_STACK,STOP,NESTED_STOP,TLS=0x407adc,0x407dea,0x2008000,0x200c000,0x200f000,0x200f010,0x2001000
COUNTS,POLLUTION=0x3000000,0x3010000
FIELDS=[('ticks',0x4ce12c,4),('modalLatch',0x4ce128,4),('countdown',0x4b6a68,4),
 ('appMode',0x4b302c,2),('speed',0x4b6d74,2),('trialParity',0x4ce130,2),
 ('paletteEnabled',0x4b6d88,4),('fastPaletteDirty',0x4b6d84,4),('cyclePaletteDirty',0x4b6d80,4),
 ('pending',0x4b6d78,4),('audioCountdown',0x4d2774,4),('status',0x4b6d90,4),
 ('statusDirty',0x4b6bb8,4),('sessionFlag',0x4b6b70,4),('mainFrameToken',0x4ce560,4)]
ADDITIONAL=[(0x4b50bc,4),(0x4b50d4,4),(0x4b3020,2),(TLS+20,4),(0x4b677c,4),(0x4b3658,4),(0x4b365c,4)]
CASE_COUNT=560


def fixture(case):
    r=dict(ticks=case%16,modalLatch=0,countdown=0xffffffff,appMode=0,speed=3,trialParity=0,
        paletteEnabled=0,fastPaletteDirty=0,cyclePaletteDirty=0,pending=0,audioCountdown=0,
        status=0xffffffff,statusDirty=0,sessionFlag=0x1234,mainFrameToken=0x5678)
    variant=0
    if case<512:
        r.update(appMode=(case//16)%4,speed=(case//64)%8,trialParity=case%4,
            paletteEnabled=case%3,fastPaletteDirty=(0,1,2,0xffffffff)[case%4],
            cyclePaletteDirty=(0,1,2,0xffffffff)[(case//4)%4],pending=(0,1,0x80000000,0xffffffff)[case%4],
            audioCountdown=(0,1,2,0xffffffff)[(case//2)%4])
    elif case<536:
        i=case-512;values=(0,1,2,4,5,99,100,101,1499,1500,1501,1504,1505,8999,9000,9001,0xffffffff,0xfffffffe,1401,1400,1399,1500,1500,1)
        r.update(countdown=values[i],appMode=i%4,modalLatch=1 if i in (9,21)else 0,
            ticks=(0x7fffffff,0x80000000,0xfffffffe,0xffffffff)[i%4],speed=(0,1,2,3,4,5,6,0xffff)[i%8],
            paletteEnabled=i%2,cyclePaletteDirty=1,audioCountdown=1,trialParity=65535)
    elif case<544:
        i=case-536;variant=1
        r.update(countdown=(1501,1,1500,0,1505,1401,9000,0xffffffff)[i],appMode=1 if i%2==0 else 0,
            ticks=7,paletteEnabled=1,fastPaletteDirty=1,cyclePaletteDirty=1,audioCountdown=1)
    elif case<552:
        i=case-544;variant=2
        r.update(countdown=1501 if i<4 else 0,appMode=1 if i<4 else 0,
            ticks=(0,7,0xfffffffe,0xffffffff)[i%4],paletteEnabled=i%2,audioCountdown=i%2)
    elif case<556:
        i=case-552
        r.update(ticks=0xffffffff,appMode=2,speed=0xffff,paletteEnabled=1,
            fastPaletteDirty=(0,1,2,0xffffffff)[i],cyclePaletteDirty=(1,2,0xffffffff,1)[i],audioCountdown=1)
    else:
        variant=case-553
        r.update(ticks=0xffffffff if variant==4 else 0,appMode=1 if variant>=5 else 0,
            countdown=1505 if variant==5 else 1501 if variant==6 else 0xffffffff,
            paletteEnabled=1 if variant in (3,4)else 0,cyclePaletteDirty=1 if variant==4 else 0)
    return r,variant


def mutate(cpu,kind,value,variant=1):
    changes={}
    if variant>=3:
        reached=(variant==3 and kind==5 and value==0)or(variant==4 and kind==5 and value==1)or(variant==5 and kind==4)or(variant==6 and kind==3 and value==0x51)
        if reached:changes=dict(appMode=2,ticks=3,speed=2,pending=0x80000000,trialParity=1,audioCountdown=0,paletteEnabled=0,cyclePaletteDirty=0)
    elif kind==0:changes=dict(countdown=1499,ticks=7,appMode=2)
    elif kind==1:
        changes=dict(ticks=15,appMode=2 if value==0x51 else 0,countdown=1600 if value==0x51 else 0,paletteEnabled=1,fastPaletteDirty=2,cyclePaletteDirty=1)
        put(cpu,0x4b50bc,123)
    elif kind==2:changes=dict(sessionFlag=77,countdown=44,mainFrameToken=0x9876)
    elif kind==3:
        if value==0x51:changes=dict(appMode=2,countdown=1400);put(cpu,0x4b50bc,456);put(cpu,TLS+20,26)
        else:changes=dict(status=0x5555,ticks=31)
    elif kind==4:changes=dict(appMode=2,paletteEnabled=1,ticks=8)
    elif kind==5:
        if value==0:changes=dict(paletteEnabled=0,cyclePaletteDirty=1,fastPaletteDirty=77,appMode=2,speed=2,ticks=3,pending=65535,trialParity=1)
        else:changes=dict(appMode=1,ticks=4,cyclePaletteDirty=55,pending=0x80000000,audioCountdown=1)
    elif kind==6:changes=dict(appMode=2,speed=3,ticks=3,pending=0x80000000,trialParity=65535,audioCountdown=9)
    for name,address,size in FIELDS:
        if name in changes:put(cpu,address,changes[name],size)


def context(pe):
    allowed=interval(pe,ENTRY,END)|interval(pe,0x462f5b,0x463178)
    for entry in (0x479d15,0x46f51f,0x423a11):allowed.update(function_instructions(pe,entry))
    targets={0x48f485,0x48fcb0,0x49bd49,0x426a46,0x48f50d,0x4091cb,0x476e34,0x44890f,0x41eadc,0x462f5b,0x46f51f,0x423a11}
    for thunk in (0x402e4b,0x401feb,0x401780,0x4013ca,0x402473,0x4027a7,0x401d2a,0x40171c):
        if resolve(pe,thunk)not in targets:raise ValueError('unexpected heartbeat helper')
        allowed.add(thunk)
    return pe.get_memory_mapped_image(),allowed


def execute(ctx,case,fill):
    image,allowed=ctx;r,variant=fixture(case)
    cpu=Uc(UC_ARCH_X86,UC_MODE_32);cpu.mem_map(0,0x1000);cpu.mem_map(0x400000,0x200000);cpu.mem_write(0x400000,image)
    cpu.mem_map(0x2000000,0x10000);cpu.mem_map(COUNTS,0x1000);cpu.mem_map(POLLUTION,0x1000)
    for stack in (STACK,NESTED_STACK):cpu.mem_write(stack-0x2000,bytes([fill])*0x2000)
    put(cpu,0,0x13579bdf)
    for name,address,size in FIELDS:put(cpu,address,r[name],size)
    for address,value,size in ((0x4b50bc,123,4),(0x4b50d4,0xffffffff,4),(0x4b3020,0x8000,2),(TLS+20,26,4),
        (0x4b677c,1,4),(0x4b3658,123,4),(0x4b365c,-456,4),(0x4b30c8,COUNTS,4),
        (COUNTS+0x196,1,2),(COUNTS+0x19a,1,2),(COUNTS+0x1ba,1,2),(0x4b20c0,1,4),(0x4b4058,64,2),(0x4b405c,64,2)):
        put(cpu,address,value,size)
    cpu.mem_write(0x4b3428,words([POLLUTION+x*64 for x in range(64)]));put(cpu,POLLUTION+10*64+20,200,1)
    crt=feedback=0;trace=bytearray();events=[];depth=1;saved=None;strings={};visited=set()
    def snapshot():
        values=[int.from_bytes(cpu.mem_read(a,n),'little')for _,a,n in FIELDS]
        return words(values)+words([u32(cpu,0x4b50bc),u32(cpu,0x4b50d4)])+struct.pack('<H',u32(cpu,0x4b3020)&65535)+words([u32(cpu,TLS+20)])+struct.pack('<H',u32(cpu,0x4b677c)&65535)+bytes(cpu.mem_read(0x4b3658,8))+words([crt,feedback])
    initial=snapshot()
    def record(kind,value=0,owner=0):
        packet=struct.pack('<BIIQ',kind,value,owner,depth)+snapshot();trace.extend(packet);events.append((kind,value,owner,depth))
    pops={0x48f485:0,0x48fcb0:4,0x49bd49:12,0x426a46:0,0x48f50d:0,0x4091cb:0,0x476e34:0,0x44890f:0,0x41eadc:0}
    def instruction(m,a,n,d):
        nonlocal crt,feedback,depth,saved
        if a==NESTED_STOP:
            record(7)
            registers,sp,ret,cleanup,seh=saved
            if u32(m,0)!=seh:raise RuntimeError('nested SEH linkage not restored')
            m.context_restore(registers);depth=1;saved=None
            m.reg_write(UC_X86_REG_ESP,sp+4+cleanup);m.reg_write(UC_X86_REG_EIP,ret);m.reg_write(UC_X86_REG_EAX,0);return
        if a==0x47f4ab:
            sp=m.reg_read(UC_X86_REG_ESP)
            if u32(m,sp)!=0x479d1a:raise RuntimeError('heartbeat TLS caller')
            m.reg_write(UC_X86_REG_EAX,TLS);m.reg_write(UC_X86_REG_EIP,u32(m,sp));m.reg_write(UC_X86_REG_ESP,sp+4);return
        if a in pops:
            sp=m.reg_read(UC_X86_REG_ESP);ret=u32(m,sp);this=m.reg_read(UC_X86_REG_ECX);result=0
            if a==0x48f485:
                if this in strings:raise RuntimeError('duplicate string context')
                strings[this]=(depth,0);put(m,this,0x12345000+depth*16);result=this
            elif a==0x48fcb0:
                value=u32(m,sp+4)
                if strings[this]!=(depth,0):raise RuntimeError('invalid string preparation')
                strings[this]=(depth,value);record(0,value);result=1
                if variant not in (0,2):mutate(m,0,value,variant)
            elif a==0x49bd49:
                matches=[value for owner,(token,value)in strings.items()if token==depth and u32(m,owner)==u32(m,sp+4)]
                if len(matches)!=1 or u32(m,sp+8)!=0 or u32(m,sp+12)!=0:raise RuntimeError('invalid notice context')
                value=matches[0];record(1,value)
                if variant not in (0,2):mutate(m,1,value,variant)
                if variant==2 and depth==1:
                    saved=(m.context_save(),sp,ret,pops[a],u32(m,0));depth=2
                    put(m,NESTED_STACK,NESTED_STOP);m.reg_write(UC_X86_REG_ESP,NESTED_STACK);m.reg_write(UC_X86_REG_EIP,ENTRY);return
            elif a==0x48f50d:
                token,value=strings.pop(this)
                if token!=depth:raise RuntimeError('crossed notice lifetime')
                record(3,value)
                if variant not in (0,2):mutate(m,3,value,variant)
            elif a==0x476e34:result=0x12340000
            else:
                if a==0x426a46:kind,value,owner=2,0,0
                elif a==0x4091cb:kind,value,owner=4,0,this
                elif a==0x44890f:
                    if u32(m,sp+4)!=0x12340000:raise RuntimeError('unexpected palette')
                    kind,value,owner=5,u32(m,sp+8),0
                else:kind,value,owner=6,0,0
                record(kind,value,owner)
                if variant not in (0,2):mutate(m,kind,value,variant)
            m.reg_write(UC_X86_REG_EAX,result);m.reg_write(UC_X86_REG_ESP,sp+4+pops[a]);m.reg_write(UC_X86_REG_EIP,ret);return
        if a not in allowed:raise RuntimeError(f'heartbeat escape {a:08X}')
        visited.add(a)
        if a==0x479d15:crt+=1
        elif a==0x46f51f:feedback+=1
    writes={(a,n)for _,a,n in FIELDS}|set(ADDITIONAL)|{(0,4)}
    def written(m,access,a,n,value,d):
        if any(stack-0x2000<=a and a+n<=stack for stack in (STACK,NESTED_STACK)):return
        if (a,n)in writes:return
        raise RuntimeError(f'heartbeat write {a:08X}/{n}')
    cpu.hook_add(UC_HOOK_CODE,instruction);cpu.hook_add(UC_HOOK_MEM_WRITE,written)
    cpu.mem_write(NESTED_STOP,b'\x90');put(cpu,STACK,STOP);cpu.reg_write(UC_X86_REG_ESP,STACK)
    cpu.emu_start(ENTRY,STOP,count=2000000)
    if cpu.reg_read(UC_X86_REG_EIP)!=STOP or cpu.reg_read(UC_X86_REG_ESP)!=STACK+4 or strings or saved or u32(cpu,0)!=0x13579bdf:raise RuntimeError('incomplete heartbeat/lifetime')
    record(7)
    return dict(case=case,initial_fnv1a=fnv(initial),trace_fnv1a=fnv(trace),events=events),bytes(trace),visited


def header_text(rows):
    lines=['// Native00407ADC callback snapshots; generated by probe_win32_heartbeat.py.','#pragma once',
        'struct HeartbeatFixture { unsigned values[15],variant,input,trace; };','inline constexpr HeartbeatFixture heartbeatExpected[] = {']
    for row in rows:
        r,variant=fixture(row['case']);values=','.join(str(r[name])+'u'for name,_,_ in FIELDS)
        lines.append('    {{'+values+'},'+str(variant)+',0x'+row['initial_fnv1a']+'u,0x'+row['trace_fnv1a']+'u},')
    return '\n'.join(lines+['};',''])


def run(exe,out):
    exe,out=exe.resolve(),out.resolve();targets=[out/'heartbeat.json',out/'heartbeat.bin',out/'heartbeat_expected.h']
    if not out.is_relative_to(Path('work/m1').resolve())or any(p.is_symlink()or(p.exists()and p.stat().st_nlink!=1)for p in targets):raise ValueError('unaliased outputs must stay under work/m1')
    if any(p==exe or(p.exists()and p.samefile(exe))for p in targets):raise ValueError('source overwrite')
    raw=exe.read_bytes()
    if hashlib.sha256(raw).hexdigest()!=HASH:raise ValueError('unsupported executable SHA256')
    pe=pefile.PE(data=raw);ctx=context(pe);rows=[];packets=[];visited=set()
    for case in range(CASE_COUNT):
        baseline=None
        for fill in (0,0x5a,0xa5,0xff):
            row,packet,seen=execute(ctx,case,fill);again,repeated,_=execute(ctx,case,fill)
            if row!=again or packet!=repeated or(baseline is not None and baseline!=packet):raise RuntimeError('unstable heartbeat')
            baseline=packet;visited.update(seen);packets.append(packet)
        rows.append(row)
    out.mkdir(parents=True,exist_ok=True);combined=fnv(b''.join(packets))
    targets[0].write_text(json.dumps(dict(exe_sha256=HASH,scope=__doc__,cases=rows,unique_instructions=len(visited),combined_fnv1a=combined),indent=2)+'\n',encoding='utf-8')
    targets[1].write_bytes(b''.join(packets));targets[2].write_text(header_text(rows),encoding='utf-8')
    print(f'{len(rows)} profiles, four fills plus repeat; {len(visited)} instructions; FNV {combined}')


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--exe',type=Path,required=True);p.add_argument('--out',type=Path,required=True);a=p.parse_args();run(a.exe,a.out)
