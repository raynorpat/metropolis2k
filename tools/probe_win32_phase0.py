"""Continuous original phase0 dispatcher + budget RNG + actual monthly work.

Common increment/calendar prefix executes with autosave disabled. External title,
cursor/status/audio, budget formatting/dialog interval, newspaper constructor/
show/destructor and rendering/wait boundaries are adapted explicitly. Budget
gates, feedback draw, selected music, dispatcher/finance/annual/ledger remain real.
Synthetic factors/resources match the monthly-finance probe, not shipped tables.
"""
import argparse, hashlib, json, struct
from pathlib import Path
import pefile
from unicorn.x86_const import UC_X86_REG_ECX, UC_X86_REG_EIP
from probe_win32_annual_removal import execute, LABELS
from probe_win32_monthly_finance import Finance
from probe_win32_dispatch import HASH,put,u32
from probe_win32_census_history import words,fnv
from probe_win32_terrain import interval
from probe_win32_plant_removal import VIEW,TLS


class Phase0(Finance):
    entry=0x40eb0f
    def __init__(self,profile):
        super().__init__(2);self.phase_profile=profile;self.children=0 if profile in (0,4) else 1
        self.titles=0;self.music=None;self.newspaper=None;self.is_iconic=None
    def setup(self,m):
        super().setup(m);p=self.phase_profile;target=25 if p==0 else 75 if p==4 else 300
        for a,v,n in ((0x4b3a04,target-1,4),(0x4b6b44,0,4),(0x4b3028,LABELS+0x7000,4),
            (0x4b392c,0 if p==0 else 0x80000000,4),(0x4b50b0,1 if p in (1,8) else 0,4),
            (0x4b3fd0,1 if p==4 else 0,4),(0x4b3408,2,2),(0x4b6a8c,VIEW,4),(VIEW+0x1c,0x2222,4)):
            put(m,a,v,n)
        m.mem_write(LABELS+0x7000,words([37]*8+[0xdeadbeef]))
    def instructions(self,pe):
        return super().instructions(pe)|interval(pe,0x40eb0f,0x40ecad)|interval(pe,0x40f0b0,0x40f0be)|interval(pe,0x463c4e,0x463e54)
    def boundaries(self,pe,m):
        result=super().boundaries(pe,m)
        slot=next(s.address for dll in pe.DIRECTORY_ENTRY_IMPORT for s in dll.imports if s.name==b'IsIconic')
        self.is_iconic=u32(m,slot);page=self.is_iconic&~0xfff
        if not any(begin<=page<=end for begin,end,_ in m.mem_regions()):m.mem_map(page,0x1000)
        result.update({self.is_iconic:4,0x46f3fd:8,0x41eacf:0,0x41eae9:4,0x467a2b:4,0x470b2e:0,0x40ecb7:0})
        return result
    def observe(self,m,a):
        super().observe(m,a)
        if a==0x40ebf6 and self.phase_profile==8:
            if bytes(m.mem_read(LABELS+0x7000,32))!=words([91]*8) or (u32(m,0x4b3c1c)&65535)!=7:raise RuntimeError('lost wait edit or early scan clear')
        if a==0x463ced:
            # Entire formatting/dialog body is an external UI interval. Its
            # effects are supplied here, never substituted for numeric finance.
            self.calls.append(23)
            if self.phase_profile==4:put(m,0x4b3c1c,3,2);put(m,0x4b3a04,200)
            m.reg_write(UC_X86_REG_EIP,0x463e2a)
        elif a==0x463e38:
            # CString cleanup belongs to the adapted UI interval above.
            m.reg_write(UC_X86_REG_EIP,0x463e44)
    def boundary(self,m,a,sp,result):
        if a==0x4091cb:
            self.titles+=1;self.calls.append(10 if self.titles==1 else 1)
            if self.titles>1:put(m,0x4b3044,1000)
        elif a==self.is_iconic:
            if u32(m,sp+4)!=0x2222:raise RuntimeError('wrong iconic receiver')
            result=int(self.phase_profile==2)
        elif a==0x46f3fd:
            cursor=u32(m,sp+4)
            if cursor not in (0,24) or u32(m,sp+8)!=0:raise RuntimeError('wrong cursor/status request')
            self.calls.append(20 if cursor==24 else 24)
        elif a==0x41eacf:
            self.calls.append(21)
            if self.phase_profile in (5,6,7):put(m,0x4b677c,(2,0x8000,0x8001)[self.phase_profile-5])
        elif a==0x41eae9:
            self.music=u32(m,sp+4)
            if self.music not in (10016,10005,10002,10010):raise RuntimeError('wrong budget music')
            self.calls.append(22)
        elif a==0x467a2b:
            if u32(m,sp+4)!=0:raise RuntimeError('wrong newspaper constructor')
            self.newspaper=m.reg_read(UC_X86_REG_ECX);result=self.newspaper;self.calls.append(30)
            put(m,0x4b3408,0xffff,2)
        elif a==0x470b2e:
            if m.reg_read(UC_X86_REG_ECX)!=self.newspaper or u32(m,self.newspaper+0x9c)!=0xffffffff:raise RuntimeError('newspaper selection/receiver')
            self.calls.append(31);put(m,0x4b3c1c,7,2);put(m,0x4b3a04,225)
        elif a==0x40ecb7:self.calls.append(32);put(m,0x4b3a04,300)
        else:
            result=super().boundary(m,a,sp,result)
            if a==0x44c72d and self.phase_profile==8 and self.waits==1:
                put(m,0x4b3c1c,7,2);put(m,0x4b3fd0,1);m.mem_write(LABELS+0x7000,words([91]*8))
            return result
        return result
    def output(self,m,packet):
        packet=super().output(m,packet)
        if u32(m,LABELS+0x7020)!=0xdeadbeef:raise RuntimeError('scan reset canary')
        return packet+bytes(m.mem_read(LABELS+0x7000,32))+words([u32(m,0x4b3a04)])+bytes(m.mem_read(0x4b3fe8,2))+bytes(m.mem_read(0x4b3c20,2))+words([self.music is not None,self.music or 0])
    def result(self,m):
        p=self.phase_profile;expected=[10]+([20,21,22,23,24] if p in (3,4,5,6,7) else [])+([1] if p not in (0,4) else [])+([30,31,32] if p in (4,8) else [])
        if self.calls!=expected or self.annual_entries!=(0 if p in (0,4) else 1):raise RuntimeError(f'phase0 boundary order {self.calls}')
        return dict(phase0_profile=p,callbacks=self.calls,music=self.music,annual_entries=self.annual_entries,steps=u32(m,0x4b3a04))


