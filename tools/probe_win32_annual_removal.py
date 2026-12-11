"""Continuous original00440A94 + actual0044A2B1 plant path.

Synthetic size/corner/metric tables; external graphics, audio, inactive entry
entity, postlude dirty/redraw are explicit boundaries verified separately.
Wait callbacks supply owner edits, not OS timer delivery. No removal is stubbed.
"""
import argparse, hashlib, json, struct
from pathlib import Path
import pefile
from unicorn import UC_HOOK_CODE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_ESP
from probe_win32_dispatch import HASH, put, u32, resolve
from probe_win32_census_history import words, fnv
from probe_win32_terrain import setup, interval, BUILD, FLAGS, ZONES, COUNTS, SECTORS, WRITE, WRITE_END
from probe_win32_power import function_instructions
from probe_win32_plant_removal import TLS, ACTIVE, STACK, STOP, TEXT, TERRAIN, ALTM, METRICS

MICRO, ACCOUNTS, LABELS = 0x3090000, 0x30a0000, 0x30b0000


def execute(pe, case, fill, finance=None):
    grid=bytearray(16384)
    buildings=[(17,29,0xc9)] if case<2 else [] if case==2 else [(17,29,0xfe),(49,59,0xfe)]
    for x,y,kind in buildings:
        for dx in range(4):
            for dy in range(4):grid[(x+dx)*128+y-dy]=kind
    cpu=setup(pe,grid,bytearray(16384),bytearray(16384))
    cpu.mem_map(0,0x1000);put(cpu,0,0xffffffff)
    for base in (TEXT,TERRAIN,ALTM,METRICS,MICRO,ACCOUNTS,LABELS):cpu.mem_map(base,0x10000)
    put(cpu,0x4b2d98,LABELS)
    for pointers,base,stride in ((0x4b3200,TEXT,128),(0x4b2b58,TERRAIN,128),(0x4b3a10,ALTM,256)):
        cpu.mem_write(pointers,words([base+i*stride for i in range(128)]))
    if case<2:cpu.mem_write(TEXT+17*128+29,b'\x34')
    elif case>=3:
        for x,y,tag in ((17,29,61),(49,59,62)):
            cpu.mem_write(TEXT+x*128+y,bytes([tag]));cpu.mem_write(ZONES+x*128+y-3,b'\x10')
    records=bytearray(1200)
    for slot,kind,age in ((1,0xc9,50),(2,0xe9,0),(3,0xf4,0),(4,0xd7,0),(5,0xd2,0),(6,0xd8,0)):
        records[slot*8:slot*8+8]=struct.pack('<BBHHH',kind,age,0,0,0)
    if case>=2:
        for slot in range(1,150):records[slot*8:slot*8+8]=struct.pack('<BBHHH',0xfb if case>=3 and slot==1 else 0xfe,255,65000,45000,0)
    cpu.mem_write(MICRO,bytes(records));cpu.mem_write(COUNTS,bytes(512));cpu.mem_write(SECTORS,bytes(32))
    for kind,value in ((0xc9,16),(0xd7,1),(0xd2,1),(0xd8,16)):put(cpu,COUNTS+kind*2,value,2)
    if case>=2:cpu.mem_write(COUNTS,bytes(512));put(cpu,COUNTS+0xfe*2,4816,2)
    cpu.mem_write(0x4d0548,struct.pack('<h',4)*144);cpu.mem_write(0x4c3f08,struct.pack('<H',0xf0)*16)
    if case>=2:put(cpu,0x4c3f08,0x10,2)
    for i in range(1500):put(cpu,METRICS+i*8+4,8,2)
    for i in range(16):put(cpu,ACCOUNTS+i*112+100,80)
    globals_=[(0x4b3fec,MICRO,4),(0x4b50cc,ACCOUNTS,4),(0x4b3db8,METRICS,4),
        (0x4b3674,3000,4),(0x4b20c4,0,4),(0x4b4054,1000,4),(0x4b2ddc,1,2),(0x4b3030,0,2),
        (0x4b3650,0,4),(0x4b50b8,0,4),(0x4b11a0,0,4),(0x4b11a4,0,4),(0x4b1200,0x12345,4),
        (0x4b3044,0,4),(0x4b50d4,0,4),(0x4b31d8,0,4),(0x4b50bc,0,4),
        (0x4b6b74,1,4),(0x4b3914,0,4),(0x4b6780,7,4),(0x4b677c,9,4),(TLS+20,11,4),
        (ACTIVE+0x140,0,2),(ACTIVE+0x142,0,4),(0x4b341c,0,2),(0x4b2dd4,0,2),(0x4d7d48,STOP+16,4)]
    for a,v,n in globals_:put(cpu,a,v,n)
    if finance:finance.setup(cpu)
    cpu.mem_write(0x4b3948,struct.pack('<4i',0,-1000,0,0))
    cpu.mem_write(STACK-0x3000,bytes([fill])*0x3000);put(cpu,STACK,STOP);cpu.reg_write(UC_X86_REG_ESP,STACK)
    allowed=interval(pe,0x440a94,0x44194c)|interval(pe,0x44a2b1,0x44bc2d)|interval(pe,0x44c340,0x44c664)|interval(pe,WRITE,WRITE_END)|interval(pe,0x441e67,0x441ec7)
    for entry in (0x441dc9,0x46b500,0x479d15,0x44c28c,0x43f7a7,0x46f63a,0x46f51f):allowed.update(function_instructions(pe,entry))
    if finance:allowed.update(finance.instructions(pe))
    boundaries={0x466050:0,0x443c05:0,0x429c65:0,0x471b67:0,0x477937:0,
        0x40af21:8,0x429d06:0,STOP+16:4,0x41ea6f:4,0x44c72d:0,0x42e439:0,0x42dcfb:0,0x49bd69:12}
    if finance:boundaries.update(finance.boundaries(pe,cpu))
    visited=set();draws=0;waits=0;removals=0;notices=[];dialogs=[];child_return=None;snapshots={'entry':[],'return':[]}
    def owners():
        packet=bytes(cpu.mem_read(MICRO,1200))+bytes(cpu.mem_read(BUILD,16384))+bytes(cpu.mem_read(TEXT,16384))+bytes(cpu.mem_read(COUNTS,512))
        packet+=words([u32(cpu,a) for a in (TLS+20,0x4b3674,0x4b3044,0x4b20c4,0x4b1200)])
        return packet+bytes(cpu.mem_read(0x4b2ddc,2))+bytes(cpu.mem_read(0x4b3030,2))
    def instruction(m,a,n,d):
        nonlocal draws,waits,removals,child_return
        if 0x401000<=a<0x403000:
            target=resolve(pe,a)
            if target not in boundaries and target not in allowed:raise RuntimeError(f'annual removal thunk escape {a:08X} -> {target:08X}')
            visited.add(a);return
        if a==0x479d15:draws+=1
        if finance:finance.observe(m,a)
        if a==0x44a2b1:
            removals+=1;child_return=u32(m,m.reg_read(UC_X86_REG_ESP));snapshots['entry'].append(fnv(owners()))
        if a==child_return:
            snapshots['return'].append(fnv(owners()));child_return=None
        if a==0x46b500:
            sp=m.reg_read(UC_X86_REG_ESP);notices.append([u32(m,sp+4)&65535,u32(m,sp+8)&255])
        if a==0x47f4ab:
            sp=m.reg_read(UC_X86_REG_ESP)
            if u32(m,sp)!=0x479d1a:raise RuntimeError('unexpected TLS caller')
            m.reg_write(UC_X86_REG_EAX,TLS);m.reg_write(UC_X86_REG_ESP,sp+4);m.reg_write(UC_X86_REG_EIP,0x479d1a);return
        if a in boundaries:
            sp=m.reg_read(UC_X86_REG_ESP);result=0
            if a==0x466050:result=0x12345678
            elif a==0x477937:result=finance.receiver if finance else ACTIVE
            elif a==0x443c05:
                if u32(m,sp+4)&65535:raise RuntimeError('active entity')
            elif a==0x49bd69:
                message=u32(m,sp+4)
                if finance:finance.message(m,message,sp)
                elif message not in (0x211,0x212):raise RuntimeError('unexpected message')
                else:dialogs.append(message)
                if not finance and message==0x211:
                    put(m,0x4b3044,777)
                    if case==2:cpu.mem_write(MICRO,bytes(1200))
            elif a==0x44c72d:
                if u32(m,sp+4)!=100:raise RuntimeError('unexpected wait')
                waits+=1
                if case==1 and waits==1:
                    put(m,0x4b3674,100000);put(m,0x4b1200,0x9876);put(m,0x4b3044,777)
                    put(m,0x4b2ddc,1000,2);put(m,COUNTS+0xfe*2,2256,2);put(m,COUNTS+0xd8*2,320,2)
                if case==4 and waits==1:
                    put(m,0x4b3044,999);m.mem_write(MICRO,bytes(1200));m.mem_write(MICRO+149*8,b'\xab')
                    for x,y in ((1,99),(70,19)):
                        m.mem_write(ZONES+x*128+y-3,b'\x10')
                        for dx in range(4):
                            for dy in range(4):m.mem_write(BUILD+(x+dx)*128+y-dy,b'\xfe')
                    put(m,COUNTS+0xfe*2,4848,2)
            if finance:result=finance.boundary(m,a,sp,result)
            m.reg_write(UC_X86_REG_EAX,result);m.reg_write(UC_X86_REG_ESP,sp+4+boundaries[a]);m.reg_write(UC_X86_REG_EIP,u32(m,sp));return
        if a not in allowed:raise RuntimeError(f'annual removal escape {a:08X}')
        visited.add(a)
    cpu.hook_add(UC_HOOK_CODE,instruction);cpu.emu_start(finance.entry if finance else 0x440a94,STOP,count=1000000)
    expected=finance.children if finance else 1 if case<2 else 0 if case==2 else 2 if case==3 else 3
    if cpu.reg_read(UC_X86_REG_EIP)!=STOP or cpu.reg_read(UC_X86_REG_ESP)!=STACK+4 or waits!=4*expected or removals!=expected:raise RuntimeError('incomplete composition')
    if u32(cpu,0)!=0xffffffff:raise RuntimeError('root SEH chain not restored')
    if len(snapshots['entry'])!=expected or len(snapshots['return'])!=expected:raise RuntimeError('missing child snapshots')
    if not finance and dialogs!=([] if case<2 else [0x211,0x212]):raise RuntimeError('message order')
    packet=owners()+words([draws,waits,len(notices)])+b''.join(words(n) for n in notices)
    row=dict(case=case,output_fnv1a=fnv(packet),snapshots=snapshots,crt=u32(cpu,TLS+20),draws=draws,waits=waits,notices=notices,dialogs=dialogs,feedback_rng=u32(cpu,0x4b677c))
    if finance:
        packet=finance.output(cpu,packet);row.update(finance.result(cpu),output_fnv1a=fnv(packet))
    return row,packet,visited


