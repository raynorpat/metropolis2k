"""Actual phase22 milestone block and reached numeric callees, explicit answer.

Extends special-area initial state/code/write bounds only; no changes between
the original notice/setter/reservation/refresh calls. Scenario/terminal tail is
outside this boundary. Frontend requests are recorded at their named roots.
"""
import argparse
import hashlib
import json
from pathlib import Path
import struct
import pefile
from unicorn.x86_const import UC_X86_REG_ECX,UC_X86_REG_ESP,UC_X86_REG_EIP
from probe_win32_special_area import execute,fixture as area_fixture,ZONES,COUNTS,SECTORS,FILLS
from probe_win32_census_history import fnv,words
from probe_win32_dispatch import HASH,put,u32,resolve
from probe_win32_terrain import interval
from probe_win32_power import function_instructions

QUEUE,PRIORITIES,FRAME=0x3062000,0x3063000,0x2003000
CASE_COUNT=232
PACKET_SIZE=17196


class Milestone:
    start,stop=0x40ee54,0x40eef9
    write_ranges=((0,4),(QUEUE,QUEUE+56),(0x4b3c10,0x4b3c12),
        (0x4d18a0,0x4d18e8),(0x4d1d18,0x4d1d1a),(0x4b672c,0x4b672e))

    def __init__(self):self.events=[];self.f=None;self.offer_prefix=None

    def fixture(self,pe,case):
        result=area_fixture(case-64 if case>=64 else 0);f=result[0]
        thresholds=struct.unpack('<11I',pe.get_data(0xce8d4,44))
        f.update(index=3 if case>=64 else case//3 if case<33 else(case-33)%10,
            policy=0,mask5=0,years=[0]*17,disabled=0,suppressed=0)
        f['population']=thresholds[f['index']]+1
        if case<33:f['population']=(max(0,thresholds[f['index']]-1),thresholds[f['index']],thresholds[f['index']]+1)[case%3]
        if 33<=case<64:
            f.update(population=0xffffffff,seed=case,mask5=(0,1,16,0x80000000,0xffffffff)[case%5],
                policy=0x20000 if case%2 else 0,disabled=1 if case%4>=2 else 0,suppressed=1 if case%4 in(1,3)else 0)
            if case%3==0:f['years'][12:16]=[2100]*4
        elif case<33:f['seed']=case
        self.f=f;return result

    def setup(self,cpu,pe,f):
        cpu.mem_map(0,0x1000);put(cpu,0,0xffffffff)
        for a in (QUEUE,PRIORITIES):cpu.mem_map(a,0x1000)
        self.queue=b''.join(struct.pack('<Hh4B',i,-10,50+i,0,1,2)for i in range(9))
        cpu.mem_write(QUEUE,self.queue);cpu.mem_write(PRIORITIES,struct.pack('<80h',*[(i*3)%17-8 for i in range(80)]))
        cpu.mem_write(0x4d18a0,words([f['mask5']if i==5 else 0xa5a5a5a5 for i in range(18)]))
        cpu.mem_write(0x4b4030,struct.pack('<17h',*f['years']))
        for a,v in ((0x4b2dc0,QUEUE),(0x4b621c,PRIORITIES),(0x4b6a8c,FRAME),(0x4b3674,f['population']),
            (0x4b3640,f['policy']),(0x4b6b74,f['disabled']),(0x4b3914,f['suppressed'])):put(cpu,a,v)
        put(cpu,0x4b3c10,f['index'],2);put(cpu,0x4d1d18,0x5a5a,2);put(cpu,0x4b672c,0x6b6b,2)
        inputs=((QUEUE,72),(PRIORITIES,160),(0x4d18a0,72),(0x4b4030,34),(0x4d1d18,2),(0x4b672c,2),
            (0x4b3674,4),(0x4b3c10,2),(0x4b3640,4),(0x4b6b74,4),(0x4b3914,4))
        self.input_packet=b''.join(bytes(cpu.mem_read(a,n))for a,n in inputs)

    def allowed(self,pe):
        code=interval(pe,self.start,self.stop)|interval(pe,0x4353dd,0x435466)
        for entry in (0x46b500,0x45a5e2):code.update(function_instructions(pe,entry))
        for thunk,target in ((0x402d6f,0x46f3fd),(0x40297d,0x46b500),(0x4021a3,0x4771c6),
            (0x401640,0x4353dd),(0x401d1b,0x40f806),(0x402487,0x45a5e2),
            (0x40169f,0x406d3c),(0x4012f8,0x406d93)):
            if resolve(pe,thunk)!=target:raise ValueError('milestone thunk binding')
            code.add(thunk)
        return code

    def event(self,cpu,kind,first=0,second=0):
        self.events.append([kind,first,second,u32(cpu,0x4d18b4),int.from_bytes(cpu.mem_read(0x4b3c10,2),'little')])

    def adapter(self,cpu,a):
        if a not in (0x46f3fd,0x4771c6,0x406d3c,0x406d93):return False
        sp=cpu.reg_read(UC_X86_REG_ESP);ret=u32(cpu,sp);adjust=4
        if a==0x46f3fd:
            mode=u32(cpu,sp+4)
            if(cpu.reg_read(UC_X86_REG_ECX)!=0x4b6a70 or u32(cpu,sp+8)!=0 or
                (ret,mode)not in ((0x40ee84,24),(0x40eef9,0))):raise RuntimeError('milestone cursor request')
            self.event(cpu,0,mode);adjust=12
        elif a==0x4771c6:
            if ret not in (0x40eea6,0x40eeeb):raise RuntimeError('milestone newspaper menu request')
            self.event(cpu,1)
        else:
            if cpu.reg_read(UC_X86_REG_ECX)!=FRAME:raise RuntimeError('milestone frame request')
            if a==0x406d3c:
                if ret!=0x435455 or u32(cpu,sp+4)!=5:raise RuntimeError('milestone toolbar request')
                self.event(cpu,3);adjust=8
            else:
                if ret not in(0x435462,0x45a6e5):raise RuntimeError('milestone availability menu request')
                self.event(cpu,4)
        cpu.reg_write(UC_X86_REG_ESP,sp+adjust);cpu.reg_write(UC_X86_REG_EIP,ret);return True

    def special_effect(self,cpu,effect):self.event(cpu,5 if effect[0]==0 else 6,effect[1],effect[2])
    def instruction(self,cpu,a):
        expected={0x46b500:(0x40ee99,12),0x40f806:(0x40eec4,4),0x45a5e2:(0x40eee1,4)}
        if a in expected:
            ret,depth=expected[a];sp=cpu.reg_read(UC_X86_REG_ESP)
            if sp!=0x2008000-depth or u32(cpu,sp)!=ret:raise RuntimeError('milestone callee entry frame')
            if a==0x46b500 and(u32(cpu,sp+4)&65535!=3 or u32(cpu,sp+8)&255!=self.f['index']):raise RuntimeError('milestone notice arguments')

            if a==0x40f806:self.offer_prefix=fnv(self.packet(cpu))

    def output(self,cpu):
        if u32(cpu,0)!=0xffffffff or bytes(cpu.mem_read(QUEUE+56,16))!=self.queue[56:]:raise RuntimeError('milestone SEH/inactive notices')
        index=int.from_bytes(cpu.mem_read(0x4b3c10,2),'little');old=self.f['index']
        if index not in(old,old+1)or len(self.events)>10:raise RuntimeError('milestone index/events')
        if self.events and(self.events[0][:3]!=[0,24,0]or self.events[-1][:3]!=[0,0,0]or sum(e[0]==1 for e in self.events)!=2):raise RuntimeError('milestone frontend bracket/order')
        return self.packet(cpu)

    def packet(self,cpu):
        index=int.from_bytes(cpu.mem_read(0x4b3c10,2),'little');old=self.f['index']
        output=b''.join(bytes(cpu.mem_read(a,n))for a,n in ((ZONES,16384),(COUNTS,512),(SECTORS,32),
            (0x4b50e4,1),(0x4b6780,4),(0x4b3c10,2),(QUEUE,72),(0x4d18a0,72),(0x4d1d18,2),(0x4b672c,2)))
        output+=struct.pack('<B',len(self.events))+b''.join(struct.pack('<BhhIH',*e)for e in self.events+[[0,0,0,0,0]]*(10-len(self.events)))
        return output+struct.pack('<H',old if index!=old else 0xffff)

    def result(self):return dict(progression_events=self.events,offer_prefix_fnv1a=self.offer_prefix,
        extra_input_sha256=hashlib.sha256(self.input_packet).hexdigest(),extra_input_fnv1a=fnv(self.input_packet))


