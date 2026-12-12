"""Canonical underground growth removal with a real F3 Frontend prefix."""
import argparse, hashlib, json, struct
from pathlib import Path
import pefile
import probe_win32_special_zone as base
from probe_win32_growth_scheduled_callback import Continuation as InitialContinuation, MIC
from probe_win32_initial_utilities import capture
from probe_win32_dispatch import HASH, put, u32
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_ECX, UC_X86_REG_ESP, UC_X86_REG_EIP

FRONT=0x2004000
INTERSECT=base.STOP+0x200


def fixture(pe):
    b,flags,z,alt,terrain,under,text=[bytearray(n) for n in (16384,16384,16384,32768,16384,16384,16384)]
    b[4*128+4]=0xf3;z[4*128+4]=10;under[4*128+4]=35;z[4*128+8]=0x80;text[4*128+8]=51
    counts=struct.pack('<256H',*(b.count(i) for i in range(256)))
    init,output=capture(pe,0,([b,flags,alt,z,terrain,text],bytes(32768),counts,()),crt_seed=0)
    return dict(planes=(bytes(b),output[-16384:],bytes(z),bytes(alt),bytes(terrain),bytes(under),bytes(text)),counts=counts,
                x=0,y=0,zoom=0,automatic=0,origin=(0,0),labels=0,rotation=0,dirty=(11,22,33,44),ddcount=0,
                seed=init['seed_after'],sectors=(0,)*16,military_mode=0,full_scan=True,initialization=init)


class Continuation(InitialContinuation):
    ranges=InitialContinuation.ranges+((0x44c340,0x44c664),(0x4546c0,0x454916),(0x43a199,0x43a544),(0x42dcfb,0x42df01),(0x43f7a7,0x43f814),(0x4353dd,0x435466))
    entries=InitialContinuation.entries+(0x406d3c,0x406d93,0x4328ed)
    def __init__(self,pe,edit=True):super().__init__(pe,False);self.edit=edit;self.initializers=0
    def prepare(self,m,f):
        super().prepare(m,f)
        imports={i.name.decode():i.address for e in self.pe.DIRECTORY_ENTRY_IMPORT for i in e.imports if i.name}
        put(m,imports["IntersectRect"],INTERSECT)
        for i in range(1500):m.mem_write(base.METRICS+i*8+4,struct.pack('<2H',8,8))
        for a,v,n in ((0x4b6a8c,FRONT,4),(0x4d18b4,0,4),(0x4b3044,0,4),(0x4b301c,1,2),(0x4cf650,0,4),(0x4b08ec,0,4),(0x4d2690,0,2)):
            put(m,a,v,n)
        for a in (0x4b0908,0x4b08d0):m.mem_write(a,bytes(16))
        put(m,base.VIEW+0x40,0);self.before=self.packet(m)
    def packet(self,m):
        return super().packet(m)+bytes(m.mem_read(base.SECTORS,32))+bytes(m.mem_read(0x4b301c,2))+bytes(m.mem_read(0x4d18b4,4))+bytes(m.mem_read(0x4b3044,4))+bytes(m.mem_read(0x4b0908,16))+bytes(m.mem_read(0x4b08d0,16))+bytes(m.mem_read(0x4b08ec,4))+bytes(m.mem_read(0x4d2690,2))+bytes((int(u32(m,0x4cf650)!=0),))+b''.join(bytes(m.mem_read(a,2)) for a in (0x4b3a00,0x4b3c24,0x4b2de4,0x4b3420))
    def instruction(self,m,a,visits):
        sp=m.reg_read(UC_X86_REG_ESP)
        if a==INTERSECT:
            dst,left,right=(u32(m,sp+i) for i in (4,8,12))
            if (dst,left,right)!=(0x4b0908,base.VIEW+0x130,0x4b3948):raise RuntimeError('Frontend IntersectRect binding')
            ra=base.wintypes.RECT(*struct.unpack('<4i',m.mem_read(left,16)));rb=base.wintypes.RECT(*struct.unpack('<4i',m.mem_read(right,16)));out=base.wintypes.RECT()
            result=int(base.USER.IntersectRect(base.ctypes.byref(out),base.ctypes.byref(ra),base.ctypes.byref(rb)));m.mem_write(dst,struct.pack('<4i',out.left,out.top,out.right,out.bottom));m.reg_write(UC_X86_REG_EAX,result);m.reg_write(UC_X86_REG_ESP,sp+16);m.reg_write(UC_X86_REG_EIP,u32(m,sp));return True
        if a==0x44a2b1:
            if self.events or u32(m,sp)!=0x42ac5d or m.reg_read(UC_X86_REG_ECX)!=base.VIEW or tuple(u32(m,sp+i)&65535 for i in (4,8,12))!=(4,4,0):raise RuntimeError('Frontend root binding')
            self.events.append('Removal')
        if a in (0x466050,0x406d3c,0x406d93,0x4328ed):
            adjust=0;result=0
            if a==0x466050:
                if self.events!=['Removal'] or m.reg_read(UC_X86_REG_ECX)!=0x12340000:raise RuntimeError('Frontend bitmap binding')
                self.events.append('Entry');result=0x12340100
            elif a==0x406d3c:
                if self.events!=['Removal','Entry'] or m.reg_read(UC_X86_REG_ECX)!=FRONT or u32(m,sp)!=0x435455 or u32(m,sp+4)!=5 or u32(m,0x4d18b4)!=0:raise RuntimeError('Frontend Mark5 binding')
                self.events.append('Mark5');adjust=4
            elif a==0x406d93:
                if self.events!=['Removal','Entry','Mark5'] or m.reg_read(UC_X86_REG_ECX)!=FRONT or u32(m,sp)!=0x435462 or u32(m,0x4d18b4)!=1:raise RuntimeError('Frontend Menu binding')
                self.events.append('Frontend')
                if self.edit:put(m,0x4b3044,777);put(m,base.BUILD+4*128+8,0xfb,1)
            else:
                if u32(m,sp)!=0x42dd5e or m.reg_read(UC_X86_REG_ECX)!=base.VIEW:raise RuntimeError('Frontend resource initializer binding')
                self.initializers+=1
            m.reg_write(UC_X86_REG_EAX,result);m.reg_write(UC_X86_REG_ESP,sp+4+adjust);m.reg_write(UC_X86_REG_EIP,u32(m,sp));return True
        if a==0x42ac5d:self.events.append('Tail')
        return False
    def writable(self,a,n):
        return super().writable(a,n) or any(lo<=a and a+n<=hi for lo,hi in ((0x4d18b4,0x4d18b8),(0x4b3044,0x4b3048),(0x4b0908,0x4b0918),(0x4b08d0,0x4b08e0),(0x4cf650,0x4cf654),(0x4d2690,0x4d2692)))
    def finish(self,m,visits):
        if self.events!=['Removal','Entry','Mark5','Frontend','Tail'] or self.initializers!=1:raise RuntimeError('Frontend route/return order')
        if u32(m,0x4d18b4)!=1 or u32(m,0x4b3044)!=(777 if self.edit else 0) or m.mem_read(MIC+1,1)[0]!=(3 if self.edit else 0xa5):raise RuntimeError('Frontend edits/later metadata witness')
        packet=self.packet(m)
        return packet,dict(before_hash=base.fnv(self.before),owner_hash=base.fnv(packet),events=self.events,initializers=self.initializers)


