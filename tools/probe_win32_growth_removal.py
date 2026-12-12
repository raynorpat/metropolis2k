"""Original growth caller through actual general removal and late notice.

Reuses the guarded general-removal machine. Center is an explicit host snapshot
adapter, not physical centering parity; numeric child work is never stubbed.
The selected tile stops before traversal advances, not at a fabricated return.
"""
import argparse,hashlib,json,struct
from pathlib import Path
import pefile
from unicorn.x86_const import UC_X86_REG_EAX,UC_X86_REG_EBP,UC_X86_REG_ESP,UC_X86_REG_EIP,UC_X86_REG_EDI
import probe_win32_bridge_chain as chain
from probe_win32_dispatch import HASH,put,u32
from probe_win32_terrain import interval
from probe_win32_power import function_instructions
from probe_win32_census_history import words

QUEUE,PRIORITIES,ACCOUNTS=0x30b0000,0x30c0000,0x30d0000

class GrowthCaller:
    start=0x429d26
    def __init__(self,underground=False,notice=0,reload_suffix=False,tunnel=False):
        self.underground=underground;self.notice=notice;self.center=0;self.returns=0;self.notices=0
        self.reload_suffix=reload_suffix
        self.child=False;self.admission=[0,0,0];self.removal=[0,0,0]
        self.tunnel=tunnel;self.presents=0
    def numeric_trace_end(self,a):
        # Surface mutations and footprint dirty propagation are compared in
        # full owner packets. Their internal calls are not extra typed effects.
        return 0x44bc2d if self.underground and a==0x43a199 and not self.tunnel else 0x44b000
    def prepare(self,m,f):
        m.mem_map(0,0x1000);put(m,0,0xffffffff)
        self.canaries=[m.reg_read(r)for r in(chain.UC_X86_REG_EBP,chain.UC_X86_REG_EBX,chain.UC_X86_REG_ESI,chain.UC_X86_REG_EDI)]
        put(m,0x4ce6f4,chain.RECEIVER)
        self.f=f;self.root=f['x']*128+f['y'];self.original=bytes(m.mem_read(chain.BUILD+self.root,1));self.zone=bytes(m.mem_read(chain.ZONES+self.root,1))
        for base in(QUEUE,PRIORITIES,ACCOUNTS):m.mem_map(base,0x1000)
        m.mem_write(QUEUE,b''.join(struct.pack('<HH4B',60+i,10-i,50+i,0,1,2)for i in range(9)))
        m.mem_write(PRIORITIES,struct.pack('<80h',*([100]*80)))
        for a,v,n in((0x4b2dc0,QUEUE,4),(0x4b621c,PRIORITIES,4),(0x4b50cc,ACCOUNTS,4),(0x4b677c,64,4),(0x4b3674,3000,4),(0x4b6b74,0,4),(0x4b3914,0,4),(0x4b3a0c,0,1)):
            put(m,a,v,n)
        put(m,chain.ZONES+self.root,0xba if self.underground else 0x80,1)
        if self.underground:put(m,chain.UNDER+self.root,35,1)
        else:put(m,chain.BUILD+self.root,0x51,1)
        if self.tunnel:
            put(m,chain.BUILD+self.root,0x3f,1);put(m,chain.BUILD+self.root-128,0x41,1)
        m.mem_write(chain.STACK,words([chain.STOP,f['x'],f['y']]))
    def instruction(self,m,a,sp,events):
        if a==0x44a2b1 and not self.child:
            if u32(m,sp)!=(0x42ac5d if self.underground else 0x42a124)or m.reg_read(chain.UC_X86_REG_ECX)!=chain.RECEIVER:raise RuntimeError('growth root call binding')
            self.child=True
        if a in(0x479d15,0x46f668):(self.removal if self.child else self.admission)[1 if a==0x479d15 else 2]+=1
        if a==0x4348fc:
            if self.underground or self.center or u32(m,sp)!=0x42a115 or [u32(m,sp+i)&65535 for i in(4,8)]!=[self.f['x'],self.f['y']]:raise RuntimeError(f'growth Center binding {u32(m,sp):08X} {u32(m,sp+4):08X} {u32(m,sp+8):08X}')
            self.center+=1;events.append((16,self.f['x'],self.f['y'],0,None))
            m.mem_write(chain.BUILD+self.root,self.original);m.mem_write(chain.ZONES+self.root,self.zone)
            # Fresh captured receiver zoom differs from the pass-entry value.
            put(m,chain.RECEIVER+0x140,(self.f['receiver']+1)%3,2)
            put(m,0x4ce6f4,chain.ACTIVE)
            m.reg_write(UC_X86_REG_EAX,0);m.reg_write(UC_X86_REG_ESP,sp+4);m.reg_write(UC_X86_REG_EIP,u32(m,sp));return True
        if a in(0x42a124,0x42ac5d):
            if a!=(0x42ac5d if self.underground else 0x42a124):raise RuntimeError('growth child return site')
            self.returns+=1
        if a==0x46b500:
            if self.underground or u32(m,sp)!=0x42a12d or u32(m,sp+4)!=39 or u32(m,sp+8)!=0:raise RuntimeError('growth late notice binding')
            self.notices+=1
        if a==0x42a1bb and self.reload_suffix:m.reg_write(UC_X86_REG_EDI,0xed)
        if a==0x42ac67:m.emu_stop();return True
        return False
    def after_wait(self,m,waits):
        put(m,0x4ce6f4,chain.ACTIVE)
        # Explicit callback edits become the next uninterrupted caller inputs.
        m.mem_write(QUEUE,struct.pack('<HH4B',72,200,9,8,7,6))
        put(m,PRIORITIES+39*2,201,2)
        put(m,0x4b6b74,int(self.notice==1));put(m,0x4b3914,int(self.notice==2))
        if waits==5:
            put(m,chain.BUILD+self.root,0xed,1);put(m,chain.FLAGS+self.root,0x40,1)
    def after_present(self,m):
        self.presents+=1
        if self.tunnel:
            put(m,chain.TLS+20,u32(m,chain.TLS+20)^0xa5123456)
            put(m,0x4b394c,-888);put(m,0x4ce6f4,chain.ACTIVE)
    def writable(self,a,n):return any(lo<=a and a+n<=hi for lo,hi in((0,4),(QUEUE,QUEUE+72),(0x4b677c,0x4b6780),(0x4b08f8,0x4b08fa),(0x4b08f4,0x4b08f8)))
    def finish(self,m,roots,waits):
        if [u32(m,chain.STACK-off)for off in(4,0x2c,0x30,0x34)]!=self.canaries or u32(m,chain.STACK-0x20)!=chain.RECEIVER or u32(m,0)!=0xffffffff:raise RuntimeError('growth saved frame/view/SEH')
        if m.reg_read(UC_X86_REG_EIP)!=0x42ac67 or m.reg_read(UC_X86_REG_EBP)!=chain.STACK-4 or m.reg_read(UC_X86_REG_ESP)!=chain.STACK-0x34:raise RuntimeError('growth tile terminal frame')
        if self.returns!=1 or self.center!=int(not self.underground)or self.notices!=int(not self.underground)or not roots or(not self.underground and not waits):raise RuntimeError(f'growth continuous witness underground={self.underground} returns={self.returns} center={self.center} notices={self.notices} roots={roots} waits={waits}')
        if not self.underground and(bytes(m.mem_read(chain.BUILD+self.root,1))!=b'\xed'or bytes(m.mem_read(chain.FLAGS+self.root,1))!=b'\x40'):raise RuntimeError('final callback suffix target did not survive')
    def packet(self,m):return bytes(m.mem_read(QUEUE,72))+struct.pack('<11I',u32(m,0x4b677c),self.center,self.returns,self.notices,*self.admission,*self.removal,self.presents)

