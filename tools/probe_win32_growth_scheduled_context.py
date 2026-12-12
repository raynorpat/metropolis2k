"""Canonical callback-installed aircraft and original-provider RCI scan.

RCI retains the entry corner mask; a runway observes the callback's live rotation.
"""
import argparse, hashlib, json, struct
from pathlib import Path
import pefile
import probe_win32_special_zone as base
from probe_win32_growth_scheduled_callback import fixture as initial_fixture, Continuation as InitialContinuation
from probe_win32_dispatch import HASH, put, u32
from probe_win32_growth_access import fnv

SCAN=0x3110000


def fixture(pe):
    f=initial_fixture(pe)
    f.update(port_growth=True,normal_counts=struct.unpack('<256H',f['counts']),things=bytes(480),vehicle_words=(0,)*4,timer=0,ship=(0,0),
             upper=pe.get_data(0x4d00a0-0x400000,17),lower=pe.get_data(0x4d00b8-0x400000,17),half=pe.get_data(0x4d00d0-0x400000,17))
    return f


class Continuation(InitialContinuation):
    ranges=InitialContinuation.ranges+((0x42b1b2,0x42b1fd),)
    def __init__(self,pe,live_mask=False,old_rotation=False):
        super().__init__(pe,False); self.live_mask=live_mask; self.old_rotation=old_rotation; self.totals=[]
        classes=struct.unpack('<86h',pe.get_data(0x4cf2e0-0x400000,172)); states=pe.get_data(0x4cf390-0x400000,86)
        self.building=next(0x70+i for i in range(86) if states[i]==2 and classes[i]>0)
        self.weight=struct.unpack('<5h',pe.get_data(0x4cf438-0x400000,10))[classes[self.building-0x70]]
        self.masks=struct.unpack('<4H',pe.get_data(0x4c3f00-0x400000,8))
        if not self.weight or self.masks[0]==self.masks[1]: raise RuntimeError('original RCI discriminator unavailable')
    def prepare(self,m,f):
        m.mem_map(SCAN,0x1000); put(m,0x4b3028,SCAN)
        super().prepare(m,f)
        put(m,0x4b3674,1); self.before=self.packet(m)
    def packet(self,m):
        return super().packet(m)+bytes(m.mem_read(SCAN,32))+bytes(m.mem_read(0x4b202c,2))+bytes(m.mem_read(0x4b3674,4))+b''.join(bytes(m.mem_read(a,2)) for a in base.VEHICLE_WORDS)+bytes(m.mem_read(0x4d1870,4))+bytes(m.mem_read(0x4cff5c,2))+bytes(m.mem_read(0x4cff60,2))+bytes(m.mem_read(0x4d1860,2))+bytes(m.mem_read(0x4d1868,2))+bytes(m.mem_read(0x4b3a00,2))+bytes(m.mem_read(0x4b3c24,2))+bytes(m.mem_read(0x4b2de4,2))+bytes(m.mem_read(0x4b3420,2))
    def instruction(self,m,a,visits):
        handled=super().instruction(m,a,visits)
        if a==0x4348fc:
            put(m,0x4b202c,0 if self.old_rotation else 1,2); put(m,0x4b3674,0); put(m,base.TLS+20,159); put(m,0x4b677c,9)
            for plane,v in ((base.BUILD,0xdd),(base.ZONES,8),(base.FLAGS,0x40)): put(m,plane+4*128+8,v,1)
            for y,mask in ((12,self.masks[0]),):
                put(m,base.BUILD+4*128+y,self.building,1); put(m,base.ZONES+4*128+y,mask|2,1)
        if a==0x429dee and self.live_mask and visits and visits[-1][:2]==(4,8): put(m,0x4b08f8,self.masks[1],2)
        if a==0x42ac67 and visits and visits[-1][:2] in ((4,12),(4,16)): self.totals.append((*visits[-1][:2],u32(m,SCAN+28)))
        return handled
    def writable(self,a,n): return super().writable(a,n) or (SCAN<=a and a+n<=SCAN+32)
    def finish(self,m,visits):
        packet,diagnostics=super().finish(m,visits)
        expected=[(4,12,0),(4,16,0)] if self.live_mask else [(4,12,self.weight),(4,16,self.weight)]
        if self.totals!=expected: raise RuntimeError(f'cached RCI mask witness {self.totals}')
        if int.from_bytes(m.mem_read(0x4d1850,2),'little')!=1: raise RuntimeError('airplane not created')
        r=bytes(m.mem_read(base.THINGS+12,12)); orientation=0 if self.old_rotation else 2
        if r[0]!=1 or (r[1]!=orientation if r[5]==0 else r[2]!=orientation*16+3): raise RuntimeError('live aircraft orientation')
        return packet,dict(diagnostics,rcitotals=self.totals,building=self.building,weight=self.weight)


def run(exe,out):
    exe,out=exe.resolve(),out.resolve(); targets=[out/'scheduled-context.json',out/'scheduled-context.bin',out/'growth_scheduled_context_expected.h']
    if not out.is_relative_to(Path('work/m1').resolve()) or any(p.is_symlink() or (p.exists() and p.stat().st_nlink!=1) or p.resolve()==exe for p in targets): raise ValueError('unaliased outputs must stay under work/m1')
    raw=exe.read_bytes()
    if hashlib.sha256(raw).hexdigest()!=HASH: raise ValueError('unsupported executable')
    pe=pefile.PE(data=raw); f=fixture(pe); baseline=None; seen=set()
    for fill in (0,0x5a,0xa5,0xff):
        row,packet,visited=base.execute(pe,0,fill,f,Continuation(pe)); seen.update(visited)
        if baseline is not None and baseline!=(row,packet): raise RuntimeError('scheduled context fill dependence')
        baseline=row,packet
    if row['creations']!=[(0x4448e9,(4,8,2))]: raise RuntimeError('actual aircraft helper binding')
    for kwargs in (dict(live_mask=True),dict(old_rotation=True)):
        control,_,_=base.execute(pe,0,0,f,Continuation(pe,**kwargs))
        if control['owner_hash']==row['owner_hash']: raise RuntimeError('context negative control')
    out.mkdir(parents=True,exist_ok=True)
    targets[0].write_text(json.dumps(dict(exe_sha256=HASH,initialization=f['initialization'],unique_instructions=len(seen),case=row),indent=2)+'\n',encoding='utf-8'); targets[1].write_bytes(packet)
    targets[2].write_text('// Computed native callback context owners; probe_win32_growth_scheduled_context.py.\n#pragma once\ninline constexpr unsigned growthScheduledContextExpected[]={0x%08xu,0x%08xu};\n'%(row['before_hash'],row['owner_hash']),encoding='utf-8')
    print('Canonical original-provider context pass: four fills and two negative controls',hex(row['owner_hash']))


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__); p.add_argument('--exe',type=Path,required=True); p.add_argument('--out',type=Path,required=True); a=p.parse_args(); run(a.exe,a.out)
