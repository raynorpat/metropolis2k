"""Complete airplane4448E9/helicopter444C3E/ship444D8A with actual numeric children.

Only TLS, view, invalidation, USER32 UnionRect and asynchronous sound205 are
host boundaries. Sound return is ignored; no creation arithmetic is substituted.
"""
import argparse,hashlib,json,struct,ctypes
from pathlib import Path
from ctypes import wintypes
import pefile
from unicorn import UC_HOOK_CODE,UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX,UC_X86_REG_ECX,UC_X86_REG_EBX,UC_X86_REG_ESI,UC_X86_REG_EDI,UC_X86_REG_EBP,UC_X86_REG_ESP,UC_X86_REG_EIP
from probe_win32_dispatch import HASH,put,u32,resolve
from probe_win32_census_history import machine
from probe_win32_growth_access import fnv
from probe_win32_entity_dirty import USER

STACK,STOP,VIEW,UNION,TLS=0x2008000,0x200f000,0x2002000,0x200f100,0x2001000
THINGS,TEXT,ALTM,FLAGS,TERRAIN=(0x3000000+i*0x10000 for i in range(5))
COUNTERS=(0x4d1850,0x4d1854,0x4d1858,0x4d1864)
BOUNDS=(0x4b3a00,0x4b3c24,0x4b2de4,0x4b3420)
CASES=816

def fixture(profile):
    if profile>=800:
        f=fixture(profile-800);f['counts'][0]=1;return f
    if profile>=768:
        j=profile-768;f=fixture(j);side=j%4;mode=j//4
        f.update(kind=0,shape=0,seed=(11,4,7,1)[side])
        edge=((0,46),(69,0),(127,25),(44,127))[side];text=bytearray(f['text'])
        text[edge[0]*128+edge[1]]=201 if mode%2==0 else 255
        if mode in (2,3,4):
            f.update(x=edge[0],y=edge[1]);text[edge[0]*128+edge[1]]=(200,201,0)[mode-2]
        if mode==5:f['orientation']=256
        if mode==6:f['orientation']=-32768
        if mode==7:f.update(x=127,y=127,orientation=0)
        f['text']=bytes(text);return f
    kind,j=divmod(profile,256);shape=j//16
    f=dict(kind=kind,shape=shape,x=17,y=29,orientation=(0,2,1,-1,256,32767,-32768,16)[j%8],seed=j%16,
        counts=[0,0,0,0],timer=0xabcdef01,ship=(-123,456),zoom=j%4,origin=(profile%5*11-7,profile%7*13-9),
        automatic=(0,1,0x80000000,0xffffffff)[j%4],clip=(-100000,-100000,100000,100000),
        dirty=(11,22,33,44) if j%2 else (0,-1000,0,0),bounds=(1000,1000,0,0),
        minimum=[0]*17,upper=[(i*13+profile*17)&255 for i in range(17)],lower=[(i*19+profile*23)&255 for i in range(17)],half=[(i*29+profile*31)&255 for i in range(17)])
    text=bytearray((i*7+profile)%201 for i in range(16384));terrain=bytearray(16384)
    flags=bytes((i*19+profile*41)&255 for i in range(16384));alt=[(i*313+profile*113)&65535 for i in range(16384)]
    things=bytearray((i*37+profile*11)&255 for i in range(480))
    for i in range(40):things[i*12]=(1,0x7f,0x80,0xfe,0xff)[(i+profile)%5]
    things[0]=0
    if shape!=6:things[(1+j%39)*12]=0;things[39*12]=0
    if kind<2:
        if shape==3:f['counts'][kind]=(2,1)[kind]
        if shape==4:f['counts'][kind]=0x7fff
        if shape in (7,8,9):text[17*128+29]=(200,201,255)[shape-7]
        if shape in (10,11):f['counts'][3]=(1,0x8000)[shape-10]
        if shape in (12,13):f['counts'][kind]=(0xffff,0x8000)[shape-12]
        if shape==14:f['clip']=(0,0,1,1)
        if shape==15:f['minimum'][kind+1]=5
    else:
        if shape in (3,4,8,10):f['counts'][2]={3:1,4:0xffff,8:0x7fff,10:0x8000}[shape]
        if shape==12:f.update(x=-32768,y=32767)
        if shape==13:f.update(x=-32766,y=-32766)
        if shape==15:f['counts'][3]=0x8000
        if shape!=1:
            for side in range(4):
                for v in (range(128) if shape==2 else (0,17,93)):
                    x,y=((2,v),(126,v),(v,2),(v,126))[side];terrain[x*128+y]=0x10
                last=127 if shape==2 else 93;x,y=((2,last),(126,last),(last,2),(last,126))[side]
                if shape in (5,9):text[x*128+y]=(201 if shape==5 else 255)
                if shape==7:text[x*128+y]=200
                if shape==14:
                    x,y=((2,17),(126,17),(17,2),(17,126))[side];text[x*128+y]=255
                if shape==11:
                    x,y=((2,111),(126,111),(111,2),(111,126))[side];terrain[x*128+y]=0x11
        else:
            for side in range(4):
                for v in range(128):
                    x,y=((2,v),(126,v),(v,2),(v,126))[side];terrain[x*128+y]=0x0f
    f.update(things=bytes(things),text=bytes(text),terrain=bytes(terrain),flags=flags,alt=struct.pack('<16384H',*alt))
    return f

