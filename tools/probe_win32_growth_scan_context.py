"""Native whole scan: Center installs aircraft/RCI, changes live context.

Synthetic RCI class/state/weight inputs match the portable asset-free fixture.
Actual numeric branch, general no-op child, late notice and all traversal run.
Center, bitmap acquisition and the CRT TLS lookup are explicit host adapters.
The active-view getter runs its original body; physical UI parity is not claimed.
"""
import argparse,hashlib,json,struct
from pathlib import Path
import pefile
import probe_win32_special_zone as base
from probe_win32_port_growth import fixture as port_fixture
from probe_win32_dispatch import HASH,put,u32
from probe_win32_growth_access import fnv
from unicorn.x86_const import UC_X86_REG_EAX,UC_X86_REG_ECX,UC_X86_REG_ESP,UC_X86_REG_EIP

SCAN,ACCOUNTS=0x30c0000,0x30d0000

def fixture():
    f=port_fixture(258);planes=list(f['planes']);b,flags,z=map(bytearray,planes[:3])
    for x in range(17,128,4):
        for y in range(25,128,4):b[x*128+y]=0;z[x*128+y]=0
    b[17*128+25]=0x51;flags[17*128+25]=0
    planes[:3]=bytes(b),bytes(flags),bytes(z);f.update(planes=tuple(planes),x=17,y=25,rotation=0,seed=0,full_scan=True,dirty=(11,22,33,44))
    return f

class ContextContinuation:
    ranges=((0x44a2b1,0x44bc2d),(0x46f668,0x46f68d),(0x46b500,0x46b674),(0x42b1b2,0x42b1fd),(0x477937,0x47793d))
    entries=(0x4348fc,0x466050)
    def __init__(self):self.centers=0;self.roots=0;self.returns=0;self.notices=0;self.acquires=0;self.contexts=[];self.rcitotals=[]
    def prepare(self,m,f):
        m.mem_map(0,0x1000);put(m,0,0xffffffff)
        m.mem_map(SCAN,0x1000);put(m,0x4b3028,SCAN);m.mem_write(SCAN,bytes(32))
        m.mem_map(ACCOUNTS,0x1000);put(m,0x4b50cc,ACCOUNTS)
        for a,v,n in((0x4b6780,7,4),(0x4b677c,0,4),(0x4b3674,1,4),(base.COUNTS+0x1ee,0,2),(0x4ce6f4,base.VIEW,4),(base.VIEW+0x34,0x12340000,4),(0x4b6b74,1,4),(0x4b3914,0,4),(0x4cf2e0,4,2),(0x4cf390,2,1),(0x4cf438+8,44,2)):put(m,a,v,n)
        m.mem_write(0x4c3f00,struct.pack('<4H',0x80,0x20,0x40,0x10))
    def instruction(self,m,a,visits):
        sp=m.reg_read(UC_X86_REG_ESP)
        if a==0x429d79:self.contexts.append((int.from_bytes(m.mem_read(0x4b08f8,2),'little'),u32(m,base.STACK-0x24),u32(m,base.STACK-0x20)))
        if a==0x4348fc:
            if self.centers or u32(m,sp)!=0x42a115 or tuple(u32(m,sp+i)&65535 for i in(4,8))!=(17,25):raise RuntimeError('context Center binding')
            self.centers+=1;put(m,base.BUILD+17*128+25,0,1);put(m,0x4b202c,1,2);put(m,base.COUNTS+0x1ee,100,2);put(m,0x4b3674,0);put(m,base.TLS+20,159);put(m,0x4b677c,9)
            for plane,v in((base.BUILD,0xdd),(base.ZONES,8),(base.FLAGS,0x40)):put(m,plane+17*128+29,v,1)
            for y in(33,37):
                put(m,base.BUILD+17*128+y,0x70,1);put(m,base.ZONES+17*128+y,0x82 if y==33 else 0x22,1)
                for x,py in((17,y),(16,y),(18,y),(17,y-1),(17,y+1)):put(m,base.FLAGS+x*128+py,0,1)
            m.reg_write(UC_X86_REG_EAX,0);m.reg_write(UC_X86_REG_ESP,sp+4);m.reg_write(UC_X86_REG_EIP,u32(m,sp));return True
        if a==0x44a2b1:
            if self.roots or u32(m,sp)!=0x42a124 or m.reg_read(UC_X86_REG_ECX)!=base.VIEW or tuple(u32(m,sp+i)&65535 for i in(4,8,12))!=(17,25,1)or m.mem_read(base.BUILD+17*128+25,1)!=b'\0':raise RuntimeError('context real no-op root binding')
            self.roots+=1
        if a==0x466050:
            if self.acquires or u32(m,sp)!=0x44a2c5 or m.reg_read(UC_X86_REG_ECX)!=0x12340000:raise RuntimeError('context bitmap binding')
            self.acquires+=1;m.reg_write(UC_X86_REG_EAX,0x12340100);m.reg_write(UC_X86_REG_ESP,sp+4);m.reg_write(UC_X86_REG_EIP,u32(m,sp));return True
        if a==0x42a124:self.returns+=1
        if a==0x46b500:
            if u32(m,sp)!=0x42a12d or (u32(m,sp+4),u32(m,sp+8))!=(39,0):raise RuntimeError('context late notice binding')
            self.notices+=1
        if a==0x42ac67 and visits and visits[-1][:2]in((17,33),(17,37)):self.rcitotals.append((*visits[-1][:2],u32(m,SCAN+28)))
        return False
    def writable(self,a,n):return any(lo<=a and a+n<=hi for lo,hi in((0,4),(SCAN,SCAN+32),(0x4b677c,0x4b6780)))
    def finish(self,m,visits):
        if (self.centers,self.roots,self.returns,self.notices,self.acquires)!=(1,1,1,1,1)or self.contexts!=[(0x80,1,base.VIEW)]or self.rcitotals!=[(17,33,44),(17,37,44)]or u32(m,0)!=0xffffffff or u32(m,0x4b6780)!=7:raise RuntimeError('context continuous witnesses')
        packet=bytes(m.mem_read(SCAN,32))+bytes(m.mem_read(0x4b677c,4))+bytes(m.mem_read(0x4b202c,2))+bytes(m.mem_read(0x4b3674,4))+struct.pack('<5I',self.centers,self.roots,self.returns,self.notices,self.acquires)
        packet+=struct.pack('<I',len(self.contexts))+b''.join(struct.pack('<3I',*v)for v in self.contexts)+struct.pack('<I',len(self.rcitotals))+b''.join(struct.pack('<3I',*v)for v in self.rcitotals)
        return packet,dict(contexts=self.contexts,rci_totals=self.rcitotals,centers=self.centers,roots=self.roots,returns=self.returns,notices=self.notices,acquires=self.acquires)

