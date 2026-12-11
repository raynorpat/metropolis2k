"""Actual0040EEF9..0040F059 goals/countdown/bankruptcy and real ending calls."""
import argparse
import hashlib
import json
from pathlib import Path
import struct
import pefile
from unicorn.x86_const import (UC_X86_REG_ESP,UC_X86_REG_EBP,UC_X86_REG_EBX,UC_X86_REG_ESI,UC_X86_REG_EDI)
from probe_win32_terminal import execute,fixture as terminal_fixture,read_state,START as CALLBACK,STACK,FILLS
from probe_win32_dispatch import HASH,put,u32,resolve
from probe_win32_census_history import fnv,words
from probe_win32_terrain import interval

COUNTS,ACCOUNTS=0x3000000,0x3001000
CASE_COUNT=152
REGS=(UC_X86_REG_EBP,UC_X86_REG_EBX,UC_X86_REG_ESI,UC_X86_REG_EDI)
SCALARS=(0x4b3674,ACCOUNTS+96,ACCOUNTS+208,ACCOUNTS+320,0x4b3044,0x4b50e8,
    0x4b3040,0x4b4010,0x4b50b4,0x4b5510,0x4b4054,0x4b52f4)


def signed16(v):return (v&65535)-65536 if v&32768 else v&65535


def fixture(case):
    group,v=divmod(case,8);f=terminal_fixture(v);f['code']=0;f['state'][0]=1
    f.update(countdown=1,goals=[1000,100,200,300,10000,500,60,80,1000,1000,1000,0xd1,0xd9,3,4],
        values=[1000,100,200,300,10005,5,500,60,80,1000,1000,1000],counts=[0]*256)
    g,s,counts=f['goals'],f['values'],f['counts'];counts[0xd1]=3;counts[0xd9]=4
    if group==0:
        f['countdown']=2
        if v in(0,7):f['state'][0]=0
        if v==2:f['state'][0]=0xffffffff
        if 3<=v<=6:s[0]=999;f['countdown']=(0,1,2,0xffff)[v-3]
        if v==7:s[4]=(-100001)&0xffffffff
    elif group<=13:
        criterion=group-1;goal=criterion if criterion<11 else criterion+2;base=g[goal]
        if v<3:actual=base+v-1
        else:
            actual=(0,0xffffffff,0x8000 if criterion>=11 else 0x80000000,0x7fff if criterion>=11 else 0x7fffffff,0xffffffff)[v-3]
            g[goal]=0xffffffff if v==7 else 0
        if criterion<4:s[criterion]=actual
        elif criterion==4:s[4]=(actual+s[5])&0xffffffff
        elif criterion<11:s[criterion+1]=actual
        else:counts[g[11 if criterion==11 else 12]]=actual&65535
    elif group==14:
        counts[0]=0x8000
        if v in(0,2,6):g[11]=0;g[13]=32767
        if v in(1,2):g[12]=0;g[14]=32767
        if v in(3,4,5,7):g[11]=255;g[13]=0xfffffffe if v in(3,5)else 0 if v==4 else 32767;counts[255]=0x8000 if v==7 else 0xffff
        if v in(5,6):g[12]=255;g[14]=0 if v==5 else 0xffffffff;counts[255]=0xffff
    elif group==15:
        if v<4:f['state'][0]=0;f['countdown']=2;s[4]=(-100000,-100001,-2147483648,2147483647)[v]&0xffffffff
        elif v in(4,5):s[4]=(-100001)&0xffffffff;g[4]=0x80000000 if v==5 else g[4]
        elif v==6:s[4]=0x80000000;s[5]=1;g[4]=0x7fffffff
        else:s[4]=0x7fffffff;s[5]=50;g[4]=0x80000000
    elif group==16:
        if v==0:g[6]=0xffffffff;s[7]=0x80000000
        elif v==1:g[7]=0xffffffff;s[8]=0x80000000
        elif v in(2,3):g[6]=0x8000;s[7]=0xffff7fff if v==2 else 0xffff8000
        elif v in(4,5):g[7]=0x8000;s[8]=0x80000000 if v==4 else 0xffff8000
        elif v==6:g[8:11]=[0x80000000]*3;s[9:12]=[0xffffffff]*3
        else:g[8:11]=[0x7fffffff]*3;s[9:12]=[0x80000000]*3
    elif group==17:
        if v<6:
            i=v//2;g[8+i]=0x80000000 if v%2==0 else 0x7fffffff;s[9+i]=0xffffffff if v%2==0 else 0x80000000
        elif v==6:s[4]=0x7fffffff;s[5]=0xffffffff;g[4]=0
        else:s[4]=0x80000000;s[5]=0xffffffff;g[4]=0x80000001
    else:
        f['state'][0]=0x80000000 if v==0 else 2;f['countdown']=(2,0,0xffff,1)[v%4];s[0]=999;s[4]=(-100001 if v<4 else -100000)&0xffffffff
    return f


def goal_bytes(f):
    g=f['goals'];return struct.pack('<H6I2h3I2B2h',f['countdown'],*[v&0xffffffff for v in g[:6]],
        signed16(g[6]),signed16(g[7]),*[v&0xffffffff for v in g[8:11]],g[11],g[12],signed16(g[13]),signed16(g[14]))