def execute(pe,profile,fill):
    f=fixture(profile);cpu=machine(pe)
    for base in (THINGS,TEXT,ALTM,FLAGS,TERRAIN):cpu.mem_map(base,0x10000)
    for base,key in ((THINGS,'things'),(TEXT,'text'),(ALTM,'alt'),(FLAGS,'flags'),(TERRAIN,'terrain')):cpu.mem_write(base,f[key])
    for pointer,base,stride in ((0x4b3200,TEXT,128),(0x4b3a10,ALTM,256),(0x4b3710,FLAGS,128),(0x4b2b58,TERRAIN,128)):
        for x in range(128):put(cpu,pointer+x*4,base+x*stride)
    put(cpu,0x4b3034,THINGS)
    for a,v in zip(COUNTERS,f['counts']):put(cpu,a,v,2)
    put(cpu,0x4d1870,f['timer']);put(cpu,0x4cff5c,f['ship'][0],2);put(cpu,0x4cff60,f['ship'][1],2)
    put(cpu,TLS+20,f['seed']);put(cpu,VIEW+0x140,f['zoom'],2);put(cpu,VIEW+0x142,f['automatic'])
    put(cpu,0x4b3918,f['origin'][0],2);put(cpu,0x4b391c,f['origin'][1],2)
    cpu.mem_write(VIEW+0x130,struct.pack('<4i',*f['clip']));cpu.mem_write(0x4b3948,struct.pack('<4i',*f['dirty']))
    for a,v in zip(BOUNDS,f['bounds']):put(cpu,a,v,2)
    cpu.mem_write(0x4cff38,struct.pack('<17h',*f['minimum']));cpu.mem_write(0x4d00a0,bytes(f['upper']));cpu.mem_write(0x4d00b8,bytes(f['lower']));cpu.mem_write(0x4d00d0,bytes(f['half']))
    imports={i.name.decode():i.address for e in pe.DIRECTORY_ENTRY_IMPORT for i in e.imports if i.name};put(cpu,imports['UnionRect'],UNION)
    cpu.mem_write(STACK-0x2000,bytes([fill])*0x2000);put(cpu,STACK,STOP)
    for i,value in enumerate((f['x'],f['y'],f['orientation'])):put(cpu,STACK+4+i*4,((fill*0x101)<<16)|(value&65535))
    preserved=(UC_X86_REG_EBX,UC_X86_REG_ESI,UC_X86_REG_EDI,UC_X86_REG_EBP);canaries=[(0x13572468+i*0x12121212)^(fill*0x1010101) for i in range(4)]
    for r,v in zip(preserved,canaries):cpu.reg_write(r,v)
    cpu.reg_write(UC_X86_REG_ESP,STACK);cpu.reg_write(UC_X86_REG_EAX,fill*0x1010101)
    args=bytes(cpu.mem_read(STACK,16));visited=set();invalidations=sounds=draws=0;dirty_calls=[];sound_boundary=[]
    ranges=((0x4448e9,0x444b96),(0x444c3e,0x444d4b),(0x444d8a,0x444f9a),(0x442cad,0x442cde),(0x44389c,0x443935),(0x443c05,0x443f8c),(0x479d15,0x479d37))
    def instruction(m,a,size,data):
        nonlocal invalidations,sounds,draws
        if 0x401000<=a<0x403000:
            if not any(lo<=resolve(pe,a)<hi for lo,hi in ranges) and resolve(pe,a) not in (0x477937,0x40af21,0x41ea6f):raise RuntimeError(f'unexpected thunk {a:08X}')
            visited.add(a);return
        if a in (0x477937,0x40af21,0x47f4ab,0x41ea6f,UNION):
            sp=m.reg_read(UC_X86_REG_ESP);ret=u32(m,sp);adjust=result=0
            if a==0x477937:result=VIEW
            elif a==0x47f4ab:result=TLS
            elif a==0x40af21:
                if m.reg_read(UC_X86_REG_ECX)!=VIEW or u32(m,sp+4) or u32(m,sp+8):raise RuntimeError('bad invalidation')
                invalidations+=1;adjust=8
            elif a==0x41ea6f:
                if m.reg_read(UC_X86_REG_ECX)!=0x4b6a70 or u32(m,sp+4)!=0x205:raise RuntimeError('bad ship sound')
                sx,sy=(struct.unpack('<h',m.mem_read(a,2))[0] for a in (0x4cff5c,0x4cff60))
                slot=next(i for i in range(1,40) if f['things'][i*12]==0)
                record=bytes(m.mem_read(THINGS+slot*12,12));oldmarker=f['text'][sx*128+sy]
                if struct.unpack('<H',m.mem_read(0x4d1858,2))[0]!=f['counts'][2] or m.mem_read(TEXT+sx*128+sy,1)[0]!=oldmarker or record[0]!=3 or (record[3],record[4])!=(sx,sy) or record[10]!=oldmarker:raise RuntimeError('ship sound ordering')
                sound_boundary.append(dict(x=sx,y=sy,slot=slot,record=record.hex(),count=f['counts'][2],marker=oldmarker))
                sounds+=1;adjust=4;result=1
            else:
                dst,left,right=(u32(m,sp+i) for i in (4,8,12))
                if dst!=0x4b3948 or left!=dst or not STACK-0x2000<=right<=STACK-16:raise RuntimeError('bad UnionRect owners')
                ra=wintypes.RECT(*struct.unpack('<4i',m.mem_read(left,16)));rb=wintypes.RECT(*struct.unpack('<4i',m.mem_read(right,16)));out=wintypes.RECT()
                result=int(USER.UnionRect(ctypes.byref(out),ctypes.byref(ra),ctypes.byref(rb)));m.mem_write(dst,struct.pack('<4i',out.left,out.top,out.right,out.bottom));adjust=12
            m.reg_write(UC_X86_REG_EAX,result);m.reg_write(UC_X86_REG_ESP,sp+4+adjust);m.reg_write(UC_X86_REG_EIP,ret);return
        if not any(lo<=a<hi for lo,hi in ranges):raise RuntimeError(f'creation escape {a:08X}')
        if a==0x479d15:draws+=1
        if a==0x443c05:dirty_calls.append(u32(m,m.reg_read(UC_X86_REG_ESP)+4)&65535)
        visited.add(a)
    spans=((STACK-0x2000,STACK),(THINGS,THINGS+480),(TEXT,TEXT+16384),(TLS+20,TLS+24),(0x4b3948,0x4b3958),(0x4d1870,0x4d1874),(0x4cff5c,0x4cff5e),(0x4cff60,0x4cff62))+tuple((a,a+2) for a in COUNTERS+BOUNDS)
    def written(m,access,a,n,value,data):
        if not any(lo<=a and a+n<=hi for lo,hi in spans):raise RuntimeError(f'creation write {a:08X}/{n}')
    cpu.hook_add(UC_HOOK_CODE,instruction);cpu.hook_add(UC_HOOK_MEM_WRITE,written)
    cpu.emu_start((0x4448e9,0x444c3e,0x444d8a)[f['kind']],STOP,count=30000)
    if cpu.reg_read(UC_X86_REG_EIP)!=STOP or cpu.reg_read(UC_X86_REG_ESP)!=STACK+4:raise RuntimeError('incomplete creation frame')
    if [cpu.reg_read(r) for r in preserved]!=canaries or bytes(cpu.mem_read(STACK,16))!=args:raise RuntimeError('creation ABI canary')
    for base,key in ((ALTM,'alt'),(FLAGS,'flags'),(TERRAIN,'terrain')):
        if bytes(cpu.mem_read(base,len(f[key])))!=f[key]:raise RuntimeError('read-only plane changed')
    packet=bytes(cpu.mem_read(THINGS,480))+bytes(cpu.mem_read(TEXT,16384))+b''.join(bytes(cpu.mem_read(a,2)) for a in COUNTERS)+bytes(cpu.mem_read(0x4d1870,4))+bytes(cpu.mem_read(0x4cff5c,2))+bytes(cpu.mem_read(0x4cff60,2))+bytes(cpu.mem_read(TLS+20,4))+bytes(cpu.mem_read(0x4b3948,16))+b''.join(bytes(cpu.mem_read(a,2)) for a in BOUNDS)+struct.pack('<2I',invalidations,sounds)
    return packet,dict(profile=profile,hash=fnv(packet),draws=draws,dirty=dirty_calls,invalidations=invalidations,sounds=sounds,sound_boundary=sound_boundary),visited

