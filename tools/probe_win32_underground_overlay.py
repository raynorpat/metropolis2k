"""Continuous original underground walk/tile/dispatch with disabled labels.

Shares explicit native backend adapters with the surface oracle. No underground
terrain raster or label geometry parity is claimed.
"""
import argparse,hashlib,json
from pathlib import Path
import pefile
from probe_win32_dispatch import HASH
from probe_win32_census_history import fnv
from probe_win32_surface_overlay import execute,underground_fixture,FILLS


def run(exe,out):
    exe,out=exe.resolve(),out.resolve();root=Path('work/m1').resolve();targets=[out/'underground-overlay.json',out/'underground-overlay.bin']
    if not out.is_relative_to(root)or any(not p.resolve().is_relative_to(root)or p.is_symlink()or(p.exists()and p.stat().st_nlink!=1)for p in targets):raise ValueError('unaliased outputs must stay under work/m1')
    if any(p==exe or(p.exists()and p.samefile(exe))for p in targets):raise ValueError('source overwrite')
    raw=exe.read_bytes()
    if hashlib.sha256(raw).hexdigest()!=HASH:raise ValueError('unsupported PE SHA256')
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();rows=[];packets=[];visited=set()
    for case in range(39):
        baseline=None;baseline_row=None
        for fill in FILLS:
            row,packet,seen=execute(pe,image,case,fill,True);again,repeated,_=execute(pe,image,case,fill,True)
            if row!=again or packet!=repeated or(baseline is not None and(baseline!=packet or baseline_row!=row)):raise RuntimeError('unstable underground overlay')
            baseline=packet;baseline_row=row;rows.append(dict(row,fill=fill));packets.append(packet);visited.update(seen)
    out.mkdir(parents=True,exist_ok=True);targets[1].write_bytes(b''.join(packets))
    targets[0].write_text(json.dumps(dict(exe_sha256=HASH,scope=__doc__,fixtures=[underground_fixture(i)for i in range(39)],
        input_extension='surface input packet with raw underground state and XUND16384 inserted after XTHG',
        packing='CRT,feedback,shadow,CRTdraws,feedbackDraws:5*u32; dirty4*i32; XTXT16384; request count u32; requests(kind u8,sprite/x/y/flip4*u16)',
        cases=rows,unique_instructions=len(visited),combined_fnv1a=fnv(b''.join(packets))),indent=2)+'\n',encoding='utf-8')
    print(f'{len(rows)} repeated underground overlay cases; {len(visited)} instructions; FNV{fnv(b"".join(packets))}')

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--exe',type=Path,required=True);p.add_argument('--out',type=Path,required=True)
    a=p.parse_args();run(a.exe,a.out)
