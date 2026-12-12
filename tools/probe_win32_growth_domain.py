"""Original00429D26 zone0 ownership; stops before selected helper work."""
import argparse,hashlib,json,struct
from pathlib import Path
import pefile
from unicorn import UC_HOOK_CODE,UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX,UC_X86_REG_EIP,UC_X86_REG_ESP,UC_X86_REG_EBP,UC_X86_REG_ECX
from probe_win32_dispatch import HASH,put,u32,resolve
from probe_win32_terrain import setup,interval
from probe_win32_growth_access import fnv
from probe_win32_census_history import words
from probe_win32_growth_wear import STACK,STOP,TLS
from probe_win32_power import function_instructions

def execute(pe,tile,reject,fill):
    b=bytearray(16384);z=bytearray(16384);flags=bytearray(16384);root=16*128+28;b[root]=tile;z[root]=0x80;flags[root]=0x40;cpu=setup(pe,b,flags,z)
    put(cpu,0x4b202c,0,2);put(cpu,0x4c3f00,0x10,2);put(cpu,0x4b677c,2 if reject else 0)
    cpu.mem_write(STACK-0x200,bytes([fill])*0x200);cpu.mem_write(STACK,words([STOP,(fill*0x101<<16)|16,(fill*0x101<<16)|28]));cpu.reg_write(UC_X86_REG_ESP,STACK)
    allowed=interval(pe,0x429d26,0x42ac67)|function_instructions(pe,0x46f668)|{0x402725,0x402bb7};cuts={0x42a143:2,0x42a135:3,0x429f50:4,0x42a0cd:5,0x42a1c8:6,0x42a234:6,0x42a2af:7};owner=None;draws=0;seen=set()
    def code(m,a,n,data):
        nonlocal owner,draws
        if a==0x42ac67:owner=0 if tile<0x1d else 1;m.emu_stop();return
        if a in cuts:owner=cuts[a];m.emu_stop();return
        if a==0x477937:
            sp=m.reg_read(UC_X86_REG_ESP)
            if u32(m,sp)!=0x429d39 or m.reg_read(UC_X86_REG_ECX)!=0x4b6a70:raise RuntimeError('domain view getter caller')
            m.reg_write(UC_X86_REG_EAX,0x2002000);m.reg_write(UC_X86_REG_ESP,sp+4);m.reg_write(UC_X86_REG_EIP,u32(m,sp));return
        if a not in allowed:raise RuntimeError(f'domain code escape {a:08X}')
        if a==0x46f668:draws+=1
        seen.add(a)
    def written(m,access,a,n,value,data):
        if not any(lo<=a and a+n<=hi for lo,hi in((STACK-0x200,STACK),(0x4b08f8,0x4b08fa),(0x4b677c,0x4b6780))):raise RuntimeError('domain unexpected write')
    if resolve(pe,0x402725)!=0x477937 or resolve(pe,0x402bb7)!=0x46f668:raise RuntimeError('domain thunk binding')
    cpu.hook_add(UC_HOOK_MEM_WRITE,written);cpu.hook_add(UC_HOOK_CODE,code);cpu.emu_start(0x429d26,STOP,count=1000)
    if owner is None or cpu.reg_read(UC_X86_REG_EBP)!=STACK-4 or cpu.reg_read(UC_X86_REG_ESP)!=STACK-0x34:raise RuntimeError('domain terminal frame')
    if draws!=int(tile>=0x1d):raise RuntimeError('domain admission count')
    packet=struct.pack('<3I',owner,draws,u32(cpu,0x4b677c))
    return dict(tile=tile,rejected=reject,owner=owner,feedback=draws,state=u32(cpu,0x4b677c),hash=fnv(packet)),packet,seen

def run(exe,out):
    exe,out=exe.resolve(),out.resolve();root=Path('work/m1').resolve();targets=[out/'growth-domain.json',out/'growth-domain.bin',out/'growth_domain_expected.h']
    if not out.is_relative_to(root)or any(not p.resolve().is_relative_to(root)or p.is_symlink()or(p.exists()and p.stat().st_nlink!=1)or p==exe or(p.exists()and p.samefile(exe))for p in targets):raise ValueError('unaliased outputs must stay under work/m1')
    raw=exe.read_bytes()
    if hashlib.sha256(raw).hexdigest()!=HASH:raise ValueError('unsupported executable')
    pe=pefile.PE(data=raw);rows=[];packets=[];seen=set()
    for tile in range(256):
        for reject in(False,True):
            baseline=None
            for fill in(0,0x5a,0xa5,0xff):
                r,b,s=execute(pe,tile,reject,fill);seen.update(s)
                if baseline is not None and baseline!=(r,b):raise RuntimeError('domain fill dependence')
                baseline=r,b
            rows.append(baseline[0]);packets.append(baseline[1])
    out.mkdir(parents=True,exist_ok=True);targets[0].write_text(json.dumps(dict(exe_sha256=HASH,scope=__doc__,unique_instructions=len(seen),cases=rows),indent=2)+'\n',encoding='utf-8');targets[1].write_bytes(b''.join(packets))
    targets[2].write_text('// Original zone0 selected ownership, admitted then rejected for each byte ID.\n#pragma once\nstruct GrowthDomainExpected{unsigned owner,feedback,state;};\ninline constexpr GrowthDomainExpected growthDomainExpected[]={'+','.join('{'+','.join(str(r[k])+'u'for k in('owner','feedback','state'))+'}'for r in rows)+'};\n',encoding='utf-8')
    print('512 native domain rows, four fills;',len(seen),'instructions')
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--exe',type=Path,required=True);p.add_argument('--out',type=Path,required=True);a=p.parse_args();run(a.exe,a.out)
