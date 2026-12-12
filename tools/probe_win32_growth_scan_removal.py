"""Original complete growth pass through real general removal and later tiles.

Uses the existing explicit Center/Present/wait snapshots. Numeric children and
all remaining traversal/footer instructions execute unchanged through normal
cdecl return. Physical callback parity is outside this numeric capture.
"""
import argparse,hashlib,json,struct
from pathlib import Path
import pefile
import probe_win32_bridge_chain as chain
from probe_win32_growth_removal import GrowthCaller
from probe_win32_dispatch import HASH,u32,put
from probe_win32_terrain import interval
from probe_win32_power import function_instructions
from probe_win32_growth_access import fnv

class WholeCaller(GrowthCaller):
    root_returns=1
    def __init__(self,underground=False,notice=0,tunnel=False):
        super().__init__(underground,notice,tunnel=tunnel);self.visits=[];self.footers=0;self.initializing=False;self.offset_writes=[];self.initialized=False;self.proximity=[];self.resource_initializers=[]
    def initialize(self,m):
        # App startup initializes these24 code-defined transport offsets. Later
        # vacant zoned cells must run the real proximity predicate, not skip it.
        self.initializing=True;m.emu_start(0x448baa,chain.STOP,count=200)
        if m.reg_read(chain.UC_X86_REG_EIP)!=chain.STOP or m.reg_read(chain.UC_X86_REG_ESP)!=chain.STACK+4:raise RuntimeError('growth transport offset initializer return')
        expected=((0,1),(1,0),(0,-1),(-1,0),(0,2),(2,0),(0,-2),(-2,0),(0,3),(3,0),(0,-3),(-3,0),(1,1),(-1,1),(1,-1),(-1,-1),(2,1),(-2,1),(2,-1),(-2,-1),(1,2),(-1,2),(1,-2),(-1,-2))
        if struct.unpack('<48i',m.mem_read(0x4b1ec0,192))!=tuple(v for p in expected for v in p)or len(self.offset_writes)!=48:raise RuntimeError('growth transport offset initializer stores')
        self.initialized=True
        self.initializing=False;m.reg_write(chain.UC_X86_REG_ESP,chain.STACK)
    def writable(self,a,n):
        if self.initializing and 0x4b1ec0<=a and a+n<=0x4b1f80:self.offset_writes.append((a,n));return True
        return super().writable(a,n)
    def instruction(self,m,a,sp,events):
        if a==0x42ac67:return False
        if a==0x44a2b1 and self.child and m.reg_read(chain.UC_X86_REG_ECX)!=chain.ACTIVE:raise RuntimeError('whole growth nested receiver binding')
        if a==0x448d3d:self.proximity.append((u32(m,sp+4)&65535,u32(m,sp+8)&65535,len(self.visits)))
        if a==0x4328ed:
            if u32(m,sp)!=0x42dd5e:raise RuntimeError('whole growth resource initializer caller')
            self.resource_initializers.append(m.reg_read(chain.UC_X86_REG_ECX))
        if a==0x429dee:self.visits.append((m.reg_read(chain.UC_X86_REG_EBX)&65535,m.reg_read(chain.UC_X86_REG_ESI)&65535,m.reg_read(chain.UC_X86_REG_EDI)&65535,m.reg_read(chain.UC_X86_REG_EAX)&255))
        if a==0x42ac98:self.footers+=1
        return super().instruction(m,a,sp,events)
    def finish(self,m,roots,waits):
        if m.reg_read(chain.UC_X86_REG_EIP)!=chain.STOP or m.reg_read(chain.UC_X86_REG_ESP)!=chain.STACK+4 or any(m.reg_read(r)!=v for r,v in zip((chain.UC_X86_REG_EBP,chain.UC_X86_REG_EBX,chain.UC_X86_REG_ESI,chain.UC_X86_REG_EDI),self.canaries)):raise RuntimeError('whole growth removal return frame')
        expected=[(x,y)for x in range(self.f['x'],128,4)for y in range(self.f['y'],128,4)]
        if [(x,y)for x,y,_,_ in self.visits]!=expected or self.footers!=1 or u32(m,0x4b394c)!=0xfffffc18 or u32(m,0)!=0xffffffff:raise RuntimeError('whole growth removal traversal/footer/SEH')
        if self.returns!=self.root_returns or self.center!=self.root_returns*int(not self.underground)or self.notices!=self.root_returns*int(not self.underground)or not roots:raise RuntimeError('whole growth removal child witness')
        if not self.initialized or self.proximity!=[(24,28,26)]or self.resource_initializers!=([chain.RECEIVER]if self.underground else[chain.ACTIVE,chain.RECEIVER]):raise RuntimeError('whole growth reached helper/initialization receipts')
        if not self.underground and m.mem_read(chain.BUILD+self.root,1)!=b'\xed':raise RuntimeError('whole growth suffix callback target')
    def packet(self,m):return super().packet(m)+struct.pack('<I',len(self.visits))+b''.join(struct.pack('<HHBB',*v)for v in self.visits)

