"""Original-provider canonical pass with positive cached F7 conversion."""
import argparse, hashlib, json, struct
from pathlib import Path
import pefile
import probe_win32_special_zone as base
from probe_win32_growth_scheduled_context import fixture, Continuation as ContextContinuation
from probe_win32_dispatch import HASH, put, u32
from unicorn.x86_const import UC_X86_REG_ESP

CELLS=((4,15),(4,16),(5,15),(5,16))


class Continuation(ContextContinuation):
    ranges=ContextContinuation.ranges+((0x42b630,0x42b843),)
    def __init__(self,pe,reload_gate=False):
        super().__init__(pe); self.reload_gate=reload_gate; self.conversions=[]; self.converted=[]
        classes=struct.unpack('<86h',pe.get_data(0x4cf2e0-0x400000,172)); states=pe.get_data(0x4cf390-0x400000,86)
        self.f7building=next(0x70+i for i in range(86) if states[i]==1 and classes[i]&2)
        self.corners=struct.unpack('<16H',pe.get_data(0x4c3f08-0x400000,32))
        if reload_gate:self.ranges+=((0x42b1fd,0x42b559),)
    def instruction(self,m,a,visits):
        handled=super().instruction(m,a,visits)
        if a==0x4348fc:
            put(m,base.TLS+20,958); put(m,base.COUNTS+0x1ee,100,2)
            if self.reload_gate:put(m,base.STACK-0x24,0)
            for x,y in CELLS:
                for plane,v in ((base.BUILD,self.f7building),(base.ZONES,(self.masks[0]|2) if (x,y)==(4,16) else 2),(base.FLAGS,0)):
                    put(m,plane+x*128+y,v,1)
        if a==0x42b630:
            sp=m.reg_read(UC_X86_REG_ESP); args=tuple(u32(m,sp+i)&65535 for i in (4,8))
            if visits[-1][:2]!=(4,16) or args!=(4,16):raise RuntimeError('scheduled F7 helper binding')
            self.conversions.append(args)
        if a==0x42ac67 and visits[-1][:2]==(4,16):
            self.converted=[tuple(m.mem_read(plane+x*128+y,1)[0] for plane in (base.BUILD,base.FLAGS,base.ZONES)) for x,y in CELLS]
            if self.converted!=[(0xf7,0xe0,z) for z in (self.corners[i] for i in (4,7,5,6))] or int.from_bytes(m.mem_read(base.COUNTS+0x1ee,2),'little')!=104:
                raise RuntimeError('positive scheduled F7 conversion witness')
        return handled
    def finish(self,m,visits):
        packet,diagnostics=super().finish(m,visits)
        if self.conversions!=[(4,16)] or len(self.converted)!=4:raise RuntimeError('scheduled F7 conversion missing')
        return packet,dict(diagnostics,conversions=self.conversions,converted=self.converted,f7building=self.f7building)


def run(exe,out):
    exe,out=exe.resolve(),out.resolve(); targets=[out/'scheduled-f7.json',out/'scheduled-f7.bin',out/'growth_scheduled_f7_expected.h']
    if not out.is_relative_to(Path('work/m1').resolve()) or any(p.is_symlink() or (p.exists() and p.stat().st_nlink!=1) or p.resolve()==exe for p in targets):raise ValueError('unaliased outputs must stay under work/m1')
    raw=exe.read_bytes()
    if hashlib.sha256(raw).hexdigest()!=HASH:raise ValueError('unsupported executable')
    pe=pefile.PE(data=raw); f=fixture(pe); baseline=None; seen=set()
    for fill in (0,0x5a,0xa5,0xff):
        row,packet,visited=base.execute(pe,0,fill,f,Continuation(pe)); seen.update(visited)
        if baseline is not None and baseline!=(row,packet):raise RuntimeError('scheduled F7 fill dependence')
        baseline=row,packet
    if row['creations']!=[(0x4448e9,(4,8,2))] or [tuple(args) for a,args in row['calls'] if a==0x435488 and args[2]==0xf7]!=[(x,y,0xf7) for x,y in CELLS]:raise RuntimeError('scheduled aircraft/F7 children')
    try:base.execute(pe,0,0,f,Continuation(pe,True))
    except RuntimeError as error:
        if str(error)!='positive scheduled F7 conversion witness':raise
    else:raise RuntimeError('live-gate control unexpectedly converted')
    out.mkdir(parents=True,exist_ok=True)
    targets[0].write_text(json.dumps(dict(exe_sha256=HASH,initialization=f['initialization'],unique_instructions=len(seen),case=row),indent=2)+'\n',encoding='utf-8'); targets[1].write_bytes(packet)
    targets[2].write_text('// Computed native positive F7 owners; probe_win32_growth_scheduled_f7.py.\n#pragma once\ninline constexpr unsigned growthScheduledF7Expected[]={0x%08xu,0x%08xu};\n'%(row['before_hash'],row['owner_hash']),encoding='utf-8')
    print('Canonical original-provider F7: four fills and live-gate negative control',hex(row['owner_hash']))


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__); p.add_argument('--exe',type=Path,required=True); p.add_argument('--out',type=Path,required=True); a=p.parse_args(); run(a.exe,a.out)
