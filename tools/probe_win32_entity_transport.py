"""Complete transport predicate/search and train/ferry creation, without adapters."""
import argparse,hashlib,json,struct
from pathlib import Path
import pefile
from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE,UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX,UC_X86_REG_EBX,UC_X86_REG_ESI,UC_X86_REG_EDI,UC_X86_REG_EBP,UC_X86_REG_ESP,UC_X86_REG_EIP
from probe_win32_dispatch import HASH,put,resolve,u32
from probe_win32_growth_access import fnv

STACK,STOP=0x2008000,0x200f000
BUILD,TEXT,UNDER,FLAGS,THINGS=(0x3000000+i*0x10000 for i in range(5))
ENTRIES=(0x4476ca,0x447ae8,0x4454ab,0x4453d9,0x445634,0x4455c4)
RANGES=((0x4476ca,0x4477cd),(0x447ae8,0x447ba9),(0x4454ab,0x44558c),(0x4453d9,0x445481),(0x445634,0x4458af),(0x4455c4,0x44561e),(0x442cad,0x442cde),(0x46f4dd,0x46f504),(0x46f51f,0x46f54a))
CASES=1908

def rules(synthetic=False):
    if synthetic:return dict(fx=(-2,3,0,0),fy=(0,0,-2,3),tx=(0,3,0,-2),ty=(-2,0,3,0),sx=(-65,301,-511,32767),sy=(300,-1000,513,-32768),a=(1,2,3,0),b=(3,2,0,1),rx=(2,-2,0,0),ry=(0,0,2,-2))
    raise ValueError('original rules must be read from the caller-supplied PE')

def original_rules(pe):
    words=struct.unpack('<24h',pe.get_data(0x4d0108-0x400000,48));route=pe.get_data(0x4d01a0-0x400000,24)
    result={key:words[i*4:i*4+4] for i,key in enumerate(('fx','fy','tx','ty','sx','sy'))}
    result.update(a=tuple(route[:4]),b=tuple(route[4:8]),rx=struct.unpack('<4h',route[8:16]),ry=struct.unpack('<4h',route[16:24]));return result