def run(exe,out):
    exe,out=exe.resolve(),out.resolve();root=Path('work/m1').resolve();targets=[out/'growth-removal.json',out/'growth-removal.bin',out/'growth_removal_expected.h']
    if not out.is_relative_to(root)or any(not p.resolve().is_relative_to(root)or p.is_symlink()or(p.exists()and p.stat().st_nlink!=1)or p==exe or(p.exists()and p.samefile(exe))for p in targets):raise ValueError('unaliased outputs must stay under work/m1')
    raw=exe.read_bytes()
    if hashlib.sha256(raw).hexdigest()!=HASH:raise ValueError('unsupported executable')
    pe=pefile.PE(data=raw);image,allowed,imports=chain.context(pe)
    allowed=allowed|{0x4348fc}|interval(pe,0x429d26,0x42ac67)|function_instructions(pe,0x477937)|function_instructions(pe,0x46f668)|function_instructions(pe,0x46b500)
    rows=[];packets=[];seen=set()
    for underground,tunnel in((False,False),(True,False),(True,True)):
        for notice in range(1 if underground else 3):
            baseline=None
            for fill in(0,0x5a,0xa5,0xff):
                consumer=GrowthCaller(underground,notice,tunnel=tunnel);row,packet,visited=chain.execute(pe,168,fill,(image,allowed,imports),consumer);seen.update(visited)
                if baseline is not None and baseline!=(row,packet):raise RuntimeError('growth consumer fill dependence')
                baseline=row,packet
            row.update(underground=underground,notice=notice,tunnel=tunnel);rows.append(row);packets.append(packet)
    try:chain.execute(pe,168,0,(image,allowed,imports),GrowthCaller(False,0,True))
    except RuntimeError as error:
        if 'chain thunk escape 00402301'not in str(error.__cause__):raise
    else:raise RuntimeError('reloaded suffix negative control did not reach excluded work')
    out.mkdir(parents=True,exist_ok=True);targets[0].write_text(json.dumps(dict(exe_sha256=HASH,scope=__doc__,cases=rows,unique_instructions=len(seen)),indent=2)+'\n',encoding='utf-8');targets[1].write_bytes(b''.join(packets))
    targets[2].write_text('// Original growth caller and actual removal; probe_win32_growth_removal.py.\n#pragma once\ninline constexpr unsigned growthRemovalExpected[]={\n'+''.join(f'0x{r["hash"]:08x}u,\n'for r in rows)+'};\n',encoding='utf-8');print('Captured five continuous growth/removal cases, four fills',flush=True)

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--exe',type=Path,required=True);p.add_argument('--out',type=Path,required=True);a=p.parse_args();run(a.exe,a.out)