def run(exe,out):
    exe,out=exe.resolve(),out.resolve();targets=[out/'scheduled-frontend.json',out/'scheduled-frontend.bin',out/'growth_scheduled_frontend_expected.h']
    if not out.is_relative_to(Path('work/m1').resolve()) or any(p.is_symlink() or (p.exists() and p.stat().st_nlink!=1) or p.resolve()==exe for p in targets):raise ValueError('unaliased outputs must stay under work/m1')
    raw=exe.read_bytes()
    if hashlib.sha256(raw).hexdigest()!=HASH:raise ValueError('unsupported executable')
    pe=pefile.PE(data=raw);f=fixture(pe);baseline=None;seen=set()
    for fill in (0,0x5a,0xa5,0xff):
        row,packet,visited=base.execute(pe,0,fill,f,Continuation(pe));seen.update(visited)
        if baseline is not None and baseline!=(row,packet):raise RuntimeError('Frontend fill dependence')
        baseline=row,packet
    control,_,_=base.execute(pe,0,0,f,Continuation(pe,False))
    if control['owner_hash']==row['owner_hash']:raise RuntimeError('Frontend omitted edit discriminator')
    out.mkdir(parents=True,exist_ok=True);targets[0].write_text(json.dumps(dict(exe_sha256=HASH,initialization_configuration=dict(variant=0,crt_seed=0),initialization=f['initialization'],unique_instructions=len(seen),case=row),indent=2)+'\n',encoding='utf-8');targets[1].write_bytes(packet)
    targets[2].write_text('// Computed native Frontend owners; probe_win32_growth_scheduled_frontend.py.\n#pragma once\ninline constexpr unsigned growthScheduledFrontendExpected[]={0x%08xu,0x%08xu};\n'%(row['before_hash'],row['owner_hash']),encoding='utf-8');print('Canonical Frontend: four fills, ordered requests and omitted-edit control')


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--exe',type=Path,required=True);p.add_argument('--out',type=Path,required=True);a=p.parse_args();run(a.exe,a.out)
