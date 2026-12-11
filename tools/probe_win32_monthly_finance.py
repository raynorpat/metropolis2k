"""Complete00463EEC with real annual/plant/ledger helpers.

Shares the guarded annual-removal native engine. External title/menu/hint0 view
refresh/message, graphics/audio/wait boundaries are explicit. Settlement factors
are a labeled synthetic in-memory overlay (including zero), not shipped values.
"""
import argparse, hashlib, json, struct
from pathlib import Path
import pefile
from probe_win32_annual_removal import execute, ACCOUNTS, MICRO, LABELS
from probe_win32_plant_removal import ACTIVE, VIEW, TLS
from probe_win32_dispatch import HASH, put, u32
from probe_win32_census_history import words, fnv
from probe_win32_power import function_instructions
from probe_win32_terrain import interval


class Finance:
    entry=0x463eec
    def __init__(self,profile):
        self.profile=profile;self.children=0 if profile in (0,1,5) else 1
        self.receiver=ACTIVE;self.calls=[];self.annual_entries=0;self.enable=None;self.waits=0
    def setup(self,m):
        for i in range(16):
            accrual=(i*123456789+25)&0xffffffff
            m.mem_write(ACCOUNTS+i*112,bytes(112))
            for offset,value in ((96,(i+1)*3),(100,i+2),(104,accrual),(108,0xdeadbeef)):put(m,ACCOUNTS+i*112+offset,value)
        factors=[(-2,-1,0,1,2,32767,-32768)[i%7] for i in range(16)]
        if self.profile==9:
            factors=[1]*16
            for i in range(16):put(m,ACCOUNTS+i*112+104,1200 if i==0 else 0)
        m.mem_write(0x4d1d40,struct.pack('<16h',*factors))
        for a,v,n in ((0x4b3c1c,1 if self.profile==0 else 0,2),(0x4b392c,0 if self.profile==1 else 0x80000000,4),
            (0x4b50b0,0,4),(0x4b3640,0,4),(0x4b50e8,0,4),(0x4b301c,0,2),(0x4b3044,1000,4)):
            put(m,a,v,n)
        if self.profile==9:put(m,0x4b3044,2147483647)
        put(m,LABELS+0x4004,0x1111)
        put(m,0x4b2dc0,LABELS+0x6000);put(m,0x4b621c,LABELS+0x5000)
    def instructions(self,pe):
        return interval(pe,0x463eec,0x464307)|set(function_instructions(pe,0x424101))
    def boundaries(self,pe,m):
        slot=next(s.address for dll in pe.DIRECTORY_ENTRY_IMPORT for s in dll.imports if s.name==b'EnableMenuItem')
        self.enable=u32(m,slot);page=self.enable&~0xfff
        if not any(begin<=page<=end for begin,end,_ in m.mem_regions()):m.mem_map(page,0x1000)
        return {0x4091cb:0,0x408d44:4,0x409e11:0,self.enable:12}
    def observe(self,m,a):
        if a==0x440a94:self.annual_entries+=1
    def message(self,m,message,sp):
        if message!=0x124 or [u32(m,sp+8),u32(m,sp+12)]!=[0,0xffffffff]:raise RuntimeError('unexpected finance message arguments')
        self.calls.append(0x124)
        if self.profile in (3,8):
            put(m,0x4b3c1c,11,2);put(m,ACCOUNTS+96,11);put(m,ACCOUNTS+100,13)
        if self.profile==8:
            put(m,TLS+20,3);put(m,0x4b3044,2147483647);put(m,0x4b50d4,0);put(m,0x4b6b74,0)
    def boundary(self,m,a,sp,result):
        if a==0x4091cb:
            self.calls.append(1)
            if self.profile in (3,7,8):put(m,0x4b3044,-10);put(m,0x4b50b0,0x80000000)
            if self.profile==4:
                self.receiver=VIEW;put(m,VIEW+0x140,0,2);put(m,VIEW+0x142,0)
                put(m,0x4b3c1c,3,2);put(m,0x4b392c,7);put(m,0x4b3044,1000)
            if self.profile==5:m.mem_write(MICRO+9,b'\0')
        elif a==0x408d44:
            if u32(m,sp+4)!=2:raise RuntimeError('unexpected menu lookup')
            result=LABELS+0x4000
        elif a==self.enable:
            if [u32(m,sp+i) for i in (4,8,12)]!=[0x1111,0,0x401]:raise RuntimeError('unexpected menu enable')
            self.calls.append(2)
            if self.profile in (3,8):put(m,0x4b3044,1000);put(m,0x4b50b0,99)
        elif a==0x409e11:
            self.calls.append(3)
            if u32(m,0x4b50b0)!=0:raise RuntimeError('auto budget was not cleared before hint0 refresh')
            if self.profile in (3,8):put(m,0x4b50b0,2)
        elif a==0x44c72d:
            self.waits+=1
            if self.profile==4 and self.waits==1:put(m,0x4b3c1c,11,2)
            if self.profile==6 and self.waits==1:put(m,0x4b3044,-10);put(m,0x4b50b0,0x80000000)
            if self.profile==7 and self.waits==1:put(m,0x4b3044,1000);put(m,0x4b50b0,0)
        return result
    def output(self,m,packet):
        if any(u32(m,ACCOUNTS+i*112+108)!=0xdeadbeef for i in range(16)):raise RuntimeError('account canary changed')
        packet+=b''.join(bytes(m.mem_read(ACCOUNTS+i*112,108)) for i in range(16))
        packet+=bytes(m.mem_read(0x4b3c1c,2))+words([u32(m,a) for a in (0x4b392c,0x4b50b0,0x4b3640,0x4b677c,0x4b6780)])+bytes(m.mem_read(LABELS+0x6000,72))
        return packet+words([len(self.calls),*self.calls])
    def result(self,m):
        expected=[] if self.profile<2 else [1,2,3,0x124] if self.profile in (3,6,8) else [1]
        if self.calls!=expected or self.annual_entries!=(0 if self.profile<2 else 1):raise RuntimeError('finance boundary order')
        return dict(finance_profile=self.profile,callbacks=self.calls,annual_entries=self.annual_entries,month=u32(m,0x4b3c1c)&65535)


