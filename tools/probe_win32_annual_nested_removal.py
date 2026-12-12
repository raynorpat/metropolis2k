"""Original general removal with bridge->size2 ordinary shadowing bridge->C9 and sequential C9 children.

Synthetic inputs extend the established bridge probe; its actual code, writes,
callee frames, per-call bitmap binding and four-fill guards remain in force.
This is component evidence for the annual consumer, not a new full annual trace.
"""
import argparse,hashlib,json
from pathlib import Path
import pefile
from probe_win32_dispatch import HASH
from probe_win32_bridge_chain import execute,context

def run(exe,out):
    exe,out=exe.resolve(),out.resolve();root=Path('work/m1').resolve();targets=[out/'annual-nested-removal.json',out/'annual-nested-removal.bin',out/'annual_nested_removal_expected.h']
    if not out.is_relative_to(root)or any(not p.resolve().is_relative_to(root)or p.is_symlink()or(p.exists()and p.stat().st_nlink!=1)or p==exe or(p.exists()and p.samefile(exe))for p in targets):raise ValueError('unaliased outputs must stay under work/m1')
    raw=exe.read_bytes()
    if hashlib.sha256(raw).hexdigest()!=HASH:raise ValueError('unsupported executable')
    pe=pefile.PE(data=raw);cache=context(pe);rows=[];packets=[];seen=set()
    for case in(188,189):
        baseline=None
        for fill in(0,0x5a,0xa5,0xff):
            row,packet,visited=execute(pe,case,fill,cache);seen.update(visited)
            if baseline is not None and baseline!=(row,packet):raise RuntimeError('nested removal fill dependence')
            baseline=row,packet
        row,packet=baseline
        expected=[0x61,0x70,0xc9]if case==188 else[0x61,0xc9,0xc9]
        if [r[3]for r in row['roots']]!=expected:raise RuntimeError('missing actual recursive/sibling calls')
        depths=[sp-row['entry_sp'][0]for sp in row['entry_sp']]
        if depths!=([0,-0xb8,-0x170]if case==188 else[0,-0xb8,-0xb8]):raise RuntimeError('incorrect native call topology')
        rows.append(row);packets.append(packet)
    out.mkdir(parents=True,exist_ok=True);targets[0].write_text(json.dumps(dict(exe_sha256=HASH,scope=__doc__,unique_instructions=len(seen),cases=rows),indent=2)+'\n',encoding='utf-8');targets[1].write_bytes(b''.join(packets))
    targets[2].write_text('// Actual native three-level and sequential-child removal.\n#pragma once\ninline constexpr unsigned annualNestedRemovalExpected[]={'+','.join(hex(r['hash'])+'u'for r in rows)+'};\n',encoding='utf-8')
    print('2 nested/sibling compositions, four fills,',len(seen),'instructions; roots',[r['roots']for r in rows])

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--exe',type=Path,required=True);p.add_argument('--out',type=Path,required=True);a=p.parse_args();run(a.exe,a.out)
