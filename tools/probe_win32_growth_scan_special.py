"""Complete growth passes with actual port/military placement and creation.

Two scan positions retain their original family; other positions in that same
residue class are plain no-ops. Surrounding non-visited cells retain fixture
zones required by the real footprint checks. No numeric child is substituted.
"""
import argparse,hashlib,json
from pathlib import Path
import pefile
import probe_win32_special_zone as base
from probe_win32_port_growth import fixture as port_fixture
from probe_win32_military_growth import fixture as military_fixture
from probe_win32_dispatch import HASH

CASES=(('port',5),('port',9),('port',129),('port',257),('port',258),('port',513),('military',0),('military',256),('military',768))

def fixture(kind,profile):
    f=(port_fixture if kind=='port'else military_fixture)(profile);planes=list(f['planes']);b,flags,z=map(bytearray,planes[:3]);x,y=f['x'],f['y'];old=b[x*128+y];bits=flags[x*128+y]
    for px in range(x,128,4):
        for py in range(y,128,4):b[px*128+py]=0;z[px*128+py]=0
    for py in(y,y+4):
        i=x*128+py;b[i]=old;z[i]=f['zone']if kind=='port'else 7;flags[i]=bits
        if kind=='port':flags[(x-1)*128+py]|=0x40
    planes[:3]=bytes(b),bytes(flags),bytes(z);f['planes']=tuple(planes);f['full_scan']=True;return f

def run(exe,out):
    exe,out=exe.resolve(),out.resolve();root=Path('work/m1').resolve();targets=[out/'growth-scan-special.json',out/'growth-scan-special.bin',out/'growth_scan_special_expected.h']
    if not out.is_relative_to(root)or any(not p.resolve().is_relative_to(root)or p.is_symlink()or(p.exists()and p.stat().st_nlink!=1)or p==exe or(p.exists()and p.samefile(exe))for p in targets):raise ValueError('unaliased outputs must stay under work/m1')
    raw=exe.read_bytes()
    if hashlib.sha256(raw).hexdigest()!=HASH:raise ValueError('unsupported executable')
    pe=pefile.PE(data=raw);rows=[];packets=[];seen=set()
    for case,(kind,profile)in enumerate(CASES):
        baseline=None
        for fill in(0,0x5a,0xa5,0xff):
            r,b,s=base.execute(pe,profile,fill,fixture(kind,profile));seen.update(s)
            if baseline is not None and baseline!=(r,b):raise RuntimeError('special scan fill dependence')
            baseline=r,b
        r.update(case=case,kind=kind);rows.append(r);packets.append(b)
    if not any(len(r['host_events'])>=2 for r in rows)or not any(r.get('sounds')for r in rows)or any(r['host_events']for r in rows if r['kind']=='military'):raise RuntimeError('special scan effect witnesses')
    if rows[3]['creations']!=[(0x444c3e,(17,29))]or rows[4]['creations']!=[(0x4448e9,(17,29,0))]:raise RuntimeError('aircraft scan creation witnesses')
    if rows[5]['creations']!=[(0x444d8a,(17,29)),(0x444d8a,(17,33))]or rows[5]['sounds']!=[0x205]:raise RuntimeError('ship attempt/quota witnesses')
    if [(a['building'],a['accepted'])for a in rows[2]['attempts']]!=[(0xe0,False),(0xe3,True)]*2 or [(a['building'],a['accepted'])for a in rows[8]['attempts']]!=[(0xf9,True)]*2:raise RuntimeError('fallback/military positive witnesses')
    if any(rows[i]['host_events']!=[(17,29,0),(17,33,0)]for i in(0,1,2)):raise RuntimeError('ordered placement invalidation witnesses')
    f9=[tuple(args)for address,args in rows[8]['calls']if address==0x435488 and args[2]==0xf9];pipes=[tuple(args)for address,args in rows[8]['calls']if address==0x435840 and args[2]==0x22]
    expected={(x,y)for x in range(15,18)for y in(*range(27,30),*range(31,34))}
    if len(f9)!=18 or len(pipes)!=18 or {(x,y)for x,y,_ in f9}!=expected or {(x,y)for x,y,_ in pipes}!=expected:raise RuntimeError('positive F9 building/pipe footprint witnesses')
    out.mkdir(parents=True,exist_ok=True);targets[0].write_text(json.dumps(dict(exe_sha256=HASH,scope=__doc__,unique_instructions=len(seen),cases=rows),indent=2)+'\n',encoding='utf-8');targets[1].write_bytes(b''.join(packets));targets[2].write_text('// Original complete special-zone growth passes; probe_win32_growth_scan_special.py.\n#pragma once\ninline constexpr unsigned growthScanSpecialExpected[]={'+','.join(f'0x{r["hash"]:08x}u'for r in rows)+'};\n',encoding='utf-8');print(f'{len(rows)} complete port/military passes, four fills',flush=True)

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--exe',type=Path,required=True);p.add_argument('--out',type=Path,required=True);a=p.parse_args();run(a.exe,a.out)
