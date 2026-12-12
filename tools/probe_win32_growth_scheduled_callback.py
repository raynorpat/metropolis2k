"""Canonical growth: Center installs a later metadata tile in a private pass.

Original lookup providers remain intact. Host Center and bitmap acquisition are
explicit adapters; original no-op removal, notice, metadata and traversal run.
"""
import argparse, hashlib, json, struct
from pathlib import Path
import pefile
import probe_win32_special_zone as base
from probe_win32_initial_utilities import capture
from probe_win32_dispatch import HASH, put, u32
from probe_win32_growth_access import fnv
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_ECX, UC_X86_REG_ESP, UC_X86_REG_EIP

MIC, VALUE, CRIME, POLLUTION, ACCOUNTS = (0x30c0000+i*0x10000 for i in range(5))


def fixture(pe):
    b, flags, z, alt, terrain, under, text = [bytearray(n) for n in (16384,16384,16384,32768,16384,16384,16384)]
    b[4*128+4]=0x51; z[4*128+8]=0x80; text[4*128+8]=51
    counts=struct.pack('<256H',*(b.count(i) for i in range(256)))
    init, output=capture(pe,0,([b,flags,alt,z,terrain,text],bytes(32768),counts,()))
    return dict(planes=(bytes(b),output[-16384:],bytes(z),bytes(alt),bytes(terrain),bytes(under),bytes(text)),
                x=0,y=0,zoom=0,automatic=0,origin=(0,0),labels=0,rotation=0,dirty=(11,22,33,44),ddcount=0,
                seed=init['seed_after'],sectors=(0,)*16,military_mode=0,full_scan=True,counts=counts,initialization=init)


class Continuation:
    ranges=((0x44a2b1,0x44bc2d),(0x46f668,0x46f68d),(0x46b500,0x46b674),(0x477937,0x47793d))
    entries=(0x4348fc,0x466050)
    def __init__(self,pe,install=True): self.pe=pe; self.install=install; self.events=[]
    def prepare(self,m,f):
        # Undo the shared special-zone harness synthetic lookup inputs.
        for a,n in ((0x4cff38,34),(0x4d00a0,17),(0x4d00b8,17),(0x4d00d0,17),(0x4cf4b0,144),(0x4cf540,144)):
            m.mem_write(a,self.pe.get_data(a-0x400000,n))
        m.mem_map(0,0x1000); put(m,0,0xffffffff)
        for a in (MIC,VALUE,CRIME,POLLUTION,ACCOUNTS): m.mem_map(a,0x1000)
        put(m,0x4b3fec,MIC); m.mem_write(MIC,bytes((0xfb,0xa5))+bytes(1198))
        for table,addr in ((0x4b3ca8,VALUE),(0x4b30d8,CRIME),(0x4b3428,POLLUTION)):
            for x in range(64): put(m,table+x*4,addr+x*64)
        m.mem_write(base.COUNTS,f['counts']); put(m,0x4b50cc,ACCOUNTS)
        for a,v,n in ((0x4b6780,7,4),(0x4b677c,0,4),(0x4b3674,0,4),(0x4ce6f4,base.VIEW,4),(base.VIEW+0x34,0x12340000,4),(0x4b6b74,1,4),(0x4b3914,0,4),(0x4b3a0c,6,1)):
            put(m,a,v,n)
        self.before=self.packet(m)
    def packet(self,m):
        return b''.join(bytes(m.mem_read(a,n)) for a,n in ((base.BUILD,16384),(base.FLAGS,16384),(base.ZONES,16384),(base.UNDER,16384),(base.COUNTS,512),(base.THINGS,480),(base.TEXT,16384),(MIC,1200),(VALUE,4096),(CRIME,4096),(POLLUTION,4096),(0x4b6780,4),(0x4b677c,2),(base.TLS+20,4),(0x4b3948,16)))
    def instruction(self,m,a,visits):
        sp=m.reg_read(UC_X86_REG_ESP)
        if a==0x4348fc:
            if self.events or u32(m,sp)!=0x42a115 or tuple(u32(m,sp+i)&65535 for i in (4,8))!=(4,4): raise RuntimeError('scheduled Center binding')
            self.events.append('Center'); put(m,base.BUILD+4*128+4,0,1)
            if self.install: put(m,base.BUILD+4*128+8,0xfb,1)
        elif a==0x44a2b1:
            if self.events!=['Center'] or u32(m,sp)!=0x42a124 or m.reg_read(UC_X86_REG_ECX)!=base.VIEW or tuple(u32(m,sp+i)&65535 for i in (4,8,12))!=(4,4,1): raise RuntimeError('scheduled no-op receiver')
            self.events.append('Removal')
        elif a==0x466050:
            if self.events!=['Center','Removal'] or u32(m,sp)!=0x44a2c5 or m.reg_read(UC_X86_REG_ECX)!=0x12340000: raise RuntimeError('scheduled bitmap binding')
            self.events.append('Entry')
        elif a==0x42a124: self.events.append('Tail')
        elif a==0x46b500:
            if (u32(m,sp+4),u32(m,sp+8))!=(39,0): raise RuntimeError('scheduled notice binding')
            self.events.append('Notice')
        if a in (0x4348fc,0x466050):
            m.reg_write(UC_X86_REG_EAX,0x12340100 if a==0x466050 else 0); m.reg_write(UC_X86_REG_ESP,sp+4); m.reg_write(UC_X86_REG_EIP,u32(m,sp)); return True
        return False
    def writable(self,a,n): return (a==0 and n==4) or (MIC<=a and a+n<=MIC+1200) or (0x4b677c<=a and a+n<=0x4b6780)
    def finish(self,m,visits):
        if self.events!=['Center','Removal','Entry','Tail','Notice']: raise RuntimeError('scheduled event order')
        if m.mem_read(MIC+1,1)[0]!=(3 if self.install else 0xa5): raise RuntimeError('later metadata witness')
        if u32(m,0)!=0xffffffff: raise RuntimeError('no-op null-owner sentinel')
        packet=self.packet(m)
        return packet,dict(before_hash=fnv(self.before),owner_hash=fnv(packet),events=self.events)