def run(exe,out):
    exe,out=exe.resolve(),out.resolve();root=Path('work/m1').resolve();targets=[out/'phase0.json',out/'phase0_expected.h']
    if not out.is_relative_to(root) or any(not p.resolve().is_relative_to(root) or p.is_symlink() or (p.exists() and p.stat().st_nlink!=1) or p==exe or (p.exists() and p.samefile(exe)) for p in targets):raise ValueError('unaliased outputs must stay under work/m1')
    raw=exe.read_bytes()
    if hashlib.sha256(raw).hexdigest()!=HASH:raise ValueError('unsupported executable SHA256')
    pe=pefile.PE(data=raw);rows=[];visited=set()
    for profile in range(9):
        baseline=None
        for fill in (0,0x5a,0xa5,0xff):
            row,packet,seen=execute(pe,0,fill,Phase0(profile));again,repeated,_=execute(pe,0,fill,Phase0(profile))
            if row!=again or packet!=repeated or (baseline is not None and (row,packet)!=baseline):raise RuntimeError('unstable phase0')
            baseline=(row,packet);visited.update(seen)
        rows.append(row)
    out.mkdir(parents=True,exist_ok=True);targets[0].write_text(json.dumps(dict(exe_sha256=HASH,scope=__doc__,cases=rows,unique_instructions=len(visited)),indent=2)+'\n',encoding='utf-8')
    targets[1].write_text('// Generated by probe_win32_phase0.py; synthetic factors/resources.\n#pragma once\ninline constexpr unsigned Phase0Expected[]={'+','.join('0x'+r['output_fnv1a']+'u' for r in rows)+'};\n',encoding='utf-8')
    print(json.dumps(rows));print(f'{len(visited)} instructions, four fills plus repeats')


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('--exe',type=Path,required=True);parser.add_argument('--out',type=Path,required=True)
    args=parser.parse_args();run(args.exe,args.out)
