"""Continuous surface/underground numeric frames with normalized labels enabled.

At44033C record prepared text then jump440428cleanup, excluding only subsequent
font/box/measurement rendering effects. Backend adapters remain explicit.
"""
import argparse,hashlib,json
from pathlib import Path
import pefile
from probe_win32_dispatch import HASH
from probe_win32_census_history import fnv
from probe_win32_surface_overlay import execute,FILLS


def run(exe,out):
    exe,out=exe.resolve(),out.resolve();root=Path('work/m1').resolve();targets=[out/'labelled-view.json',out/'labelled-view.bin']
    if not out.is_relative_to(root)or any(not p.resolve().is_relative_to(root)or p.is_symlink()or(p.exists()and p.stat().st_nlink!=1)for p in targets):raise ValueError('unaliased outputs must stay under work/m1')
    if any(p==exe or(p.exists()and p.samefile(exe))for p in targets):raise ValueError('source overwrite')
    raw=exe.read_bytes()
    if hashlib.sha256(raw).hexdigest()!=HASH:raise ValueError('unsupported PE SHA256')
    pe=pefile.PE(data=raw);image=pe.get_memory_mapped_image();rows=[];packets=[];visited=set()
    for underground in(False,True):
        for case in range(12):
            baseline=None;baseline_row=None
            for fill in FILLS:
                row,packet,seen=execute(pe,image,case,fill,underground,True);again,repeated,_=execute(pe,image,case,fill,underground,True)
                if row!=again or packet!=repeated or(baseline is not None and(baseline!=packet or baseline_row!=row)):raise RuntimeError('unstable labelled view')
                baseline=packet;baseline_row=row;rows.append(dict(row,underground=underground,fill=fill));packets.append(packet);visited.update(seen)
    out.mkdir(parents=True,exist_ok=True);targets[1].write_bytes(b''.join(packets))
    targets[0].write_text(json.dumps(dict(exe_sha256=HASH,scope=__doc__,input_extension='base overlay packet plus rotation u16,names128,normalized labels6400',
        output_extension='base overlay packet plus labels6400,event count u32,events(sprite9 or label30 bytes)',
        label_event='kind2,x,y,marker,length:5*u8; text25 canonical padding',
        cases=rows,unique_instructions=len(visited),combined_fnv1a=fnv(b''.join(packets))),indent=2)+'\n',encoding='utf-8')
    print(f'{len(rows)} repeated labelled-view cases; {len(visited)} instructions; FNV{fnv(b"".join(packets))}')

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--exe',type=Path,required=True);p.add_argument('--out',type=Path,required=True)
    a=p.parse_args();run(a.exe,a.out)