def expected_header(rows):
    header='// Native4448E9/444C3E/444D8A; probe_win32_airport_seaport_creation.py.\n#pragma once\nstruct AirportSeaportExpected{unsigned hash,draws,invalidations,sounds;};\ninline constexpr AirportSeaportExpected airportSeaportExpected[]={\n'
    return header+'\n'.join('{'+f'{hex(r["hash"])}u,{r["draws"]},{r["invalidations"]},{r["sounds"]}'+'},' for r in rows)+'\n};\n'

def validate(rows,packets):
    sides=set()
    for row,packet in zip(rows,packets):
        profile=row['profile'];kind=fixture(profile)['kind']
        if kind==2:
            if row['dirty'] or row['invalidations'] or row['sounds'] not in (0,1):raise RuntimeError('ship dirty/sound contract')
            if bool(row['sound_boundary'])!=bool(row['sounds']):raise RuntimeError('ship sound snapshot missing')
        else:
            if row['sounds'] or len(row['dirty'])>1:raise RuntimeError('aircraft effect contract')
            if row['dirty']:
                r=packet[row['dirty'][0]*12:row['dirty'][0]*12+12]
                if r[0]!=kind+1:raise RuntimeError('aircraft record kind')
                if kind==0 and r[5]==16:
                    if r[3]==0:sides.add(0)
                    elif r[4]==0:sides.add(1)
                    elif r[3]==127:sides.add(2)
                    elif r[4]==127:sides.add(3)
                    else:raise RuntimeError('aircraft edge spawn')
        if profile>=800 and (not row['draws'] or len(row['dirty'])!=1):raise RuntimeError('second airplane admission missing')
    if sides!={0,1,2,3}:raise RuntimeError('inbound plane side coverage')