class Tail:
    start,stop=0x40eef9,0x40f0b0
    write_ranges=((0x4b551c,0x4b551e),)
    def __init__(self):self.calls=[];self.active=None;self.count_read=False
    def fixture(self,case):self.f=fixture(case);return self.f
    def setup(self,cpu,f):
        for a in(COUNTS,ACCOUNTS):cpu.mem_map(a,0x1000)
        cpu.mem_write(0x4b551c,goal_bytes(f));cpu.mem_write(COUNTS,struct.pack('<256H',*[v&65535 for v in f['counts']]))
        put(cpu,0x4b30c8,COUNTS);put(cpu,0x4b50cc,ACCOUNTS)
        for a,v in zip(SCALARS,f['values']):put(cpu,a,v)
        self.input_packet=bytes(cpu.mem_read(0x4b551c,48))+b''.join(bytes(cpu.mem_read(a,4))for a in SCALARS)+bytes(cpu.mem_read(COUNTS,512))+struct.pack('<5I',*read_state(cpu))
    def allowed(self,pe):
        if resolve(pe,0x402522)!=CALLBACK:raise ValueError('tail callback thunk')
        return interval(pe,0x40eef9,0x40f05b)|{0x402522}
    def instruction(self,cpu,a):
        if a in(0x40effc,0x40f01c):self.count_read=True
        if a==CALLBACK:
            sp=cpu.reg_read(UC_X86_REG_ESP);ret=u32(cpu,sp);code=signed16(u32(cpu,sp+4))
            if sp!=STACK-8 or ret not in(0x40f040,0x40f056)or self.active is not None:raise RuntimeError('tail callback entry frame')
            self.active=dict(code=code,events=[],stop=False,sp=sp,ret=ret,regs=[cpu.reg_read(r)for r in REGS],seh=u32(cpu,0));self.calls.append(self.active)
        if a in(0x40f040,0x40f056):
            call=self.active
            if(call is None or a!=call['ret']or cpu.reg_read(UC_X86_REG_ESP)!=call['sp']+4 or
                [cpu.reg_read(r)for r in REGS]!=call['regs']or u32(cpu,0)!=call['seh']or u32(cpu,0x4d27d0)!=0):raise RuntimeError('tail callback return frame/register/SEH/modal')
            self.active=None
    def event(self,item):
        if self.active is None:raise RuntimeError('tail event outside callback')
        self.active['events'].append(item)
    def written(self,a):
        if a==0x4b6b70:
            if self.active is None:raise RuntimeError('tail stop outside callback')
            self.active['stop']=True
    def final_registers(self,initial):return tuple((r,COUNTS if r==UC_X86_REG_ESI and self.count_read else v)for r,v in initial)
    def output(self,cpu):
        if self.active is not None or len(self.calls)>2:raise RuntimeError('tail callback completion/count')
        if bytes(cpu.mem_read(0x4b551e,46))!=goal_bytes(self.f)[2:]:raise RuntimeError('tail changed goals')
        output=struct.pack('<5IHB',*read_state(cpu),int.from_bytes(cpu.mem_read(0x4b551c,2),'little'),len(self.calls))
        for call in self.calls+[dict(code=0,events=[],stop=False)]*(2-len(self.calls)):
            events=call['events']
            if len(events)not in(0,3):raise RuntimeError('tail callback event count')
            output+=struct.pack('<hB',call['code'],len(events))+b''.join(struct.pack('<BHH5I',*e)for e in events+[[0]*8]*(3-len(events)))+struct.pack('<B',call['stop'])
        if len(output)!=181:raise RuntimeError('tail packing')
        return output
    def result(self):return dict(callback_codes=[c['code']for c in self.calls],extra_input_fnv1a=fnv(self.input_packet),extra_input_sha256=hashlib.sha256(self.input_packet).hexdigest())


def run(exe,out):
    exe,out=exe.resolve(),out.resolve();root=Path('work/m1').resolve();targets=[out/'phase22-tail.json',out/'phase22-tail.bin']
    if not out.is_relative_to(root):raise ValueError('references must stay under work/m1')
    if any(p.resolve()==exe or(p.exists()and p.samefile(exe))for p in targets):raise ValueError('cannot overwrite executable')
    if any(not p.resolve().is_relative_to(root)or p.is_symlink()or(p.exists()and p.stat().st_nlink!=1)for p in targets):raise ValueError('reference targets must be unaliased under work/m1')
    payload=exe.read_bytes()
    if hashlib.sha256(payload).hexdigest()!=HASH:raise ValueError('unsupported executable SHA-256')
    pe=pefile.PE(data=payload);results=[];outputs=[];visited=set();baseline={}
    for case in range(CASE_COUNT):
        for fill in FILLS:
            result,output,instructions=execute(pe,case,fill,Tail())
            if(result,output,instructions)!=execute(pe,case,fill,Tail()):raise AssertionError('native tail repeat differs')
            if case in baseline and baseline[case]!=output:raise AssertionError('tail depends on frame fill')
            baseline[case]=output;results.append(result);outputs.append(output);visited.update(instructions)
    out.mkdir(parents=True,exist_ok=True);targets[1].write_bytes(b''.join(outputs))
    targets[0].write_text(json.dumps(dict(exe_sha256=HASH,scope='actual0040EEF9..0040F059 ending at common dispatcher break0040F0B0; actual ending callbacks',
        environment='shared terminal sound-disabled/text/dialog capture contract',packing='runtime20,countdown2,callCount1,two79-byte(code2,eventCount1,three25-byte events,stop1) slots;181 bytes',
        unique_instructions=len(visited),combined_fnv1a=fnv(b''.join(outputs)),cases=results),indent=2)+'\n',encoding='utf-8')
    print(f'{len(results)} repeated tail cases; {len(visited)} instructions; FNV{fnv(b"".join(outputs))}')


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--exe',type=Path,required=True);p.add_argument('--out',type=Path,required=True)
    a=p.parse_args();run(a.exe,a.out)
