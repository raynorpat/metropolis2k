"""Complete native callback pass with positive cached F7 conversion.

Center makes the live F7 predicate false. A later admitted construction still
converts four cells using the captured true gate and live-rotation corner row.
Synthetic lookup inputs are explicit; numeric instructions execute unchanged.
"""
import argparse,hashlib,json,struct
from pathlib import Path
import pefile
import probe_win32_special_zone as base
from probe_win32_growth_scan_context import fixture,ContextContinuation
from probe_win32_dispatch import HASH,put,u32
from unicorn.x86_const import UC_X86_REG_ESP

CORNERS=(0x10,0x20,0x40,0x80,0x20,0x40,0x80,0x10,0x40,0x80,0x10,0x20,0x80,0x10,0x20,0x40)
CELLS=((17,40),(17,41),(18,40),(18,41))
class F7Continuation(ContextContinuation):
    ranges=ContextContinuation.ranges+((0x42b630,0x42b843),)
    def __init__(self,reload_gate=False):
        super().__init__();self.converted=[];self.reload_gate=reload_gate;self.conversion_calls=[]
        if reload_gate:self.ranges+=((0x42b1fd,0x42b559),)
    def prepare(self,m,f):
        super().prepare(m,f);put(m,0x4cf2e2,2,2);put(m,0x4cf391,1,1);m.mem_write(0x4c3f08,struct.pack('<16H',*CORNERS))
    def instruction(self,m,a,visits):
        handled=super().instruction(m,a,visits)
        if a==0x4348fc:
            put(m,base.TLS+20,958)
            if self.reload_gate:put(m,base.STACK-0x24,0)
            for x,y in CELLS:
                for plane,v in((base.BUILD,0x71),(base.ZONES,0x82 if(x,y)==(17,41)else 2),(base.FLAGS,0)):put(m,plane+x*128+y,v,1)
            for x,y in((16,41),(17,42)):put(m,base.FLAGS+x*128+y,0,1)
        if a==0x42b630:
            sp=m.reg_read(UC_X86_REG_ESP);args=tuple(u32(m,sp+i)&65535 for i in(4,8))
            if visits[-1][:2]!=(17,41)or args!=(17,41):raise RuntimeError('F7 helper invocation binding')
            self.conversion_calls.append(args)
        if a==0x42ac67 and visits[-1][:2]==(17,41):
            self.converted=[tuple(m.mem_read(plane+x*128+y,1)[0]for plane in(base.BUILD,base.FLAGS,base.ZONES))for x,y in CELLS]
            if self.converted!=[(0xf7,0xe0,z)for z in(0x20,0x10,0x40,0x80)]or int.from_bytes(m.mem_read(base.COUNTS+0x1ee,2),'little')!=104:raise RuntimeError('positive cached F7 conversion witness')
        return handled
    def finish(self,m,visits):
        packet,diagnostics=super().finish(m,visits)
        if len(self.converted)!=4 or self.conversion_calls!=[(17,41)]:raise RuntimeError('F7 conversion boundary/helper not reached')
        return packet+bytes(v for cell in self.converted for v in cell),dict(diagnostics,converted=self.converted,conversion_calls=self.conversion_calls)

def run(exe,out):
    exe,out=exe.resolve(),out.resolve();root=Path('work/m1').resolve();targets=[out/'growth-scan-f7.json',out/'growth-scan-f7.bin',out/'growth_scan_f7_expected.h']
    if not out.is_relative_to(root)or any(not p.resolve().is_relative_to(root)or p.is_symlink()or(p.exists()and p.stat().st_nlink!=1)or p==exe or(p.exists()and p.samefile(exe))for p in targets):raise ValueError('unaliased outputs must stay under work/m1')
    raw=exe.read_bytes()
    if hashlib.sha256(raw).hexdigest()!=HASH:raise ValueError('unsupported executable')
    pe=pefile.PE(data=raw);baseline=None;seen=set()
    for fill in(0,0x5a,0xa5,0xff):
        row,packet,visited=base.execute(pe,258,fill,fixture(),F7Continuation());seen.update(visited)
        if baseline is not None and baseline!=(row,packet):raise RuntimeError('F7 whole-pass fill dependence')
        baseline=row,packet
    if row['creations']!=[(0x4448e9,(17,29,2))]or [tuple(args)for a,args in row['calls']if a==0x435488 and args[2]==0xf7]!=[(x,y,0xf7)for x,y in CELLS]:raise RuntimeError('aircraft/F7 real child witnesses')
    try:base.execute(pe,258,0,fixture(),F7Continuation(reload_gate=True))
    except RuntimeError as error:
        if str(error)!='positive cached F7 conversion witness':raise
    else:raise RuntimeError('live-gate negative control unexpectedly converted F7')
    out.mkdir(parents=True,exist_ok=True);targets[0].write_text(json.dumps(dict(exe_sha256=HASH,scope=__doc__,unique_instructions=len(seen),case=row),indent=2)+'\n',encoding='utf-8');targets[1].write_bytes(packet);targets[2].write_text('// Native cached F7 conversion; probe_win32_growth_scan_f7.py.\n#pragma once\ninline constexpr unsigned growthScanF7Expected=0x%08xu;\n'%row['hash'],encoding='utf-8');print('Complete native positive F7 callback pass, four literal fills')

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--exe',type=Path,required=True);p.add_argument('--out',type=Path,required=True);a=p.parse_args();run(a.exe,a.out)