def run(exe,out):
    exe,out=exe.resolve(),out.resolve();root=Path('work/m1').resolve();targets=[out/'creation.json',out/'creation.bin',out/'airport_seaport_creation_expected.h']
    if not out.is_relative_to(root) or any(not p.resolve().is_relative_to(root) or p.is_symlink() or (p.exists() and p.stat().st_nlink!=1) or p==exe or (p.exists() and p.samefile(exe)) for p in targets):raise ValueError('output must remain unaliased under work/m1')
    raw=exe.read_bytes()
    if hashlib.sha256(raw).hexdigest()!=HASH:raise ValueError('unsupported executable')
    pe=pefile.PE(data=raw);rows=[];packets=[];seen=set()
    for profile in range(CASES):
        baseline=None;row=None
        for fill in (0,0x5a,0xa5,0xff):
            packet,result,visited=execute(pe,profile,fill)
            if baseline is not None and (baseline!=packet or row!=result):raise RuntimeError(f'fill-dependent profile{profile}')
            baseline=packet;row=result;seen.update(visited)
        rows.append(row);packets.append(baseline)
        if profile%128==127:print('Captured',profile+1,'profiles',flush=True)
    validate(rows,packets)
    out.mkdir(parents=True,exist_ok=True);targets[0].write_text(json.dumps(dict(exe_sha256=HASH,scope=__doc__,cases=rows,unique_instructions=len(seen)),indent=2)+'\n',encoding='utf-8');targets[1].write_bytes(b''.join(packets))
    targets[2].write_text(expected_header(rows),encoding='utf-8')
    print(f'{CASES} profiles, four fills, {len(seen)} unique instructions')

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--exe',type=Path,required=True);p.add_argument('--out',type=Path,required=True);a=p.parse_args();run(a.exe,a.out)