def fixture(profile,native_rules=None):
    synthetic=profile>=1824
    core=profile if not synthetic else (1376,1569,1188,1376)[profile-1904] if profile>=1904 else 1376+profile-1824 if profile<1840 else 1184+profile-1840 if profile<1856 else 1568+profile-1856 if profile<1872 else 800+profile-1872 if profile<1888 else 1568+profile-1888 if profile<1896 else 1184+profile-1896
    r=rules(True) if synthetic else dict(native_rules) if native_rules is not None else rules(False)
    if 1872<=profile<1896:r['rx']=(-32768,-2,0,0);r['ry']=(-32768,0,2,-2)
    if 1888<=profile<1896:r['tx']=(-32766,3,0,-2);r['ty']=(-32766,0,3,0)
    if 1896<=profile<1904:r['fx']=(-32768,3,0,0);r['fy']=(-32768,0,-2,3)
    f=dict(x=32,y=48,direction=0,kind=10,game=(0,1,2,0xffffffff)[core%4],feedback=(0,1,2,0x8000,0xffff)[core%5],ferries=0,trains=0,free=3,synthetic=synthetic)
    build=bytearray(16384);text=bytearray(16384);under=bytearray(16384);flags=bytearray(16384)
    def tile(x,y,b=0,t=0,u=0,bits=0):
        if 0<=x<128 and 0<=y<128:
            i=x*128+y;build[i]=b;text[i]=t;under[i]=u;flags[i]=bits
    def route(x,y,mask,kind=10):
        for d in range(4):
            if mask&(1<<d):tile(x+r['rx'][d],y+r['ry'][d],0x2c if kind==10 else 0,u=0 if kind==10 else 1)
    if core<768:
        f['entry']=0
        if core<256:tile(32,48,core)
        elif core<512:f['kind']=0;tile(32,48,u=core-256)
        else:f['kind']=0;tile(32,48,core-512)
    elif core<800:
        j=core-768;f.update(entry=0,kind=(10,0,0x10a,-1)[j%4]);xs=(-32768,-1,0,127,128,32767,32,32);f['x']=xs[j//4]
        tile(f['x'],48,0x70,t=200 if j%4<2 else 201,u=1)
    elif core<1056:
        j=core-800;f.update(entry=1,kind=(10,0,0x10a,-1)[j//64],direction=(0,1,2,3,-1,-32768,32767,266)[j%8]);route(32,48,j%16,f['kind'])
        if j%32>=16:
            for d in range(4):
                x,y=32+r['rx'][d],48+r['ry'][d];text[x*128+y]=200 if d%2==0 else 201
    elif core<1184:
        j=core-1056;shape=j//16;f['entry']=2
        if shape==0:f['free']=0;f['x']=-32768
        elif shape==1:tile(32,48,1)
        elif shape==2:tile(32,48,t=1)
        elif shape==3:tile(32,48,t=201)
        elif shape==4:f['ferries']=3
        elif shape==5:f['ferries']=65535
        elif shape==6:f['free']=1
        else:f['ferries']=0x7fff
    elif core<1312:
        j=core-1184;shape=j//8;f['entry']=3
        f['ferries']=(0,3,4,0x7fff,65535,0x8000)[shape%6];f['free']=(0,1,2,3,39)[j%5]
        for d in range(4):tile(32+r['fx'][d],48+r['fy'][d],0 if shape%4!=1 else d%2,t=201 if shape%4==2 and d%2 else 0,bits=4 if shape%4!=3 or d%2 else 0)
        if shape==15:f.update(x=-1,y=0)
    elif core<1568:
        j=core-1312;shape=j//16;f.update(entry=4,direction=0);tile(32,48,0x2c+j%10);route(32,48,(15,1,2,4,8,0)[j%6])
        if shape<4:f['free']=shape
        elif shape==4:f['free']=39
        elif shape==5:f['trains']=4
        elif shape==6:f['trains']=5
        elif shape==7:f['trains']=65535
        elif shape==8:f['trains']=0x8000
        elif shape==9:tile(32,48,t=201,b=0x2c)
        elif shape==10:tile(32,48,0x36)
        elif shape==11:tile(32,48,0x5a)
        elif shape==12:f['x']=1
        elif shape==13:f['x']=125
        elif shape==14:f.update(x=2,y=124);tile(2,124,0x2c);route(2,124,15)
    else:
        j=core-1568;shape=j//16;f['entry']=5;f['free']=(0,1,2,3,39)[j%5]
        for d in range(4):
            x,y=32+r['tx'][d],48+r['ty'][d]
            if j%16&(1<<d):route(x,y,15);tile(x,y,0x2c)
        if shape==1:f['trains']=4
        elif shape==2:f['trains']=5
        elif shape==3:f['trains']=65535
        elif shape==4:f.update(x=0,y=0)
        elif shape==5:f.update(x=127,y=127)
        elif shape==6:f.update(x=-32768,y=32767)
        elif shape==15:
            build[:]=bytes(16384);text[:]=bytes(16384);tile(32,47,0x2c);tile(34,48,0x2c);tile(35,48,0x2c)
    if 1872<=profile<1904:
        f.update(x=-32768,y=-32768)
        if profile<1888:tile(0,0,0x2c)
        elif profile<1896:f['free']=3;tile(2,2,0x2c);route(2,2,15)
        else:f['free']=3;tile(0,0,bits=4)
    if profile in (1904,1905):f['trains']=6
    if profile==1906:f['ferries']=3
    if profile==1907:text[32*128+48]=200
    f['rules']=r
    things=bytearray((i*37+profile*11)&255 for i in range(480))
    for i in range(40):things[i*12]=1
    for i in range(1,f['free']+1):things[i*12]=0
    f.update(build=bytes(build),text=bytes(text),under=bytes(under),flags=bytes(flags),things=bytes(things));return f

def execute(pe,profile,fill):
    f=fixture(profile,original_rules(pe));cpu=Uc(UC_ARCH_X86,UC_MODE_32);cpu.mem_map(0x400000,0x200000);cpu.mem_write(0x400000,pe.get_memory_mapped_image());cpu.mem_map(0x2000000,0x10000)
    for base,key in ((BUILD,'build'),(TEXT,'text'),(UNDER,'under'),(FLAGS,'flags'),(THINGS,'things')):cpu.mem_map(base,0x10000);cpu.mem_write(base,f[key])
    for table,base in ((0x4b50f0,BUILD),(0x4b3200,TEXT),(0x4b3dd0,UNDER),(0x4b3710,FLAGS)):
        for i in range(128):put(cpu,table+i*4,base+i*128)
    put(cpu,0x4b3034,THINGS);put(cpu,0x4b6780,f['game']);put(cpu,0x4b677c,f['feedback']);put(cpu,0x4d1860,f['ferries'],2);put(cpu,0x4d1868,f['trains'],2)
    if f['synthetic']:
        r=f['rules'];cpu.mem_write(0x4d0108,struct.pack('<24h',*(r['fx']+r['fy']+r['tx']+r['ty']+r['sx']+r['sy'])));cpu.mem_write(0x4d01a0,bytes(r['a']+r['b'])+struct.pack('<8h',*(r['rx']+r['ry'])))
    cpu.mem_write(STACK-0x1000,bytes([fill])*0x1000);put(cpu,STACK,STOP)
    args=(f['x'],f['y'],f['kind']) if f['entry']==0 else (f['x'],f['y'],f['direction'],f['kind']) if f['entry']==1 else (f['x'],f['y'])
    for i,v in enumerate(args):put(cpu,STACK+4+i*4,((fill*0x101)<<16)|(v&65535))
    saved=(UC_X86_REG_EBX,UC_X86_REG_ESI,UC_X86_REG_EDI,UC_X86_REG_EBP);canaries=[(0x13572468+i*0x12121212)^(fill*0x1010101) for i in range(4)]
    for r,v in zip(saved,canaries):cpu.reg_write(r,v)
    cpu.reg_write(UC_X86_REG_ESP,STACK);cpu.reg_write(UC_X86_REG_EAX,fill*0x1010101);root=bytes(cpu.mem_read(STACK,24));seen=set();calls=[]
    def instruction(m,a,n,data):
        if 0x401000<=a<0x403000:
            if resolve(pe,a) not in {lo for lo,hi in RANGES}:raise RuntimeError(f'transport thunk {a:08X}')
        elif not any(lo<=a<hi for lo,hi in RANGES):raise RuntimeError(f'transport escape {a:08X}')
        seen.add(a)
        if a in (0x442cad,0x4454ab,0x445634,0x4476ca,0x447ae8,0x46f4dd,0x46f51f):calls.append(a)
    def written(m,access,a,n,value,data):
        spans=((STACK-0x1000,STACK),(THINGS,THINGS+480),(TEXT,TEXT+16384),(0x4b6780,0x4b6784),(0x4b677c,0x4b6780),(0x4d1860,0x4d1862),(0x4d1868,0x4d186a))
        if not any(lo<=a and a+n<=hi for lo,hi in spans):raise RuntimeError(f'transport write {a:08X}/{n}')
    cpu.hook_add(UC_HOOK_CODE,instruction);cpu.hook_add(UC_HOOK_MEM_WRITE,written);cpu.emu_start(ENTRIES[f['entry']],STOP,count=20000)
    if cpu.reg_read(UC_X86_REG_EIP)!=STOP or cpu.reg_read(UC_X86_REG_ESP)!=STACK+4 or [cpu.reg_read(r) for r in saved]!=canaries or bytes(cpu.mem_read(STACK,24))!=root:raise RuntimeError('transport ABI/frame')
    for base,key in ((BUILD,'build'),(UNDER,'under'),(FLAGS,'flags')):
        if bytes(cpu.mem_read(base,16384))!=f[key]:raise RuntimeError('transport read-only plane changed')
    result=cpu.reg_read(UC_X86_REG_EAX)&65535 if f['entry'] in (0,1,4) else 0
    if f['entry'] in (0,4) and result not in (0,1):raise RuntimeError('transport bool return')
    if f['entry']==1 and result not in (0,1,2,3,65535):raise RuntimeError('transport direction return')
    packet=bytes(cpu.mem_read(THINGS,480))+bytes(cpu.mem_read(TEXT,16384))+bytes(cpu.mem_read(0x4b6780,4))+bytes(cpu.mem_read(0x4b677c,2))+bytes(cpu.mem_read(0x4d1860,2))+bytes(cpu.mem_read(0x4d1868,2))+struct.pack('<H',result)
    return dict(profile=profile,hash=fnv(packet),result=result,game_draws=calls.count(0x46f4dd),feedback_draws=calls.count(0x46f51f),calls=calls),packet,seen

def validate(rows,packets):
    if len(rows)!=CASES or any(len(p)!=16876 for p in packets):raise RuntimeError('transport packet cardinality')
    for p in (1312,1328,1344):
        if rows[p]['result']!=1 or packets[p][0]!=11:raise RuntimeError('train exhausted/short-pool alias discriminator')
    if packets[1312][480+32*128+48]!=201:raise RuntimeError('reserved train head marker')
    if any(r['result']!=0 for r in rows[1872:1888]):raise RuntimeError('route signed-word wrap discriminator')
    if any(struct.unpack_from('<H',p,16872)[0]!=1 for p in packets[1888:1896]):raise RuntimeError('train neighbor wrap discriminator')
    if any(struct.unpack_from('<H',p,16870)[0]!=1 for p in packets[1896:1904]):raise RuntimeError('ferry neighbor wrap discriminator')
    for p in (1904,1905,1907):
        if rows[p]['result'] or rows[p]['game_draws'] or rows[p]['feedback_draws']:raise RuntimeError('source admission discriminator')
    if rows[1906]['feedback_draws']!=4 or struct.unpack_from('<H',packets[1906],16870)[0]!=7:raise RuntimeError('ferry one-time limit discriminator')

def run(exe,out):
    exe,out=exe.resolve(),out.resolve();root=Path('work/m1').resolve();targets=[out/'entity-transport.json',out/'entity-transport.bin',out/'entity_transport_expected.h']
    if not out.is_relative_to(root) or any(not p.resolve().is_relative_to(root) or p.is_symlink() or (p.exists() and p.stat().st_nlink!=1) or p==exe or (p.exists() and p.samefile(exe)) for p in targets):raise ValueError('unaliased output must stay under work/m1')
    raw=exe.read_bytes()
    if hashlib.sha256(raw).hexdigest()!=HASH:raise ValueError('unsupported executable')
    pe=pefile.PE(data=raw);rows=[];packets=[];seen=set()
    for profile in range(CASES):
        baseline=None
        for fill in (0,0x5a,0xa5,0xff):
            row,packet,visited=execute(pe,profile,fill);seen.update(visited)
            if baseline is not None and baseline!=(row,packet):raise RuntimeError(f'transport fill-dependent {profile}')
            baseline=row,packet
        rows.append(row);packets.append(packet)
        if profile%256==255:print('Captured',profile+1,'entity transport profiles',flush=True)
    validate(rows,packets)
    out.mkdir(parents=True,exist_ok=True);targets[0].write_text(json.dumps(dict(exe_sha256=HASH,scope=__doc__,cases=rows,unique_instructions=len(seen)),indent=2)+'\n',encoding='utf-8');targets[1].write_bytes(b''.join(packets))
    h='// Native entity transport/creation; probe_win32_entity_transport.py.\n#pragma once\nstruct EntityTransportExpected{unsigned hash,result,gameDraws,feedbackDraws;};\ninline constexpr EntityTransportExpected entityTransportExpected[]={\n'
    h+='\n'.join('{'+f'{hex(r["hash"])}u,{r["result"]},{r["game_draws"]},{r["feedback_draws"]}'+'},' for r in rows)+'\n};\n';targets[2].write_text(h,encoding='utf-8');print(f'{CASES} profiles, four fills, {len(seen)} native instructions')

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--exe',type=Path,required=True);p.add_argument('--out',type=Path,required=True);a=p.parse_args();run(a.exe,a.out)
