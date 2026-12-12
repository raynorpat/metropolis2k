"""Canonical original-provider growth with nested removal and a second root.

The waits are explicit no-op host snapshots except the fifth installs a later
highway. Portable missing-XUND validation retries compare to this uninterrupted
native numeric trajectory; native fault/retry semantics are not claimed.
"""
import argparse, hashlib, json, struct
from pathlib import Path
import pefile
import probe_win32_bridge_chain as chain
from probe_win32_growth_scan_removal import WholeCaller
from probe_win32_growth_removal import GrowthCaller
from probe_win32_initial_utilities import capture
from probe_win32_dispatch import HASH, put, u32
from probe_win32_terrain import interval
from probe_win32_power import function_instructions
from probe_win32_growth_access import fnv

PLANES=((chain.ALTM,32768),(chain.BUILD,16384),(chain.FLAGS,16384),(chain.ZONES,16384),(chain.TERRAIN,16384),(chain.UNDER,16384),(chain.TEXT,16384),(chain.THINGS,480))


def initial(pe):
    b,flags,alt,z,terrain,text=[bytearray(n) for n in (16384,16384,32768,16384,16384,16384)]
    b[20*128+28]=0x51;counts=struct.pack('<256H',*(b.count(i) for i in range(256)))
    init,output=capture(pe,0,([b,flags,alt,z,terrain,text],bytes(32768),counts,()),crt_seed=0)
    return (bytes(alt),bytes(b),output[-16384:],bytes(z),bytes(terrain),bytes(16384),bytes(text),bytes(480)),counts,init


class Caller(WholeCaller):
    owns_wait_snapshot=True
    def __init__(self,pe):super().__init__();self.pe=pe;self.second=False
    def prepare(self,m,f):
        self.snapshot=[bytes(m.mem_read(a,n)) for a,n in PLANES]
        GrowthCaller.prepare(self,m,f)
        planes,counts,self.init=initial(self.pe)
        for (a,n),data in zip(PLANES,planes):m.mem_write(a,data)
        m.mem_write(chain.COUNTS,counts);m.mem_write(chain.SECTORS,bytes(32))
        for a,n in ((0x4cf4b0,144),(0x4cf540,144),(0x4c3f00,8),(0x4d0548,288),(0x4c3f08,32),(0x4cf8f8,16),(0x4cf910,16),(0x4cf950,8),(0x4cf7e8,256),(0x4cff38,34),(0x4d00a0,17),(0x4d00b8,17),(0x4d00d0,17)):
            m.mem_write(a,self.pe.get_data(a-0x400000,n))
        for i in range(1500):m.mem_write(chain.METRICS+i*8+4,struct.pack('<2H',8,8))
        for a,v,n in ((chain.TLS+20,self.init['seed_after'],4),(0x4b6780,7,4),(0x4b677c,0,4),(0x4b3674,0,4),(0x4b6b74,1,4),(0x4b3914,0,4),(0x4b301c,0,2),(0x4b3a0c,6,1),(0x4b302c,0,2),(0x4b3418,4,2),(0x4b202c,0,2),(0x4b3918,0,2),(0x4b391c,0,2),(0x4d1cd8,0,4),(0x4d1ce4,0,4)):
            put(m,a,v,n)
        for view in (chain.RECEIVER,chain.ACTIVE):put(m,view+0x140,0,2);put(m,view+0x142,0)
        m.mem_write(0x4b3948,struct.pack('<4i',11,22,33,44));m.mem_write(0x4b0908,bytes(16));m.mem_write(0x4b08d0,bytes(16));put(m,0x4b08ec,0);put(m,0x4d2690,0,2);put(m,0x4cf650,0)
        for i,v in enumerate((chain.STOP,0,0)):put(m,chain.STACK+i*4,v)
        self.before=self.owner_packet(m)
    def owner_packet(self,m):
        return b''.join(bytes(m.mem_read(a,n)) for a,n in PLANES)+bytes(m.mem_read(chain.COUNTS,512))+bytes(m.mem_read(chain.SECTORS,32))+bytes(m.mem_read(0x4b301c,2))+bytes(m.mem_read(chain.TLS+20,4))+bytes(m.mem_read(0x4b6780,4))+bytes(m.mem_read(0x4b677c,2))+b''.join(bytes(m.mem_read(a,16)) for a in (0x4b3948,0x4b0908,0x4b08d0))+bytes(m.mem_read(0x4b08ec,4))+bytes(m.mem_read(0x4d2690,2))+bytes((int(u32(m,0x4cf650)!=0),))+b''.join(bytes(m.mem_read(a,2)) for a in (0x4b3a00,0x4b3c24,0x4b2de4,0x4b3420))
    def instruction(self,m,a,sp,events):
        if a==0x42ac67:return False
        if a==0x44a2b1 and self.child and m.reg_read(chain.UC_X86_REG_ECX)!=chain.ACTIVE:raise RuntimeError('scheduled nested receiver binding')
        if a==0x429dee:self.visits.append((m.reg_read(chain.UC_X86_REG_EBX)&65535,m.reg_read(chain.UC_X86_REG_ESI)&65535))
        if a==0x42ac98:self.footers+=1
        if a==0x4348fc and self.center==1:
            if u32(m,sp)!=0x42a115 or tuple(u32(m,sp+i)&65535 for i in (4,8))!=(28,28):raise RuntimeError('scheduled second Center binding')
            self.center+=1;events.append((16,28,28,0,None));put(m,chain.BUILD+28*128+28,0,1);m.reg_write(chain.UC_X86_REG_EAX,0);m.reg_write(chain.UC_X86_REG_ESP,sp+4);m.reg_write(chain.UC_X86_REG_EIP,u32(m,sp));return True
        handled=GrowthCaller.instruction(self,m,a,sp,events)
        if a==0x4348fc:
            for (addr,n),data in zip(PLANES,self.snapshot):m.mem_write(addr,data)
            put(m,chain.COUNTS+0xc9*2,16,2);put(m,chain.COUNTS+0x61*2,3,2);put(m,0x4b302c,0,2);put(m,0x4b3418,0,2);put(m,chain.TLS+20,11);put(m,0x4b677c,0);put(m,chain.RECEIVER+0x140,0,2)
        if a==0x42a124:self.child=False
        return handled
    def after_present(self,m):self.presents+=1
    def after_wait(self,m,waits):
        if waits==5:put(m,chain.BUILD+28*128+28,0x51,1);put(m,chain.ZONES+28*128+28,0,1);put(m,chain.FLAGS+28*128+28,0,1);self.second=True
    def writable(self,a,n):
        return super().writable(a,n) or any(lo<=a and a+n<=hi for lo,hi in ((0x4b08d0,0x4b08e0),(0x4b08ec,0x4b08f0),(0x4d2690,0x4d2692),(0x4cf650,0x4cf654)))
    def finish(self,m,roots,waits):
        if m.reg_read(chain.UC_X86_REG_EIP)!=chain.STOP or m.reg_read(chain.UC_X86_REG_ESP)!=chain.STACK+4 or any(m.reg_read(r)!=v for r,v in zip((chain.UC_X86_REG_EBP,chain.UC_X86_REG_EBX,chain.UC_X86_REG_ESI,chain.UC_X86_REG_EDI),self.canaries)):raise RuntimeError('scheduled nested return')
        if self.visits!=[(x,y) for x in range(0,128,4) for y in range(0,128,4)] or self.footers!=1 or not self.second or self.center!=2 or self.returns!=2 or self.notices!=2 or waits!=5:raise RuntimeError('scheduled nested traversal/roots')
        if roots!=[(20,28,1,0x61,0),(16,28,1,0xc9,0),(28,28,1,0,0)]:raise RuntimeError(f'scheduled nested roots {roots}')
        self.output=self.owner_packet(m)
    def packet(self,m):return self.owner_packet(m)


