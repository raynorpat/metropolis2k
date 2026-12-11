"""Joint original phase22: milestone mutations feed real goal/terminal tail.

No state changes between original calls. Explicit special-offer answer and
sound-disabled frontend capture environment; no model-result adapters.
"""
import argparse
import hashlib
import json
from pathlib import Path
import struct
import pefile
from unicorn.x86_const import UC_X86_REG_EAX,UC_X86_REG_ECX,UC_X86_REG_EIP,UC_X86_REG_ESP
from probe_win32_milestones import Milestone
from probe_win32_special_area import execute,COUNTS,FILLS
from probe_win32_phase22_tail import Tail,goal_bytes
from probe_win32_terminal import START,END,OBJECT,OWNERS,read_state
from probe_win32_power import function_instructions
from probe_win32_dispatch import HASH,put,u32,resolve
from probe_win32_terrain import interval
from probe_win32_census_history import fnv

MILESTONES=(2,5,8,11,14,17,20,23,26,29,32,184,192,216,224,64)
ACCOUNTS=0x3070000
CASE_COUNT=len(MILESTONES)*4
PACKET_SIZE=17196+181


class Phase22(Milestone):
    stop=0x40f0b0
    write_ranges=Milestone.write_ranges+((0x4b551c,0x4b551e),)+tuple((a,a+4)for a in OWNERS)

    def __init__(self):
        super().__init__();self.tail=Tail();self.callback_sp=None;self.text=None

    def fixture(self,pe,case):
        self.variant=case%4;self.mcase=MILESTONES[case//4]
        return super().fixture(pe,self.mcase)

    def setup(self,cpu,pe,f):
        super().setup(cpu,pe,f)
        cpu.mem_map(ACCOUNTS,0x1000);put(cpu,0x4b50cc,ACCOUNTS)
        for offset in(96,208,320):put(cpu,ACCOUNTS+offset,0)
        # Building6 begins at -1. A reached reservation can lower it before
        # the scenario predicate executes, including wrapping count arithmetic.
        goals=[0,0,0,0,0x80000000,0,0,0,0,0,0,6,0,0xffff,0]
        self.tail.f=dict(countdown=1 if self.variant in(1,3)else 2,goals=goals)
        cpu.mem_write(0x4b551c,goal_bytes(self.tail.f))
        runtime=(0 if self.variant==0 else 2 if self.variant==1 else 0x80000000,
                 0x12345678,0x87654321,0xabcdef02,0xa5a5a5a5)
        for a,v in zip(OWNERS,runtime):put(cpu,a,v)
        for a in(0x4b3040,0x4b4010,0x4b50b4,0x4b5510,0x4b4054,0x4b52f4,0x4b50e8):put(cpu,a,0)
        put(cpu,0x4b3044,0 if self.variant<2 else -100001)
        put(cpu,0x4b6bb4,OBJECT);put(cpu,0x4b6c50,0)
        extra=bytes(cpu.mem_read(0x4b551c,48))+struct.pack('<5I',*read_state(cpu))
        extra+=b''.join(bytes(cpu.mem_read(a,4))for a in(0x4b3044,0x4b50e8,0x4b3040,0x4b4010,0x4b50b4,0x4b5510,0x4b4054,0x4b52f4))
        extra+=b''.join(bytes(cpu.mem_read(ACCOUNTS+o,4))for o in(96,208,320))
        self.input_packet+=extra

    def allowed(self,pe):
        # Keep the common break as the stop, while rejecting other cases.
        code={a for a in super().allowed(pe)if not 0x40f05b<=a<self.stop}|interval(pe,START,END)
        for entry in(0x41ea6f,0x46fb3a,0x48f485,0x48f459,0x48f50d,0x48f46b,0x40ff9f):
            code.update(function_instructions(pe,entry))
        for thunk,target in((0x402522,START),(0x401091,0x41ea6f),(0x401d61,0x46fb3a),(0x4028e7,0x423d05)):
            if resolve(pe,thunk)!=target:raise ValueError('joint terminal thunk binding')
            code.add(thunk)
        return code

    def adapter(self,cpu,a):
        if super().adapter(cpu,a):return True
        if a not in(0x48fcb0,0x423d05):return False
        if self.callback_sp is None:raise RuntimeError('joint request outside terminal callback')
        sp=cpu.reg_read(UC_X86_REG_ESP);ret=u32(cpu,sp);string=self.callback_sp-0x1c
        if a==0x48fcb0:
            resource=u32(cpu,sp+4)
            if(cpu.reg_read(UC_X86_REG_ECX)!=string or u32(cpu,string)!=0x4d2c20 or
                (ret,resource)not in((0x40fed3,0x11e),(0x40fefc,0x11d),(0x40ff37,0x11f))):raise RuntimeError('joint terminal text')
            self.text=resource;self.tail.event([1,resource,0,*read_state(cpu)])
            cpu.reg_write(UC_X86_REG_EAX,1);adjust=8
        else:
            resource=u32(cpu,sp+4)
            if(u32(cpu,sp+8)!=string or u32(cpu,sp+12)!=0 or
                (ret,resource,self.text)not in((0x40ff47,0x193,0x11e),(0x40ff0c,0x80,0x11d),(0x40ff47,0x196,0x11f))):raise RuntimeError('joint terminal dialog')
            self.tail.event([2,resource,self.text,*read_state(cpu)]);adjust=4
        cpu.reg_write(UC_X86_REG_ESP,sp+adjust);cpu.reg_write(UC_X86_REG_EIP,ret);return True

    def instruction(self,cpu,a):
        super().instruction(cpu,a);self.tail.instruction(cpu,a)
        if a==START:self.callback_sp=cpu.reg_read(UC_X86_REG_ESP);self.text=None
        if a==0x41ea6f:
            sp=cpu.reg_read(UC_X86_REG_ESP);ret=u32(cpu,sp);resource=u32(cpu,sp+4)
            if(cpu.reg_read(UC_X86_REG_ECX)!=0x4b6a70 or
                (ret,resource)not in((0x40fec6,0x200),(0x40feef,0x201),(0x40ff2a,0x200))):raise RuntimeError('joint terminal sound')
            self.tail.event([0,resource,0,*read_state(cpu)])

    def written(self,address):self.tail.written(address)
    def final_registers(self,initial):
        # Tail's COUNT pointer constant belongs to its standalone address space.
        from unicorn.x86_const import UC_X86_REG_ESI
        return tuple((r,COUNTS if r==UC_X86_REG_ESI and self.tail.count_read else v)for r,v in initial)
    def output(self,cpu):
        first,last=super().output(cpu),self.tail.output(cpu)
        self.output_fingerprints=(fnv(first),fnv(last));return first+last
    def result(self):
        result=super().result();result.update(milestone_output_fnv1a=self.output_fingerprints[0],tail_output_fnv1a=self.output_fingerprints[1],milestone_input_fnv1a=fnv(self.input_packet[:-112]),tail_input_fnv1a=fnv(self.input_packet[-112:]),milestone_case=self.mcase,callback_codes=[c['code']for c in self.tail.calls]);return result


def run(exe,out):
    exe,out=exe.resolve(),out.resolve();root=Path('work/m1').resolve();targets=[out/'phase22.json',out/'phase22.bin']
    if not out.is_relative_to(root):raise ValueError('references must stay under work/m1')
    if any(p.resolve()==exe or(p.exists()and p.samefile(exe))for p in targets):raise ValueError('cannot overwrite executable')
    if any(not p.resolve().is_relative_to(root)or p.is_symlink()or(p.exists()and p.stat().st_nlink!=1)for p in targets):raise ValueError('reference targets must be unaliased under work/m1')
    payload=exe.read_bytes()
    if hashlib.sha256(payload).hexdigest()!=HASH:raise ValueError('unsupported executable SHA-256')
    pe=pefile.PE(data=payload);results=[];outputs=[];visited=set();baseline={}
    for case in range(CASE_COUNT):
        for fill in FILLS:
            result,output,instructions=execute(pe,case,fill,Phase22())
            if len(output)!=PACKET_SIZE:raise RuntimeError('joint phase22 packing')
            if(result,output,instructions)!=execute(pe,case,fill,Phase22()):raise AssertionError('joint native repeat differs')
            if case in baseline and baseline[case]!=output:raise AssertionError('joint phase22 depends on fill')
            baseline[case]=output;results.append(result);outputs.append(output);visited.update(instructions)
    out.mkdir(parents=True,exist_ok=True);targets[1].write_bytes(b''.join(outputs))
    targets[0].write_text(json.dumps(dict(exe_sha256=HASH,scope='joint0040EE54..0040F059 to0040F0B0; real milestone, reservation, goals and ending callbacks',
        packing='milestone17196 followed by tail181;17377 bytes',unique_instructions=len(visited),combined_fnv1a=fnv(b''.join(outputs)),cases=results),indent=2)+'\n',encoding='utf-8')
    print(f'{len(results)} repeated joint phase22 cases; {len(visited)} instructions; FNV{fnv(b"".join(outputs))}')


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--exe',type=Path,required=True);p.add_argument('--out',type=Path,required=True)
    a=p.parse_args();run(a.exe,a.out)