def run(exe,out):
    exe,out=exe.resolve(),out.resolve();root=Path('work/m1').resolve();targets=[out/'growth-scan-context.json',out/'growth-scan-context.bin',out/'growth_scan_context_expected.h']
    if not out.is_relative_to(root)or any(not p.resolve().is_relative_to(root)or p.is_symlink()or(p.exists()and p.stat().st_nlink!=1)or p==exe or(p.exists()and p.samefile(exe))for p in targets):raise ValueError('unaliased outputs must stay under work/m1')
    raw=exe.read_bytes()
    if hashlib.sha256(raw).hexdigest()!=HASH:raise ValueError('unsupported executable')
    pe=pefile.PE(data=raw);baseline=None;seen=set()
    for fill in(0,0x5a,0xa5,0xff):
        row,packet,visited=base.execute(pe,258,fill,fixture(),ContextContinuation());seen.update(visited)
        if baseline is not None and baseline!=(row,packet):raise RuntimeError('context whole-pass fill dependence')
        baseline=row,packet
    if row['creations']!=[(0x4448e9,(17,29,2))]:raise RuntimeError('context live airplane orientation witness')
    out.mkdir(parents=True,exist_ok=True);targets[0].write_text(json.dumps(dict(exe_sha256=HASH,scope=__doc__,unique_instructions=len(seen),case=row),indent=2)+'\n',encoding='utf-8');targets[1].write_bytes(packet);targets[2].write_text('// Native callback-installed RCI and aircraft; probe_win32_growth_scan_context.py.\n#pragma once\ninline constexpr unsigned growthScanContextExpected=0x%08xu;\n'%row['hash'],encoding='utf-8');print('Complete native callback-context pass, four literal fills')

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--exe',type=Path,required=True);p.add_argument('--out',type=Path,required=True);a=p.parse_args();run(a.exe,a.out)