def run(exe,out):
    exe,out=exe.resolve(),out.resolve(); targets=[out/'scheduled-callback.json',out/'scheduled-callback.bin',out/'growth_scheduled_callback_expected.h']
    if not out.is_relative_to(Path('work/m1').resolve()) or any(p.is_symlink() or (p.exists() and p.stat().st_nlink!=1) or p.resolve()==exe for p in targets): raise ValueError('unaliased outputs must stay under work/m1')
    raw=exe.read_bytes()
    if hashlib.sha256(raw).hexdigest()!=HASH: raise ValueError('unsupported executable')
    pe=pefile.PE(data=raw); f=fixture(pe); baseline=None; seen=set()
    for fill in (0,0x5a,0xa5,0xff):
        row,packet,visited=base.execute(pe,0,fill,f,Continuation(pe)); seen.update(visited)
        if baseline is not None and baseline!=(row,packet): raise RuntimeError('scheduled callback fill dependence')
        baseline=row,packet
    control,_,_=base.execute(pe,0,0,f,Continuation(pe,False))
    if control['owner_hash']==row['owner_hash']: raise RuntimeError('omitted edit negative control')
    out.mkdir(parents=True,exist_ok=True)
    targets[0].write_text(json.dumps(dict(exe_sha256=HASH,initialization=f['initialization'],unique_instructions=len(seen),case=row),indent=2)+'\n',encoding='utf-8')
    targets[1].write_bytes(packet)
    targets[2].write_text('// Computed native callback owners; probe_win32_growth_scheduled_callback.py.\n#pragma once\ninline constexpr unsigned growthScheduledCallbackExpected[]={0x%08xu,0x%08xu};\n'%(row['before_hash'],row['owner_hash']),encoding='utf-8')
    print('Canonical callback metadata pass: four fills and omitted-edit control',hex(row['owner_hash']))


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__); p.add_argument('--exe',type=Path,required=True); p.add_argument('--out',type=Path,required=True); a=p.parse_args(); run(a.exe,a.out)