def run(exe,out):
    exe,out=exe.resolve(),out.resolve();targets=[out/'annual-removal.json',out/'annual_removal_expected.h']
    if not out.is_relative_to(Path('work/m1').resolve()) or any(p.is_symlink() or (p.exists() and p.stat().st_nlink!=1) or p==exe or (p.exists() and p.samefile(exe)) for p in targets):raise ValueError('unaliased outputs must stay under work/m1')
    raw=exe.read_bytes()
    if hashlib.sha256(raw).hexdigest()!=HASH:raise ValueError('unsupported executable SHA256')
    pe=pefile.PE(data=raw);rows=[];visited=set()
    for case in range(5):
        baseline=None;baseline_row=None
        for fill in (0,0x5a,0xa5,0xff):
            row,packet,seen=execute(pe,case,fill);again,repeated,_=execute(pe,case,fill)
            if row!=again or packet!=repeated or (baseline is not None and (packet!=baseline or row!=baseline_row)):raise RuntimeError('unstable annual removal')
            baseline=packet;baseline_row=row;visited.update(seen)
        rows.append(row)
    out.mkdir(parents=True,exist_ok=True);targets[0].write_text(json.dumps(dict(exe_sha256=HASH,scope=__doc__,cases=rows,unique_instructions=len(visited)),indent=2)+'\n',encoding='utf-8')
    header='// Generated by probe_win32_annual_removal.py; synthetic resource rules.\n#pragma once\n'
    for label,values in [('Expected',[r['output_fnv1a'] for r in rows]),('Entry',[r['snapshots']['entry'][0] if r['snapshots']['entry'] else '00000000' for r in rows]),('Return',[r['snapshots']['return'][-1] if r['snapshots']['return'] else '00000000' for r in rows]),('Feedback',[f"{r['feedback_rng']:08X}" for r in rows])]:
        header+='inline constexpr unsigned AnnualRemoval'+label+'[]={'+','.join('0x'+v+'u' for v in values)+'};\n'
    targets[1].write_text(header,encoding='utf-8')
    print(json.dumps(rows));print(f'{len(visited)} instructions, four stack fills plus repeats')


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('--exe',type=Path,required=True);parser.add_argument('--out',type=Path,required=True)
    args=parser.parse_args();run(args.exe,args.out)
