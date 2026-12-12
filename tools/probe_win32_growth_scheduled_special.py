"""Canonical original-provider port placement and military base growth."""
import argparse, hashlib, json, struct
from pathlib import Path
import pefile
import probe_win32_special_zone as base
from probe_win32_growth_scheduled_callback import Continuation as InitialContinuation
from probe_win32_initial_utilities import capture
from probe_win32_dispatch import HASH, put


def fixture(pe,military):
    b,flags,z,alt,terrain,under,text=[bytearray(n) for n in (16384,16384,16384,32768,16384,16384,16384)]
    flags[:]=bytes([0x80])*16384;b[1]=0xc6
    if military:
        for x in range(3,6):
            for y in (*range(7,10),*range(11,14)):z[x*128+y]=7
    else:
        for y in range(1,6):b[128+y]=0xdd
        for y in (8,12):z[4*128+y]=8
    counts=[0]*256
    for tile,id in enumerate(b):
        if z[tile]&15!=7:counts[id]+=1
    packed=struct.pack('<256H',*counts)
    init,output=capture(pe,0,([b,flags,alt,z,terrain,text],bytes(32768),packed,()),crt_seed=3)
    return dict(planes=(bytes(b),output[-16384:],bytes(z),bytes(alt),bytes(terrain),bytes(under),bytes(text)),counts=packed,
                x=0,y=0,zone=7 if military else 8,zoom=0,automatic=1,origin=(0,0),labels=0,rotation=0,dirty=(11,22,33,44),ddcount=0,
                seed=init['seed_after'],sectors=(18,)+(0,)*15 if military else (0,)*16,military_mode=5 if military else 0,full_scan=True,
                port_growth=True,normal_counts=tuple(counts),things=bytes(480),vehicle_words=(0,)*4,timer=0,ship=(0,0),
                upper=pe.get_data(0x4d00a0-0x400000,17),lower=pe.get_data(0x4d00b8-0x400000,17),half=pe.get_data(0x4d00d0-0x400000,17),initialization=init)


class Continuation(InitialContinuation):
    def __init__(self,pe,military):super().__init__(pe,False);self.military=military
    def prepare(self,m,f):
        super().prepare(m,f)
        for i in range(1500):m.mem_write(base.METRICS+i*8+4,struct.pack('<2H',8,8))
        put(m,0x4b301c,0,2);self.before=self.packet(m)
    def packet(self,m):
        return super().packet(m)+bytes(m.mem_read(base.SECTORS,32))+bytes(m.mem_read(0x4b301c,2))+b''.join(bytes(m.mem_read(a,2)) for a in base.VEHICLE_WORDS)+bytes(m.mem_read(0x4d1870,4))+bytes(m.mem_read(0x4cff5c,2))+bytes(m.mem_read(0x4cff60,2))+bytes(m.mem_read(0x4d1860,2))+bytes(m.mem_read(0x4d1868,2))+b''.join(bytes(m.mem_read(a,2)) for a in (0x4b3a00,0x4b3c24,0x4b2de4,0x4b3420))
    def instruction(self,m,a,visits):return False
    def finish(self,m,visits):
        if self.military:
            for x in range(3,6):
                for y in (*range(7,10),*range(11,14)):
                    if m.mem_read(base.BUILD+x*128+y,1)[0]!=0xf9 or m.mem_read(base.UNDER+x*128+y,1)[0]!=0x22:raise RuntimeError('scheduled F9 footprint')
            if int.from_bytes(m.mem_read(base.SECTORS+30,2),'little')!=18:raise RuntimeError('military sector count')
        elif [m.mem_read(base.BUILD+4*128+y,1)[0] for y in (8,12)]!=[0xe1,0xea]:raise RuntimeError('port updated-count selection')
        packet=self.packet(m)
        return packet,dict(before_hash=base.fnv(self.before),owner_hash=base.fnv(packet))


def run(exe,out):
    exe,out=exe.resolve(),out.resolve();targets=[out/'scheduled-special.json',out/'scheduled-special.bin',out/'growth_scheduled_special_expected.h']
    if not out.is_relative_to(Path('work/m1').resolve()) or any(p.is_symlink() or (p.exists() and p.stat().st_nlink!=1) or p.resolve()==exe for p in targets):raise ValueError('unaliased outputs must stay under work/m1')
    raw=exe.read_bytes()
    if hashlib.sha256(raw).hexdigest()!=HASH:raise ValueError('unsupported executable')
    pe=pefile.PE(data=raw);rows=[];packets=[];seen=set()
    for military in (False,True):
        f=fixture(pe,military);baseline=None
        for fill in (0,0x5a,0xa5,0xff):
            row,packet,visited=base.execute(pe,0,fill,f,Continuation(pe,military));seen.update(visited)
            if baseline is not None and baseline!=(row,packet):raise RuntimeError('scheduled special fill dependence')
            baseline=row,packet
        if [(a['building'],a['accepted']) for a in row['attempts']]!=([(0xf9,True)]*2 if military else [(0xe1,True),(0xea,True)]):raise RuntimeError('special child selection/acceptance')
        if row['host_events']!=([] if military else [(4,8,0),(4,12,0)]):raise RuntimeError('special ordered invalidations')
        rows.append(dict(military=military,initialization_configuration=dict(variant=0,crt_seed=3),initialization=f['initialization'],**row));packets.append(packet)
    out.mkdir(parents=True,exist_ok=True);targets[0].write_text(json.dumps(dict(exe_sha256=HASH,unique_instructions=len(seen),cases=rows),indent=2)+'\n',encoding='utf-8');targets[1].write_bytes(b''.join(packets))
    targets[2].write_text('// Computed native port/military owners; probe_win32_growth_scheduled_special.py.\n#pragma once\ninline constexpr unsigned growthScheduledSpecialExpected[][2]={\n'+''.join('{0x%08xu,0x%08xu},\n'%(r['before_hash'],r['owner_hash']) for r in rows)+'};\n',encoding='utf-8');print('Canonical port/military: four literal fills, ordered placements and F9 footprints')


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--exe',type=Path,required=True);p.add_argument('--out',type=Path,required=True);a=p.parse_args();run(a.exe,a.out)