def run(exe,out):
    exe,out=exe.resolve(),out.resolve();root=Path('work/m1').resolve();targets=[out/'milestones.json',out/'milestones.bin']
    if not out.is_relative_to(root):raise ValueError('references must stay under work/m1')
    if any(p.resolve()==exe or(p.exists()and p.samefile(exe))for p in targets):raise ValueError('cannot overwrite executable')
    if any(not p.resolve().is_relative_to(root)or p.is_symlink()or(p.exists()and p.stat().st_nlink!=1)for p in targets):raise ValueError('reference targets must be unaliased under work/m1')
    payload=exe.read_bytes()
    if hashlib.sha256(payload).hexdigest()!=HASH:raise ValueError('unsupported executable SHA-256')
    pe=pefile.PE(data=payload);results=[];outputs=[];visited=set();baseline={};prefix_baseline={}
    for case in range(CASE_COUNT):
        for fill in FILLS:
            result,output,instructions=execute(pe,case,fill,Milestone())
            if len(output)!=PACKET_SIZE:raise RuntimeError(f'milestone packing {len(output)}')
            if(result,output,instructions)!=execute(pe,case,fill,Milestone()):raise AssertionError('native milestone repeat differs')
            if case in baseline and baseline[case]!=output:raise AssertionError('milestone depends on frame fill')
            prefix=result['offer_prefix_fnv1a']
            if case in prefix_baseline and prefix_baseline[case]!=prefix:raise AssertionError('offer prefix depends on frame fill')
            prefix_baseline[case]=prefix
            baseline[case]=output;results.append(result);outputs.append(output);visited.update(instructions)
    out.mkdir(parents=True,exist_ok=True);targets[1].write_bytes(b''.join(outputs))
    targets[0].write_text(json.dumps(dict(exe_sha256=HASH,scope='actual milestone0040EE54..0040EEF9 and reached numeric callees; scenario/terminal tail excluded',
        environment_adapters=['0046F3FD cursor/app presentation request','004771C6 newspaper menu request','00406D3C toolbar mark5','00406D93 menu request','special-area message/centering adapters'],
        packing='XZON/counts/sector/special/Game16933,index2,notices72,masks72,additional2,groups2,eventCount1,ten11-byte event slots(kind/first/second/mask5/index),oldIndex2;17196 bytes',
        unique_instructions=len(visited),cases=results),indent=2)+'\n',encoding='utf-8')
    print(f'{len(results)} repeated milestone cases; {len(visited)} instructions; FNV{fnv(b"".join(outputs))}')


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--exe',type=Path,required=True);p.add_argument('--out',type=Path,required=True)
    a=p.parse_args();run(a.exe,a.out)