class TwoRoots(WholeCaller):
    root_returns=2
    def after_wait(self,m,waits):
        super().after_wait(m,waits)
        if waits==5:
            put(m,chain.BUILD+28*128+28,0x51,1);put(m,chain.ZONES+28*128+28,0,1);put(m,chain.FLAGS+28*128+28,0,1)
    def instruction(self,m,a,sp,events):
        if a==0x4348fc and self.center==1:
            if u32(m,sp)!=0x42a115 or [u32(m,sp+i)&65535 for i in(4,8)]!=[28,28]:raise RuntimeError('second Center binding')
            self.center+=1;events.append((16,28,28,0,None));put(m,chain.BUILD+28*128+28,0,1);put(m,chain.RECEIVER+0x140,0,2)
            m.reg_write(chain.UC_X86_REG_EAX,0);m.reg_write(chain.UC_X86_REG_ESP,sp+4);m.reg_write(chain.UC_X86_REG_EIP,u32(m,sp));return True
        result=super().instruction(m,a,sp,events)
        if a==0x42a124:self.child=False
        return result
    def finish(self,m,roots,waits):
        super().finish(m,roots,waits)
        if len(roots)!=3 or roots[-1]!=(28,28,1,0,0)or waits!=5:raise RuntimeError('second root must use callback-installed tile and fresh zoom')

class MetadataRoots(TwoRoots):
    MIC,VALUE,CRIME,POLLUTION=0x30e0000,0x30f0000,0x3100000,0x3110000
    def prepare(self,m,f):
        super().prepare(m,f);self.metadata_feedback=0;self.metadata_stores=0
        for base in(self.MIC,self.VALUE,self.CRIME,self.POLLUTION):m.mem_map(base,0x10000)
        m.mem_write(self.MIC,bytes([0xa5])*1200);put(m,self.MIC,0xfb,1);put(m,0x4b3fec,self.MIC)
        for table,base in((0x4b3ca8,self.VALUE),(0x4b30d8,self.CRIME),(0x4b3428,self.POLLUTION)):
            for x in range(64):put(m,table+x*4,base+x*64)
        cell=14*64+16
        for base,value in((self.VALUE,32),(self.CRIME,64),(self.POLLUTION,96)):put(m,base+cell,value,1)
    def after_wait(self,m,waits):
        super().after_wait(m,waits)
        if waits==5:
            for base,value in((chain.BUILD,0xfb),(chain.ZONES,0x80),(chain.FLAGS,0x40),(chain.TEXT,51)):put(m,base+28*128+32,value,1)
    def instruction(self,m,a,sp,events):
        self.last_pc=a
        result=super().instruction(m,a,sp,events)
        if a==0x46f668 and not self.child and self.visits[-1][:2]==(28,32):self.admission[2]-=1;self.metadata_feedback+=1
        return result
    def writable(self,a,n):
        if self.MIC<=a<self.MIC+1200:
            if a!=self.MIC+1 or n!=1 or self.last_pc!=0x42a3f2 or self.visits[-1]!=(28,32,0xfb,0x80)or self.metadata_feedback!=1:raise RuntimeError('cross-tile metadata store binding')
            self.metadata_stores+=1;return True
        return super().writable(a,n)
    def finish(self,m,roots,waits):
        super().finish(m,roots,waits)
        if self.visits[51]!=(28,32,0xfb,0x80)or self.metadata_feedback!=1 or self.metadata_stores!=1 or m.mem_read(self.MIC+1,1)!=b'\x04':raise RuntimeError('cross-tile metadata admission/update witness')
    def packet(self,m):return super().packet(m)+b''.join(bytes(m.mem_read(a,n))for a,n in((self.MIC,1200),(self.VALUE,4096),(self.CRIME,4096),(self.POLLUTION,4096)))

def run(exe,out):
    exe,out=exe.resolve(),out.resolve();root=Path('work/m1').resolve();targets=[out/'growth-scan-removal.json',out/'growth-scan-removal.bin',out/'growth_scan_removal_expected.h']
    if not out.is_relative_to(root)or any(not p.resolve().is_relative_to(root)or p.is_symlink()or(p.exists()and p.stat().st_nlink!=1)or p==exe or(p.exists()and p.samefile(exe))for p in targets):raise ValueError('unaliased outputs must stay under work/m1')
    raw=exe.read_bytes()
    if hashlib.sha256(raw).hexdigest()!=HASH:raise ValueError('unsupported executable')
    pe=pefile.PE(data=raw);image,allowed,imports=chain.context(pe);allowed=allowed|{0x4348fc,0x4013c5}|interval(pe,0x429d26,0x42aca4)|interval(pe,0x448baa,0x448ced)|interval(pe,0x449e31,0x449e43)|interval(pe,0x448d3d,0x448e20)|function_instructions(pe,0x477937)|function_instructions(pe,0x46f668)|function_instructions(pe,0x46b500)
    rows=[];packets=[];seen=set()
    for case in range(7):
        baseline=None
        for fill in(0,0x5a,0xa5,0xff):
            caller=MetadataRoots()if case==6 else TwoRoots()if case==5 else WholeCaller(case>=3,case%3,tunnel=case==4);row,packet,visited=chain.execute(pe,168,fill,(image,allowed,imports),caller);seen.update(visited)
            row.update(profile=case,visits=caller.visits)
            if baseline is not None and baseline!=(row,packet):raise RuntimeError('whole growth removal fill dependence')
            baseline=row,packet
        rows.append(row);packets.append(packet)
    out.mkdir(parents=True,exist_ok=True);targets[0].write_text(json.dumps(dict(exe_sha256=HASH,scope=__doc__,unique_instructions=len(seen),cases=rows),indent=2)+'\n',encoding='utf-8');targets[1].write_bytes(b''.join(packets));targets[2].write_text('// Original complete growth pass and real removal; probe_win32_growth_scan_removal.py.\n#pragma once\ninline constexpr unsigned growthScanRemovalExpected[]={'+','.join(f'0x{fnv(p):08x}u'for p in packets)+'};\n',encoding='utf-8');print('Seven complete growth/removal profiles, four fills',flush=True)

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--exe',type=Path,required=True);p.add_argument('--out',type=Path,required=True);a=p.parse_args();run(a.exe,a.out)
