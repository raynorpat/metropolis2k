"""Execute complete original00458959, with shared state and uninterrupted CRT.

No simulation calls are replaced. Adapters supply CRT TLS, IsIconic and the
two presentation leaves of availability refresh. This is not the entire
dispatcher phase21: demographics and graph history follow this callback.
"""
import argparse
import hashlib
import json
from pathlib import Path
import struct

import pefile
from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_WRITE
from unicorn.x86_const import (UC_X86_REG_EAX, UC_X86_REG_EBP, UC_X86_REG_EBX,
    UC_X86_REG_ECX, UC_X86_REG_EDI, UC_X86_REG_ESI, UC_X86_REG_EIP,
    UC_X86_REG_ESP, UC_X86_REG_FPCW)
from probe_win32_census_history import machine, words, fnv
from probe_win32_dispatch import HASH, put, u32, resolve
from probe_win32_power import function_instructions
from probe_win32_terrain import interval
from extract_win32_simulation_tables import notice_priorities,notice_decay_rates

START, END, STACK, STOP, TLS = 0x458959, 0x459200, 0x2008000, 0x200f000, 0x2001000
OBJECT, FRAME, ICONIC = 0x2002000, 0x2003000, 0x200f100
BUILD, FLAGS, ZONES = 0x3000000, 0x3010000, 0x3020000
COUNTS, ZONECOUNTS, SCAN, SECTORS, ACCOUNTS, QUEUE, PRIORITIES, DECAYS, GRAPHS = (
    0x3030000+i*0x1000 for i in range(9))
CASE_COUNT = 137
PACKET_SIZE = 17207
DEMO_HASH = '9c4c6e3698c6c3754c8add96bceb9514f6ae03da77475b07d6c27ab59fe42da4'


def demo():
    from cityfile import parse_city,rle_decode
    city=Path('work/win95/DEMOCITY.SC2');payload=city.read_bytes()
    if hashlib.sha256(payload).hexdigest()!=DEMO_HASH:raise ValueError('unsupported demo city SHA-256')
    _,chunks=parse_city(city);decoded={}
    for chunk in chunks:
        offset=chunk['offset']+8;raw=payload[offset:offset+chunk['size']]
        decoded[chunk['id']]=raw if chunk['stored']=='raw'else rle_decode(raw)
    return decoded,struct.unpack('>1200I',decoded['MISC'])