def run(exe,out):
    exe,out=exe.resolve(),out.resolve();targets=[out/'scheduled-nested.json',out/'scheduled-nested.bin',out/'growth_scheduled_nested_expected.h']
    if not out.is_relative_to(Path('work/m1').resolve()) or any(p.is_symlink() or (p.exists() and p.stat().st_nlink!=1) or p.resolve()==exe for p in targets):raise ValueError('unaliased outputs must stay under work/m1')
    raw=exe.read_bytes()
    if hashlib.sha256(raw).hexdigest()!=HASH:raise ValueError('unsupported executable')
    pe=pefile.PE(data=raw);image,allowed,imports=chain.context(pe);allowed|={0x4348fc,0x4013c5}|interval(pe,0x429d26,0x42aca4)|interval(pe,0x448baa,0x448ced)|interval(pe,0x449e31,0x449e43)|interval(pe,0x448d3d,0x448e20)|function_instructions(pe,0x477937)|function_instructions(pe,0x46f668)|function_instructions(pe,0x46b500)
    baseline=None;seen=set()
    for fill in (0,0x5a,0xa5,0xff):
        caller=Caller(pe);row,packet,visited=chain.execute(pe,168,fill,(image,allowed,imports),caller);seen.update(visited)
        if sum(e[0]==16 for e in row['events'])!=2:raise RuntimeError('scheduled Center trace count')
        final=caller.output+struct.pack('<I',len(row['requests']))+b''.join(struct.pack('<4H',*r) for r in row['requests']);row.update(before_hash=fnv(caller.before),owner_hash=fnv(final))
        if baseline is not None and baseline!=(row,packet,final):raise RuntimeError('scheduled nested fill dependence')
        baseline=row,packet,final
    out.mkdir(parents=True,exist_ok=True);targets[0].write_text(json.dumps(dict(exe_sha256=HASH,initialization_configuration=dict(variant=0,crt_seed=0),initialization=caller.init,unique_instructions=len(seen),case=row),indent=2)+'\n',encoding='utf-8');targets[1].write_bytes(packet)
    targets[2].write_text('// Computed native nested owners and sprites; probe_win32_growth_scheduled_nested.py.\n#pragma once\ninline constexpr unsigned growthScheduledNestedExpected[]={0x%08xu,0x%08xu};\n'%(row['before_hash'],row['owner_hash']),encoding='utf-8');print('Canonical nested removal and second root: four literal fills')


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--exe',type=Path,required=True);p.add_argument('--out',type=Path,required=True);a=p.parse_args();run(a.exe,a.out)
