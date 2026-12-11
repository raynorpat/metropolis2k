"""Actual dispatcher phase21 calls, uninterrupted monthly/demographic/history.

Shares the guarded monthly harness, adding only initial owners and bounds.
No state is synthesized or copied between the three native calls.
"""
import argparse
import hashlib
import json
from pathlib import Path
import struct

import pefile
from unicorn.x86_const import (UC_X86_REG_ESP,UC_X86_REG_EBP,UC_X86_REG_EBX,
    UC_X86_REG_ESI,UC_X86_REG_EDI,UC_X86_REG_FPCW)
from probe_win32_monthly_callback import (execute,fixture as monthly_fixture,demo,
    GRAPHS,ACCOUNTS,SCAN,COUNTS,STACK,DEMO_HASH)
from probe_win32_census_history import words,fnv
from probe_win32_dispatch import HASH,put,u32,resolve
from probe_win32_power import function_instructions
from probe_win32_terrain import interval
from extract_win32_simulation_tables import notice_priorities,notice_decay_rates

MAXIMA,NA,NB,SCORES,TAXES,QUANTITIES,POP,A,B=(0x3040000+i*0x1000 for i in range(9))
CASES=list(range(40))+list(range(128,136))
FILLS=(0,0x5a,0xa5,0xff)
PACKET_SIZE=20995


