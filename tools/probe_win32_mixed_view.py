"""Original surface roots with independent active-view zoom, with/without labels.

Uses the same explicit raster/font adapters and memory-write guards as the
existing numeric frame probe. The selected root zoom is appended to its input
packet as u16; active-view zoom remains in the original packet and object.
"""
import argparse
import hashlib
import json
from pathlib import Path

import pefile
from probe_win32_dispatch import HASH
from probe_win32_census_history import fnv
from probe_win32_surface_overlay import execute,FILLS


def run(exe,out,boundaries=False):
    exe,out=exe.resolve(),out.resolve();root=Path('work/m1').resolve()
    targets=[out/'mixed-view.json',out/'mixed-view.bin']
    if not out.is_relative_to(root)or any(not p.resolve().is_relative_to(root)or p.is_symlink()or(p.exists()and p.stat().st_nlink!=1)for p in targets):
        raise ValueError('unaliased outputs must stay under work/m1')
    if any(p==exe or(p.exists()and p.samefile(exe))for p in targets):raise ValueError('source overwrite')
    raw=exe.read_bytes()
    if hashlib.sha256(raw).hexdigest()!=HASH:raise ValueError('unsupported PE SHA256')
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();rows=[];packets=[];visited=set()
    for labelled in(False,True):
        for root_zoom in range(3):
            for case in (range(3) if boundaries else range(12)):
                baseline=None;baseline_row=None
                for fill in FILLS:
                    source_case=case*4 if boundaries else case
                    clip=(-1,5,1,1000)if boundaries else None
                    row,packet,seen=execute(pe,image,source_case,fill,labelled=labelled,surface_zoom=root_zoom,clip_override=clip)
                    again,repeated,_=execute(pe,image,source_case,fill,labelled=labelled,surface_zoom=root_zoom,clip_override=clip)
                    if row!=again or packet!=repeated or(baseline is not None and(baseline!=packet or baseline_row!=row)):
                        raise RuntimeError('unstable mixed-view frame')
                    baseline=packet;baseline_row=row
                    rows.append(dict(row,labelled=labelled,root_zoom=root_zoom,fill=fill));packets.append(packet);visited.update(seen)
            print(f'Captured labelled={labelled}, surface root={root_zoom}',flush=True)
    out.mkdir(parents=True,exist_ok=True);targets[1].write_bytes(b''.join(packets))
    targets[0].write_text(json.dumps(dict(exe_sha256=HASH,scope=__doc__,cases=rows,
        boundaries=boundaries,unique_instructions=len(visited),combined_fnv1a=fnv(b''.join(packets))),indent=2)+'\n',encoding='utf-8')
    print(f'{len(rows)} repeated mixed-view cases; {len(visited)} instructions; FNV{fnv(b"".join(packets))}')


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--exe',type=Path,required=True);parser.add_argument('--out',type=Path,required=True)
    parser.add_argument('--boundaries',action='store_true')
    args=parser.parse_args();run(args.exe,args.out,args.boundaries)