def fixture(case):
    if case==136:
        f=fixture(96);f['control']=0x1234;return f
    f = dict(seed=case, speed=3, playback=0, enabled=1, suppressed=0,
        minimized=0, disabled=0, base=1950, elapsed=34, season=1,
        condition=3, weather=[17,129,254], scan=[0,100,200,30,40,50,60,7],
        population=123, accumulator=456, previous=300, difficulty=1,
        modifier=0, transport=0, connections=0, supplement=0, policy=0,
        rates=[7]*3, demand=[0]*3, graph=[50,50,50], share=25,
        summary50b4=80, summary4010=60, mask=31, control=3, milestone=6,
        special=0, mask5=0, years=[0]*12+[2100]*5, pattern=case%8)
    f['years'][12+case%5]=1984
    if 64<=case<128:
        variant=(case-64)//8
        if variant==0:f.update(playback=0xffffffff)
        elif variant==1:f.update(speed=1, enabled=0)
        elif variant==2:f.update(speed=-32768, suppressed=1)
        elif variant==3:f.update(speed=32767, disabled=1)
        elif variant==4:f.update(season=-1,condition=12,summary50b4=0xffffffff,summary4010=0,graph=[-1,0,127])
        elif variant==5:f.update(base=-32768,elapsed=-32768,years=[-32768]*17,milestone=32768,mask5=0x80000000)
        elif variant==6:f.update(policy=0xcd003,rates=[0]*3,difficulty=3,transport=65535,connections=65535,supplement=0xffffffed)
        else:f.update(scan=[0]*8,population=0,accumulator=0xffffffff,previous=0,minimized=1)
    if 128<=case<136:
        data,m=demo();signed16=lambda x:(x&65535)-65536 if x&32768 else x&65535
        f.update(seed=case-128,speed=m[1019],base=signed16(m[3]),elapsed=signed16(m[4]//300),
            season=(((m[4]//25)%12+1)%12)//3,condition=m[27]&255,weather=[v&255 for v in m[24:27]],
            scan=list(m[380:388]),population=m[1035],accumulator=m[16],previous=m[29],difficulty=signed16(m[7]),
            modifier=signed16(m[1036]),supplement=m[1032],policy=m[1000],rates=[m[480+i*27]for i in range(3)],
            demand=[signed16(v)for v in m[454:457]],graph=[struct.unpack_from('>I',data['XGRP'],i*52*4)[0]for i in (4,5,7)],
            share=m[1001],summary50b4=m[19],summary4010=m[18],mask=m[1034]&65535,control=m[23]&65535,
            milestone=m[8]&65535,special=m[915]&255,mask5=signed16(m[30])&0xffffffff,years=[signed16(v)for v in m[462:479]])
    return f


def execute(pe, case,original=None,extension=None):
    # An optional capture extension supplies additional *entry state* and
    # code/write bounds for the actual enclosing dispatcher case. It never
    # replaces computations or edits state between the original calls.
    f=fixture(case) if extension is None else extension.fixture(case)
    cpu=machine(pe);cpu.mem_map(0,0x1000);put(cpu,0,0xffffffff)
    for a in (BUILD,FLAGS,ZONES):cpu.mem_map(a,0x4000)
    for a in (COUNTS,ZONECOUNTS,SCAN,SECTORS,ACCOUNTS,QUEUE,PRIORITIES,DECAYS,GRAPHS):cpu.mem_map(a,0x1000)
    building=bytes((i*7+i//128+f['pattern'])%14 for i in range(16384))
    flags=bytes(4 if (i+f['pattern'])%11==0 else 128 for i in range(16384))
    zones=bytes(7 if f['pattern']==7 else 0 for _ in range(16384))
    if 128<=case<136:
        data,m=demo();building,flags,zones=(data[k]for k in ('XBLD','XBIT','XZON'))
    for a,b in ((BUILD,building),(FLAGS,flags),(ZONES,zones)):cpu.mem_write(a,b)
    for a,base in ((0x4b50f0,BUILD),(0x4b3710,FLAGS),(0x4b2df0,ZONES)):
        cpu.mem_write(a,words([base+i*128 for i in range(128)]))
    counts=[building.count(i) for i in range(256)];counts[0xd7]=1
    if 128<=case<136:counts=[v&65535 for v in m[124:380]]
    cpu.mem_write(COUNTS,struct.pack('<256H',*counts))
    cpu.mem_write(ZONECOUNTS,struct.pack('<16H',*([v&65535 for v in m[1002:1018]]if 128<=case<136 else[(0xffff+i)&65535 for i in range(16)])))
    cpu.mem_write(SCAN,words(f['scan']));cpu.mem_write(SECTORS,words([0xdeadbeef]*3))
    queue=b''.join(struct.pack('<HH4B',i,[6,5,4,3,2,1,0,0x8000,0x7fff][i],50+i,0,1,2)for i in range(9))
    if 128<=case<136:queue=b''.join(struct.pack('<HH4B',m[946+i*6]&65535,m[947+i*6]&65535,*[v&255 for v in m[948+i*6:952+i*6]])for i in range(9))
    if 128<=case<136 and original is None:raise ValueError('demo requires original notice resources')
    priorities,decays=original if 128<=case<136 else ([(i*3)%17-8 for i in range(80)],[i%7 for i in range(80)])
    if case==136:priorities[7]=30000
    cpu.mem_write(QUEUE,queue);cpu.mem_write(PRIORITIES,struct.pack('<80h',*priorities))
    cpu.mem_write(DECAYS,struct.pack('<80H',*decays));cpu.mem_write(GRAPHS,words(f['graph']))
    cpu.mem_write(0x4b4030,struct.pack('<17h',*f['years']))
    cpu.mem_write(0x4d18a0,words([f['mask5']if i==5 else 0xa5a5a5a5 for i in range(18)]))
    pointers=((0x4b3028,SCAN),(0x4b3530,SECTORS),(0x4b3534,ZONECOUNTS),(0x4b30c8,COUNTS),
        (0x4b50cc,ACCOUNTS),(0x4b2dc0,QUEUE),(0x4b621c,PRIORITIES),(0x4b6220,DECAYS),
        (0x4b5080,GRAPHS),(0x4b5084,GRAPHS+4),(0x4b508c,GRAPHS+8),
        (0x4b6bb4,OBJECT),(0x4b6a8c,FRAME))
    for a,v in pointers:put(cpu,a,v)
    scalars=((0x4b2d94,'previous'),(0x4b20c4,'supplement'),(0x4b3640,'policy'),
        (0x4b3674,'population'),(0x4b31f0,'accumulator'),(0x4b31f8,'share'),
        (0x4b50b4,'summary50b4'),(0x4b4010,'summary4010'),(0x4b6b74,'disabled'),
        (0x4b3914,'suppressed'),(0x4b6c4c,'enabled'),(TLS+20,'seed'),(OBJECT+0x42,'playback'))
    for a,k in scalars:put(cpu,a,f[k])
    put(cpu,FRAME+0x1c,0x1234);put(cpu,0x4d3b9c,0)
    for a,k in ((0x4b4004,'difficulty'),(0x4b2de8,'modifier'),(0x4b50d8,'transport'),(0x4b2ff0,'connections'),
        (0x4b50e0,'mask'),(0x4b2dbc,'control'),(0x4b31f4,'base'),(0x4b3c20,'elapsed'),
        (0x4b3fe8,'season'),(0x4b3c10,'milestone'),(0x4b6d74,'speed')):put(cpu,a,f[k],2)
    put(cpu,0x4d1d18,0x5a5a,2);put(cpu,0x4b672c,0x6b6b,2);put(cpu,0x4b50e4,f['special'],1)
    for a,v in zip((0x4b39e0,0x4b3a0c,0x4b3fd4,0x4b400c),f['weather']+[f['condition']]):put(cpu,a,v,1)
    for i in range(3):put(cpu,ACCOUNTS+i*112+100,f['rates'][i]);put(cpu,0x4b54f8+i*2,f['demand'][i],2)
    imports=[s.address for d in pe.DIRECTORY_ENTRY_IMPORT for s in d.imports if s.name==b'IsIconic']
    if len(imports)!=1:raise ValueError('expected one IsIconic import')
    put(cpu,imports[0],ICONIC)
    allowed=interval(pe,START,END)|interval(pe,0x435488,0x4356c8)
    for entry in (0x41e9fa,0x470439,0x41eae9,0x46ff3a,0x479d15,0x469dba,0x46b500,0x45a5e2,0x4353dd,0x47aa40):
        allowed.update(function_instructions(pe,entry))
    for thunk,target in ((0x402b6c,0x41e9fa),(0x401460,0x470439),(0x4024a0,0x41eae9),(0x40144c,0x46ff3a),
        (0x40175d,0x435488),(0x402ee6,0x469dba),(0x40297d,0x46b500),(0x402487,0x45a5e2),
        (0x401640,0x4353dd),(0x40169f,0x406d3c),(0x4012f8,0x406d93)):
        if resolve(pe,thunk)!=target:raise ValueError('monthly thunk binding')
        allowed.add(thunk)
    if extension is not None:
        extension.setup(cpu,pe,f,case)
        allowed.update(extension.allowed(pe))
    preserved=((UC_X86_REG_EBP,0x13572468),(UC_X86_REG_EBX,0x24681357),(UC_X86_REG_ESI,0x12344321),(UC_X86_REG_EDI,0x76543210))
    for reg,v in preserved:cpu.reg_write(reg,v)
    put(cpu,STACK,STOP);cpu.reg_write(UC_X86_REG_ESP,STACK);cpu.reg_write(UC_X86_REG_FPCW,0x027f)
    visited=set();draws=[];notices=[];tile_writes=[];ui=[];unlocked=None;block='music';blocks=[]
    entries={0x45896e:'demand',0x458d84:'terrain',0x458eba:'advisories',0x45911d:'unlocks',0x459181:'weather'}
    if extension is not None:entries.update(extension.entries)
    def instruction(m,a,n,data):
        nonlocal unlocked,block
        if a in (0x47f4ab,ICONIC,0x406d3c,0x406d93):
            sp=m.reg_read(UC_X86_REG_ESP);target=u32(m,sp);adjust=4
            if a==0x47f4ab:m.reg_write(UC_X86_REG_EAX,TLS)
            elif a==ICONIC:
                if u32(m,sp+4)!=0x1234:raise RuntimeError('unexpected IsIconic input')
                m.reg_write(UC_X86_REG_EAX,f['minimized']);adjust=8
            else:
                if m.reg_read(UC_X86_REG_ECX)!=FRAME:raise RuntimeError('unexpected presentation object')
                if a==0x406d3c:
                    if target!=0x435455 or u32(m,sp+4)!=5:raise RuntimeError('unexpected toolbar request')
                    ui.append(['toolbar',5]);adjust=8
                else:
                    if target not in (0x435462,0x45a6e5):raise RuntimeError('unexpected menu request')
                    ui.append(['menu'])
            m.reg_write(UC_X86_REG_ESP,sp+adjust);m.reg_write(UC_X86_REG_EIP,target);return
        if a not in allowed:raise RuntimeError(f'monthly escape {a:08X}')
        visited.add((a,n))
        if a in entries:block=entries[a];blocks.append(block)
        if a==0x479d15:draws.append(block)
        if a in (0x46b500,0x435488):
            sp=m.reg_read(UC_X86_REG_ESP)
            if a==0x46b500:notices.append([u32(m,sp+4)&65535,u32(m,sp+8)&255])
            else:tile_writes.append([u32(m,sp+i)&65535 for i in (4,8,12)])
        if a==0x45916f:unlocked=m.reg_read(UC_X86_REG_ESI)
        if extension is not None:extension.instruction(m,a)
    def written(m,access,a,n,value,data):
        ranges=[(STACK-0x1000,STACK),(0,4),(TLS+20,TLS+24),(BUILD,BUILD+16384),
            (COUNTS,COUNTS+512),(ZONECOUNTS,ZONECOUNTS+32),(SCAN,SCAN+4),(SECTORS,SECTORS+12),
            (QUEUE,QUEUE+56),(0x4b54f8,0x4b54fe),(0x4b4030,0x4b4052),(0x4d18a0,0x4d18e8),
            (0x4d1d18,0x4d1d1a),(0x4b672c,0x4b672e)]
        ranges += [(a,a+4)for a in (0x4b3674,0x4b31f0,0x4b3da8,0x4b30cc,0x4b2d94)]
        ranges += [(ACCOUNTS+i*112+96,ACCOUNTS+i*112+100)for i in range(3)]
        ranges += [(a,a+1)for a in (0x4b39e0,0x4b3a0c,0x4b3fd4,0x4b400c)]
        if extension is not None:ranges+=extension.write_ranges
        if not any(lo<=a and a+n<=hi for lo,hi in ranges):raise RuntimeError(f'monthly write {a:08X}/{n}')
    cpu.hook_add(UC_HOOK_CODE,instruction);cpu.hook_add(UC_HOOK_MEM_WRITE,written)
    entry,stop,returned_sp=(START,STOP,STACK+4)if extension is None else(extension.start,extension.stop,STACK)
    cpu.emu_start(entry,stop,count=1000000)
    if(cpu.reg_read(UC_X86_REG_EIP)!=stop or cpu.reg_read(UC_X86_REG_ESP)!=returned_sp or
        any(cpu.reg_read(reg)!=v for reg,v in preserved)or u32(cpu,0)!=0xffffffff or cpu.reg_read(UC_X86_REG_FPCW)!=0x027f):
        raise RuntimeError('monthly return/register/SEH/control word')
    if blocks!=list(entries.values()):raise RuntimeError('monthly block order')
    if bytes(cpu.mem_read(FLAGS,16384))!=flags or bytes(cpu.mem_read(ZONES,16384))!=zones:raise RuntimeError('changed read-only planes')
    if u32(cpu,OBJECT+0x42)!=f['playback']:raise RuntimeError('changed playback state')
    if bytes(cpu.mem_read(QUEUE+56,16))!=queue[56:]:raise RuntimeError('changed inactive notices')
    output=b''.join(bytes(cpu.mem_read(a,n))for a,n in ((BUILD,16384),(COUNTS,512),(ZONECOUNTS,32),(SCAN,32),(SECTORS,12)))
    output+=b''.join(bytes(cpu.mem_read(a,4))for a in (0x4b3674,0x4b31f0,0x4b3da8,0x4b30cc,0x4b2d94))
    output+=b''.join(bytes(cpu.mem_read(ACCOUNTS+i*112+96,4))for i in range(3))+bytes(cpu.mem_read(0x4b54f8,6))
    output+=b''.join(bytes(cpu.mem_read(a,n))for a,n in ((QUEUE,72),(0x4b4030,34),(0x4d18a0,72),(0x4d1d18,2),(0x4b672c,2)))
    output+=b''.join(bytes(cpu.mem_read(a,1))for a in (0x4b39e0,0x4b3a0c,0x4b3fd4,0x4b400c))+bytes(cpu.mem_read(TLS+20,4))
    output+=struct.pack('<IBh',ui.count(['menu']),['toolbar',5]in ui,-1 if unlocked is None else unlocked)
    if len(output)!=PACKET_SIZE:raise RuntimeError('monthly packing')
    result=dict(case=case,input_sha256=hashlib.sha256(json.dumps(f,sort_keys=True).encode()+building+flags+zones).hexdigest(),
        output_fnv1a=fnv(output),draw_blocks=draws,tile_writes=tile_writes,notices=notices,presentation=ui,unlocked_index=unlocked)
    if extension is not None:
        output+=extension.output(cpu);result.update(extension.result());result['output_fnv1a']=fnv(output)
        result['input_sha256']=hashlib.sha256(bytes.fromhex(result['input_sha256'])+extension.input_packet).hexdigest()
    return result,output,visited


def run(exe,out):
    exe,out=exe.resolve(),out.resolve();root=Path('work/m1').resolve()
    targets=[out/'monthly-callback.json',out/'monthly-callback.bin']
    if not out.is_relative_to(root):raise ValueError('references must stay under work/m1')
    if any(p.resolve()==exe or(p.exists()and p.samefile(exe))for p in targets):raise ValueError('cannot overwrite executable')
    if any(not p.resolve().is_relative_to(root)or p.is_symlink()or(p.exists()and p.stat().st_nlink!=1)for p in targets):raise ValueError('reference targets must be unaliased under work/m1')
    payload=exe.read_bytes()
    if hashlib.sha256(payload).hexdigest()!=HASH:raise ValueError('unsupported executable SHA-256')
    priorities,priority_metadata=notice_priorities(exe.parent);decays,decay_metadata=notice_decay_rates(exe.parent)
    if priorities is None or decays is None:raise ValueError('demo requires original notice resources')
    pe=pefile.PE(data=payload);results=[];outputs=[];visited=set()
    for case in range(CASE_COUNT):
        result,output,instructions=execute(pe,case,(priorities,decays))
        if(result,output,instructions)!=execute(pe,case,(priorities,decays)):raise AssertionError('native monthly repeat differs')
        results.append(result);outputs.append(output);visited.update(instructions)
    out.mkdir(parents=True,exist_ok=True);targets[1].write_bytes(b''.join(outputs))
    targets[0].write_text(json.dumps(dict(exe_sha256=HASH,scope='complete00458959 through RET004591FF, including reached numeric callees',
        environment_adapters=['0047F4AB private CRT TLS pointer','mapped SEH chain FS:0','IsIconic result','00406D3C toolbar request','00406D93 menu request'],
        packing='XBLD16384,counts512,zonecounts32,demand82,notices72,years34,masks72,additional2,groups2,weather4,CRT4,menus4,toolbar1,index2;17207 bytes',
        demo_sha256=DEMO_HASH,demo_environment='seeds0..7; playback0; transport0 and connection0 explicit; masks except saved5=A5; additional/group poison; saved notices with original resources',
        original_resources=[priority_metadata,decay_metadata],unique_instructions=len(visited),cases=results),indent=2)+'\n',encoding='utf-8')
    print(f'{len(results)} repeated complete monthly callbacks; {len(visited)} instructions; FNV{fnv(b"".join(outputs))}')


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--exe',type=Path,required=True);p.add_argument('--out',type=Path,required=True)
    a=p.parse_args();run(a.exe,a.out)