def run(exe,out):
    exe,out=exe.resolve(),out.resolve();targets=[out/'monthly-finance.json',out/'monthly_finance_expected.h']
    if not out.is_relative_to(Path('work/m1').resolve()) or any(not p.resolve().is_relative_to(Path('work/m1').resolve()) or p.is_symlink() or (p.exists() and p.stat().st_nlink!=1) or p==exe or (p.exists() and p.samefile(exe)) for p in targets):raise ValueError('unaliased outputs must stay under work/m1')
    raw=exe.read_bytes()
    if hashlib.sha256(raw).hexdigest()!=HASH:raise ValueError('unsupported executable SHA256')
    pe=pefile.PE(data=raw);rows=[];visited=set()
    for profile in range(10):
        baseline=None
        for fill in (0,0x5a,0xa5,0xff):
            row,packet,seen=execute(pe,0,fill,Finance(profile));again,repeated,_=execute(pe,0,fill,Finance(profile))
            if row!=again or packet!=repeated or (baseline is not None and (row,packet)!=baseline):raise RuntimeError('unstable finance')
            baseline=(row,packet);visited.update(seen)
        rows.append(row)
    out.mkdir(parents=True,exist_ok=True);targets[0].write_text(json.dumps(dict(exe_sha256=HASH,scope=__doc__,cases=rows,unique_instructions=len(visited)),indent=2)+'\n',encoding='utf-8')
    targets[1].write_text('// Generated by probe_win32_monthly_finance.py; synthetic factors/resources.\n#pragma once\ninline constexpr unsigned MonthlyFinanceExpected[]={'+','.join('0x'+r['output_fnv1a']+'u' for r in rows)+'};\n',encoding='utf-8')
    print(json.dumps(rows));print(f'{len(visited)} instructions, four fills plus repeats')


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('--exe',type=Path,required=True);parser.add_argument('--out',type=Path,required=True)
    args=parser.parse_args();run(args.exe,args.out)
