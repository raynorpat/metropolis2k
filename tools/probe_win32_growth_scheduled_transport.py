"""Canonical powered RCI traversal with explicit native root scratch input."""
import argparse, hashlib, json, struct
from pathlib import Path
import pefile
from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EBP, UC_X86_REG_EIP, UC_X86_REG_ESP
import probe_win32_special_zone as base
from probe_win32_growth_scheduled_context import fixture, Continuation as ContextContinuation
from probe_win32_dispatch import HASH, put, u32

TRAFFIC=0x3120000


class Continuation(ContextContinuation):
    ranges=ContextContinuation.ranges+((0x448e20,0x449a75),(0x40f2a6,0x40f2c5),(0x40f2cc,0x40f319),
                                     (0x40f366,0x40f391),(0x40f39b,0x40f3be),(0x423a11,0x423a2e))
    def __init__(self,pe,root=0):
        super().__init__(pe); self.root=root; self.searches=[]; self.root_reads=0; self.pending=None; self.connected=[]
    def prepare(self,m,f):
        m.mem_map(TRAFFIC,0x1000)
        for x in range(64):put(m,0x4b3540+x*4,TRAFFIC+x*64)
        for a in (0x4b11a0,0x4b11a4,0x4b1200):put(m,a,f['initialization']['scalars'][f'{a:08X}'])
        def instruction(cpu,a,n,data):
            if not (0x448baa<=a<0x448ced or a==0x4013c5 or 0x449e31<=a<0x449e43):raise RuntimeError('transport initializer code escape')
        def written(cpu,access,a,n,value,data):
            if not (base.STACK-256<=a and a+n<=base.STACK or 0x4b1ec0<=a and a+n<=0x4b1f80):raise RuntimeError('transport initializer write escape')
        code=m.hook_add(UC_HOOK_CODE,instruction); write=m.hook_add(UC_HOOK_MEM_WRITE,written)
        put(m,base.STACK,base.STOP);m.reg_write(UC_X86_REG_ESP,base.STACK);m.emu_start(0x448baa,base.STOP,count=200)
        m.hook_del(code);m.hook_del(write)
        if m.reg_read(UC_X86_REG_EIP)!=base.STOP or m.reg_read(UC_X86_REG_ESP)!=base.STACK+4:raise RuntimeError('transport initializer return')
        super().prepare(m,f)
    def packet(self,m):
        return super().packet(m)+bytes(m.mem_read(TRAFFIC,4096))+b''.join(bytes(m.mem_read(a,4)) for a in (0x4b11a0,0x4b11a4,0x4b1200))
    def instruction(self,m,a,visits):
        handled=super().instruction(m,a,visits)
        if a==0x4348fc:
            put(m,base.FLAGS+4*128+12,0x40,1)
            for x,y in ((4,13),(4,14),(5,13)):put(m,base.BUILD+x*128+y,0x1d,1)
        if a==0x448e20:
            sp=m.reg_read(UC_X86_REG_ESP);args=tuple(u32(m,sp+i)&65535 for i in (4,8,12,16,20))
            if visits[-1][:2]!=(4,12) or args[:3]!=(4,12,2) or args[4]!=100:raise RuntimeError('scheduled transport arguments')
            self.searches.append(args);self.pending=u32(m,sp);put(m,sp-0x628,self.root,1)
        if a==self.pending:
            self.connected.append(m.reg_read(UC_X86_REG_EAX));self.pending=None
        if a==0x449952 and struct.unpack('<h',m.mem_read(m.reg_read(UC_X86_REG_EBP)-6,2))[0]==1:self.root_reads+=1
        return handled
    def writable(self,a,n):
        return super().writable(a,n) or any(lo<=a and a+n<=hi for lo,hi in ((TRAFFIC,TRAFFIC+4096),(0x4b4068,0x4b5068),(0x4b5508,0x4b550a),(0x4b3024,0x4b3026),(0x4b11a0,0x4b11a8),(0x4b1200,0x4b1204)))
    def finish(self,m,visits):
        packet,diagnostics=super().finish(m,visits)
        if len(self.searches)!=1 or self.connected!=[0] or not self.root_reads or self.pending is not None:raise RuntimeError('reached root scratch/backtrack witness')
        return packet,dict(diagnostics,searches=self.searches,root=self.root,root_reads=self.root_reads,connected=self.connected)


def run(exe,out):
    exe,out=exe.resolve(),out.resolve();targets=[out/'scheduled-transport.json',out/'scheduled-transport.bin',out/'growth_scheduled_transport_expected.h']
    if not out.is_relative_to(Path('work/m1').resolve()) or any(p.is_symlink() or (p.exists() and p.stat().st_nlink!=1) or p.resolve()==exe for p in targets):raise ValueError('unaliased outputs must stay under work/m1')
    raw=exe.read_bytes()
    if hashlib.sha256(raw).hexdigest()!=HASH:raise ValueError('unsupported executable')
    pe=pefile.PE(data=raw);f=fixture(pe);baseline=None;seen=set()
    for fill in (0,0x5a,0xa5,0xff):
        row,packet,visited=base.execute(pe,0,fill,f,Continuation(pe));seen.update(visited)
        if baseline is not None and baseline!=(row,packet):raise RuntimeError('scheduled transport fill dependence')
        baseline=row,packet
    control_baseline=None
    for fill in (0,0x5a,0xa5,0xff):
        control,control_packet,_=base.execute(pe,0,fill,f,Continuation(pe,0xa5))
        if control_baseline is not None and control_baseline!=(control,control_packet):raise RuntimeError('A5 root-cost control fill dependence')
        control_baseline=control,control_packet
    if control['owner_hash']==row['owner_hash']:raise RuntimeError('root cost discriminator missing')
    out.mkdir(parents=True,exist_ok=True)
    targets[0].write_text(json.dumps(dict(exe_sha256=HASH,initialization=f['initialization'],unique_instructions=len(seen),case=row,root_control=control),indent=2)+'\n',encoding='utf-8');targets[1].write_bytes(packet)
    targets[2].write_text('// Computed native powered transport owners; probe_win32_growth_scheduled_transport.py.\n#pragma once\ninline constexpr unsigned growthScheduledTransportExpected[]={0x%08xu,0x%08xu};\n'%(row['before_hash'],row['owner_hash'])+'inline constexpr unsigned growthScheduledTransportA5Expected[]={0x%08xu,0x%08xu};\n'%(control['before_hash'],control['owner_hash']),encoding='utf-8')
    print('Canonical powered transport: four fills and root-cost control',hex(row['owner_hash']))


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--exe',type=Path,required=True);p.add_argument('--out',type=Path,required=True);a=p.parse_args();run(a.exe,a.out)