class Phase21:
    start,stop=0x40ee40,0x40ee4f
    entries={0x459429:'demographics',0x40f3dc:'history'}
    write_ranges=[(MAXIMA,MAXIMA+64),(NA,NA+16),(NB,NB+16),(SCORES,SCORES+22),
        (QUANTITIES,QUANTITIES+44),(POP,POP+80),(A,A+80),(B,B+80),(GRAPHS,GRAPHS+3328)]
    write_ranges +=[(a,a+n)for a,n in ((0x4b3528,4),(0x4b3c14,4),(0x4b3538,2),(0x4b2dbc,2),
        (0x4b677c,4),(0x4b2028,2),(0x4b2de8,2),(0x4b30cc,4),(0x4b3da8,4),
        (0x4b4060,4),(0x4b50b4,4),(0x4b4010,4),(0x4b31f8,4))]

    def __init__(self,fill):self.fill=fill;self.feedback_draws=0;self.calls=[];self.boundaries=[]

    def fixture(self,case):
        f=monthly_fixture(case)
        f.update(month=(case%3)*5,feedback=0x4567)
        if case<128:
            f['population']=3330
            if case>=32:
                f.update(month=(0,6,11,0,6,0,11,0)[case-32],elapsed=(35,35,35,0,0,40,40,40)[case-32])
                if case==38:f.update(scan=[0]*8,population=0)
                if case==39:f.update(policy=0x80760,summary50b4=131)
        else:
            _,m=demo();f['month']=(m[4]//25)%12
        f['season']=((f['month']+1)%12)//3
        return f

    def setup(self,cpu,pe,f,case):
        for a in (MAXIMA,NA,NB,SCORES,TAXES,QUANTITIES,POP,A,B):cpu.mem_map(a,0x1000)
        graph=[(i*10000+j*73+case*11)*(1 if j%2 else -1) for i in range(16)for j in range(52)]
        for i,v in zip((4,5,7),f['graph']):graph[i*52]=v
        maxima=[i*1000-500 for i in range(16)]
        pop=[100+i*7 for i in range(20)];support_a=[n*(50+i)for i,n in enumerate(pop)];support_b=[n*(30+i*3)for i,n in enumerate(pop)]
        na,nb=[10000,20000,0,5000001],[3000,5000,98765,3500001]
        scores,taxes,quantities=[25+i*3 for i in range(11)],[7]*11,[11+i*3 for i in range(11)]
        ra,rb,control_a=10000,10000,1
        pollution,traffic,value,crime,active,power,water=1000,12345,500,600,12,13,74
        rates=[100]*3;inventory=[1,2,3];percent=0x12345678
        if case>=128:
            data,m=demo();graph=list(struct.unpack('>832I',data['XGRP']))
            # Explicit maxima seed, independent of unavailable live startup state.
            pop=list(m[31:91:3]);support_a=list(m[32:91:3]);support_b=list(m[33:91:3])
            na=list(m[439:455:4]);nb=list(m[440:455:4]);ra,rb,control_a=m[20],m[21],m[22]&65535
            scores=[v&65535 for v in m[91:124:3]];taxes=[v&65535 for v in m[92:124:3]];quantities=list(m[93:124:3])
            pollution,traffic,value,crime=m[13],m[12],m[10],m[11]
            rates=[m[480+i*27]for i in (7,8,9)];inventory=[m[479+i*27]for i in (10,11,12)];percent=m[17]
        for a,v in ((GRAPHS,graph),(MAXIMA,maxima),(NA,na),(NB,nb),(QUANTITIES,quantities),(POP,pop),(A,support_a),(B,support_b)):
            cpu.mem_write(a,words(v))
        cpu.mem_write(SCORES,struct.pack('<11H',*[x&65535 for x in scores]));cpu.mem_write(TAXES,struct.pack('<11H',*[x&65535 for x in taxes]))
        for i in range(16):put(cpu,0x4b5070+i*4,GRAPHS+i*208)
        for a,v in ((0x4b52f0,MAXIMA),(0x4b3910,NA),(0x4b3404,NB),(0x4b2ff4,SCORES),(0x4b3fe0,TAXES),
            (0x4b3ff0,QUANTITIES),(0x4b20b4,POP),(0x4b20bc,A),(0x4b3670,B),(0x4b3528,ra),(0x4b3c14,rb),
            (0x4b5510,pollution),(0x4b52f4,traffic),(0x4b3040,value),(0x4b4054,crime),(0x4b3650,power),(0x4b50b8,water),
            (0x4b4060,percent),(0x4b677c,f['feedback'])):put(cpu,a,v)
        for a,v in ((0x4b3538,control_a),(0x4b1fb4,active),(0x4b3c1c,f['month']),(0x4b2028,0x7ace)):put(cpu,a,v,2)
        for i,v in zip((7,8,9),rates):put(cpu,ACCOUNTS+i*112+100,v)
        for i,v in zip((10,11,12),inventory):put(cpu,ACCOUNTS+i*112+96,v)
        if case<128:
            for i,v in zip((0xd1,0xd6,0xd9),(9,9,16)):put(cpu,COUNTS+i*2,v,2)
        # Extra entry owners in a canonical address-independent order. Tests
        # serialize the same physical owners before calling the reconstruction.
        inputs=((0x4b3528,4),(0x4b3c14,4),(0x4b3538,2),(0x4b2dbc,2),(NA,16),(NB,16),
            (SCORES,22),(TAXES,22),(QUANTITIES,44),(POP,80),(A,80),(B,80),
            (0x4b4060,4),(GRAPHS,3328),(MAXIMA,64),(COUNTS,512),
            (0x4b5510,4),(0x4b52f4,4),(0x4b3040,4),(0x4b4054,4),
            (0x4b3650,4),(0x4b50b8,4),(0x4b1fb4,2),
            *((ACCOUNTS+i*112+100,4)for i in (7,8,9)),
            *((ACCOUNTS+i*112+96,4)for i in (10,11,12)),
            (0x4b2028,2),(0x4b677c,4),(0x4b3c1c,2))
        self.input_packet=b''.join(bytes(cpu.mem_read(a,n))for a,n in inputs)
        cpu.mem_write(STACK-0x800,bytes([self.fill])*0x800)

    def allowed(self,pe):
        allowed=interval(pe,self.start,0x40ee54)|interval(pe,0x459429,0x45a257)|interval(pe,0x40f3dc,0x40f731)
        allowed.update(function_instructions(pe,0x46f668))
        for thunk,target in ((0x402216,0x458959),(0x401244,0x459429),(0x4020c7,0x40f3dc),(0x402bb7,0x46f668)):
            if resolve(pe,thunk)!=target:raise ValueError('phase21 thunk binding')
            allowed.add(thunk)
        return allowed

    def instruction(self,cpu,a):
        if a==0x46f668:self.feedback_draws+=1
        roots={0x458959:0x40ee45,0x459429:0x40ee4a,0x40f3dc:0x40ee4f}
        if a in roots or a in (0x40ee45,0x40ee4a):
            sp=STACK-4 if a in roots else STACK
            preserved=((UC_X86_REG_EBP,0x13572468),(UC_X86_REG_EBX,0x24681357),
                (UC_X86_REG_ESI,0x12344321),(UC_X86_REG_EDI,0x76543210))
            if(cpu.reg_read(UC_X86_REG_ESP)!=sp or any(cpu.reg_read(r)!=v for r,v in preserved)
                or u32(cpu,0)!=0xffffffff or cpu.reg_read(UC_X86_REG_FPCW)!=0x027f):
                raise RuntimeError(f'phase21 boundary frame/register/SEH/control word {a:08X}')
            if a in roots and u32(cpu,sp)!=roots[a]:raise RuntimeError('phase21 root return address')
            self.boundaries.append(f'{a:08X}')
        if a in roots:self.calls.append(f'{a:08X}')

    def output(self,cpu):
        if self.calls!=['00458959','00459429','0040F3DC']or self.feedback_draws!=44:raise RuntimeError('phase21 call/feedback count')
        if self.boundaries!=['00458959','0040EE45','00459429','0040EE4A','0040F3DC']:raise RuntimeError('phase21 boundary order')
        return b''.join(bytes(cpu.mem_read(a,n))for a,n in ((0x4b3528,4),(0x4b3c14,4),(0x4b3538,2),(0x4b2dbc,2),
            (NA,16),(NB,16),(SCORES,22),(TAXES,22),(QUANTITIES,44),(0x4b2028,2),(0x4b2de8,2),
            (POP,80),(A,80),(B,80),(0x4b4060,4),(0x4b50b4,4),(0x4b4010,4),(0x4b677c,4),
            (GRAPHS,3328),(MAXIMA,64),(0x4b31f8,4)))

    def result(self):return dict(fill=f'{self.fill:02X}',feedback_draws=self.feedback_draws,calls=self.calls,
        boundaries=self.boundaries,extra_input_sha256=hashlib.sha256(self.input_packet).hexdigest(),extra_input_fnv1a=fnv(self.input_packet))


def run(exe,out):
    exe,out=exe.resolve(),out.resolve();root=Path('work/m1').resolve();targets=[out/'phase21.json',out/'phase21.bin']
    if not out.is_relative_to(root):raise ValueError('references must stay under work/m1')
    if any(p.resolve()==exe or(p.exists()and p.samefile(exe))for p in targets):raise ValueError('cannot overwrite executable')
    if any(not p.resolve().is_relative_to(root)or p.is_symlink()or(p.exists()and p.stat().st_nlink!=1)for p in targets):raise ValueError('reference targets must be unaliased under work/m1')
    payload=exe.read_bytes()
    if hashlib.sha256(payload).hexdigest()!=HASH:raise ValueError('unsupported executable SHA-256')
    priorities,pm=notice_priorities(exe.parent);decays,dm=notice_decay_rates(exe.parent)
    if priorities is None or decays is None:raise ValueError('original demo notice resources unavailable')
    pe=pefile.PE(data=payload);results=[];outputs=[];visited=set();baseline={}
    for case in CASES:
        for fill in FILLS:
            result,output,instructions=execute(pe,case,(priorities,decays),Phase21(fill))
            if len(output)!=PACKET_SIZE:raise RuntimeError(f'phase21 packing {len(output)}')
            if(result,output,instructions)!=execute(pe,case,(priorities,decays),Phase21(fill)):raise AssertionError('native phase21 repeat differs')
            if case in baseline and baseline[case]!=output:raise AssertionError('phase21 depends on frame fill')
            baseline[case]=output;results.append(result);outputs.append(output);visited.update(instructions)
    out.mkdir(parents=True,exist_ok=True);targets[1].write_bytes(b''.join(outputs))
    targets[0].write_text(json.dumps(dict(exe_sha256=HASH,demo_sha256=DEMO_HASH,
        scope='actual dispatcher0040EE40..0040EE4F, complete monthly/demographic/history callees',
        environment_adapters=['private CRT TLS','mapped SEH FS:0','IsIconic','toolbar/menu requests'],
        original_resources=[pm,dm],packing='monthly packet17207 plus regional12,neighbours32,industries88,modifiers4,cohorts240,summaries12,feedback4,graphs3328,maxima64,share4;20995 bytes',
        unique_instructions=len(visited),cases=results),indent=2)+'\n',encoding='utf-8')
    print(f'{len(results)} repeated phase21 cases; {len(visited)} instructions; FNV{fnv(b"".join(outputs))}')


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--exe',type=Path,required=True);p.add_argument('--out',type=Path,required=True)
    a=p.parse_args();run(a.exe,a.out)
