"""Selected RCI tiles through actual 00429D26 entry and next-tile boundary.

Numeric children execute unchanged. Only active-view lookup and CRT TLS pointers
are adapted. The transport root-cost byte is an explicit fixture input. This
does not claim the non-RCI branches or the full scan's post-processing.
"""
import argparse, hashlib, json, struct
from pathlib import Path
from functools import cache
import capstone, pefile
from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EBP, UC_X86_REG_EIP, UC_X86_REG_ESP
from probe_win32_dispatch import HASH, put, u32, resolve
from probe_win32_terrain import setup, BUILD, FLAGS, ZONES, COUNTS, SECTORS
from probe_win32_growth_access import fnv

STACK, STOP, TLS = 0x2008000, 0x200f000, 0x2001000
ALTM, TEXT, UNDER, TRAFFIC, VALUE, SCAN = (0x3050000+i*0x10000 for i in range(6))
ROLES=(0x70,0x8c,0x90,0xae,0x88,0xa6,0xa8,0xc2,0x8a,0xaa,0xac,0xc4)
CASES=918


@cache
def code_thunks(pe,ranges):
    decoder=capstone.Cs(capstone.CS_ARCH_X86,capstone.CS_MODE_32);thunks=set()
    for lo,hi in ranges:
        for ins in decoder.disasm(pe.get_data(lo-0x400000,hi-lo),lo):
            if ins.mnemonic=='call' and ins.op_str.startswith('0x'):
                target=int(ins.op_str,16);resolved=resolve(pe,target)
                if resolved in (0x477937,0x47f4ab) or any(a<=resolved<b for a,b in ranges):thunks.add(target)
    return frozenset(thunks)


def fixture(profile, corners):
    if profile>=916:
        f=fixture(306,corners);f['root']=0xa5 if profile==917 else 0
        planes=list(f['planes']);build=bytearray(planes[0]);build[18*128+28]=0x1d;planes[0]=bytes(build);f['planes']=tuple(planes);return f
    role=profile//72; zone=profile//12%6+1; variant=profile%12
    f=dict(zone=zone,rotation=profile%4,seed=(0,30091,20057,15040)[variant%4],root=0xa5 if variant==11 else 0,
           population=1,count=4,tiles=1,demand=(-2000,0,2000,32767,-32768,-2001)[max(0,variant-4)%6])
    build=bytearray([0xff]*16384);flags=bytearray((i*19+profile*41)&0xbf for i in range(16384));zones=bytearray(16384);alt=[0xe01f]*16384
    text=bytes(16384);under=bytearray(16384);traffic=bytes((i*13+profile)&255 for i in range(4096));value=bytearray((i*7+profile)%32 for i in range(4096))
    def tile(x,y,b=0,z=None):
        i=x*128+y;build[i]=b;zones[i]=zone if z is None else z;alt[i]=0x8005
    def block(y,b,cls):
        h=cls//2
        for dx in range(h+1):
            for dy in range(h+1):tile(17+dx,y-dy,b)
        for j,(dx,dy) in enumerate(((0,-h),(h,-h),(h,0),(0,0))):
            zones[(17+dx)*128+y+dy]=zone|(corners[f['rotation']*4+j]&255)
        if cls==1:zones[17*128+y]=zone|0xf0
    # The fixture's vacant surrounding plots permit real expansion decisions.
    for x in range(16,20):
        for y in range(27,31):tile(x,y)
    if profile>=900:
        j=profile-900;zone=2;f.update(zone=zone,seed=15,count=(0,1,1,-1,-1,32767,-32768,4)[j//2],population=(1,2500,2501,1,0xffffffff,0xffffffff,1,10000)[j//2],tiles=2)
        for i,z in enumerate(zones):
            if z&15:zones[i]=(z&0xf0)|zone
        block(29,ROLES[5+j%2],2+j%2);block(33,ROLES[5+j%2],2+j%2)
    elif profile<864:block(29,ROLES[role],role%4+1)
    else:
        j=profile-864
        if j<12:tile(17,29,0);f['seed']=0
        elif j<20:
            cls=(j-12)%4+1;block(29,ROLES[4+cls-1],cls);f.update(seed=0,count=0,population=1)
            if j>=16:f.update(tiles=2,seed=15);block(33,ROLES[4+cls-1],cls)
            zone=1 if j%2 else 2;f['zone']=zone
            for i,z in enumerate(zones):
                if z&15:zones[i]=(z&0xf0)|zone
        elif j<28:
            zone=2;f['zone']=zone
            for i,z in enumerate(zones):
                if z&15:zones[i]=(z&0xf0)|zone
            cls=(j-20)%4+1;block(29,ROLES[cls-1],cls);f.update(seed=0,demand=2000)
            value[(17//2)*64+29//2]=(32,96,192,255)[cls-1]-(1 if j>=24 else 0)
        else:
            tile(17,29,0x1d if j<32 else 0xc6,zone if j<34 else zone|0x80)
            if j>=34:zones[17*128+29]=zone # unanchored out-of-table IDs are not admitted
    if profile<864:value[(17//2)*64+29//2]=(31,32,95,96,191,192,0,255)[variant%8]
    # Positive vacant promotion and failed-construction fallthrough. The four
    # draws are route stride/attempt, failed renewal, then accepted promotion.
    if profile==870:f['seed']=1
    if profile==384:f['count']=0 # A true gate still cannot convert zone3 to F7.
    if profile in (306,378,450):f['seed']=0;value[(17//2)*64+29//2]=(32,96,192)[(profile-306)//72]
    if profile==898:tile(17,29,0x70,zone|0x80) # nonzero marker mismatches rotation2's mask20
    boundary=884<=profile<892
    powered=(variant>=2 or boundary) and not(876<=profile<884) and profile<900
    if powered:flags[16*128+29]|=0x40 # prove orthogonal power access, not only own flag
    route=(variant>=3 or profile>=864) and profile<900
    if route:
        kind=0x1d if boundary else (0xec,0xed,0xe9)[role%3] if variant==10 else 0xe9 if variant==11 else 0x1d
        rx=16 if profile in (450,886,890) else 18
        tile(rx,29,kind,0)
        dest=3 if zone<3 else 1
        if variant!=3 or boundary:
            if kind in (0xed,0xe9):
                tile(18,30,0x2c if kind==0xed else 0,0);under[18*128+30]=1
                tile(18,31,kind,0);tile(18,32,0x70,dest)
            else:tile(rx,30,0x23 if rx==16 else 0x70,dest)
    f['planes']=(bytes(build),bytes(flags),bytes(zones),struct.pack('<16384H',*alt),text,bytes(under),traffic,bytes(value))
    return f


def execute(pe, profile, fill, corners):
    f=fixture(profile,corners);build,flags,zones,alt,text,under,traffic,value=f['planes'];cpu=setup(pe,build,flags,zones)
    for table,base,stride,plane,rows in ((0x4b3a10,ALTM,256,alt,128),(0x4b3200,TEXT,128,text,128),(0x4b3dd0,UNDER,128,under,128),(0x4b3540,TRAFFIC,64,traffic,64),(0x4b3ca8,VALUE,64,value,64)):
        cpu.mem_map(base,0x10000);cpu.mem_write(base,plane)
        for row in range(rows):put(cpu,table+row*4,base+row*stride)
    cpu.mem_map(SCAN,0x1000);put(cpu,0x4b3028,SCAN)
    for i in range(8):put(cpu,SCAN+i*4,0x12345678 if i==0 else 0xfffffffe)
    put(cpu,COUNTS+0x1ee,f['count'],2);put(cpu,0x4b3674,f['population']);put(cpu,0x4b202c,f['rotation'],2)
    demands=[-1000,1100,-1200];demands[(f['zone']-1)//2]=f['demand']
    for i,v in enumerate(demands):put(cpu,0x4b54f8+i*2,v&65535,2)
    for a,v in zip((0x4b11a0,0x4b11a4,0x4b1200),(0xfffffffe,0x12345,0xffffffff)):put(cpu,a,v)
    ranges=((0x429d26,0x42aca4),(0x448d3d,0x448e20),(0x42b083,0x42b1fd),(0x448e20,0x449a75),
            (0x42bf8f,0x42c151),(0x42b630,0x42b8c7),(0x42b1fd,0x42b559),(0x42b8c7,0x42be34),
            (0x42c26a,0x42c358),(0x42c151,0x42c232),(0x435488,0x4356c8),(0x479d15,0x479d37),
            (0x40f2a6,0x40f2c5),(0x40f2cc,0x40f319),(0x40f366,0x40f391),(0x40f39b,0x40f3be),(0x423a11,0x423a2e))
    # Only direct jump thunks resolving inside the numeric ranges or pointer adapters.
    thunks=code_thunks(pe,ranges)
    initialized=False;visited=set();draws=0;boundaries=0;calls=[]
    def instruction(m,a,n,data):
        nonlocal draws,boundaries
        if a==STOP:m.emu_stop();return
        if initialized and a==0x42ac67:
            boundaries+=1
            if boundaries==f['tiles']:m.emu_stop();return
        if initialized and a in (0x477937,0x47f4ab):
            sp=m.reg_read(UC_X86_REG_ESP);ret=u32(m,sp);m.reg_write(UC_X86_REG_EAX,TLS if a==0x47f4ab else 0x2002000);m.reg_write(UC_X86_REG_ESP,sp+4);m.reg_write(UC_X86_REG_EIP,ret);return
        allowed=(0x448baa<=a<0x448ced or a==0x4013c5 or 0x449e31<=a<0x449e43) if not initialized else a in thunks or any(lo<=a<hi for lo,hi in ranges)
        if not allowed:raise RuntimeError(f'RCI code escaped {a:08X} profile {profile}')
        visited.add(a)
        if a==0x479d15:draws+=1
        if a==0x448e20:put(m,m.reg_read(UC_X86_REG_ESP)-0x628,f['root'],1)
        if initialized and a in (0x448e20,0x42bf8f,0x42b630,0x42b1fd,0x42b8c7,0x42c151):calls.append(a)
    def written(m,access,a,n,v,data):
        spans=[(STACK-0x3000,STACK+12)]
        if not initialized:spans.append((0x4b1ec0,0x4b1f80))
        else:spans.extend(((0x4b08f8,0x4b08fa),(BUILD,BUILD+16384),(FLAGS,FLAGS+16384),(ZONES,ZONES+16384),(COUNTS,COUNTS+512),(SECTORS,SECTORS+32),(SCAN,SCAN+32),(TRAFFIC,TRAFFIC+4096),(TLS+20,TLS+24),(0x4b4068,0x4b5068),(0x4b5508,0x4b550a),(0x4b3024,0x4b3026),(0x4b11a0,0x4b11a8),(0x4b1200,0x4b1204)))
        if not any(lo<=a and a+n<=hi for lo,hi in spans):raise RuntimeError(f'RCI write escaped {a:08X}/{n}')
    cpu.hook_add(UC_HOOK_CODE,instruction);cpu.hook_add(UC_HOOK_MEM_WRITE,written)
    put(cpu,STACK,STOP);cpu.reg_write(UC_X86_REG_ESP,STACK);cpu.emu_start(0x448baa,STOP,count=200)
    if cpu.reg_read(UC_X86_REG_EIP)!=STOP:raise RuntimeError('initializer incomplete')
    initialized=True;cpu.mem_write(STACK-0x3000,bytes([fill])*0x3000);put(cpu,TLS+20,f['seed'])
    for i,v in enumerate((STOP,17,29)):put(cpu,STACK+i*4,v)
    cpu.reg_write(UC_X86_REG_ESP,STACK);cpu.emu_start(0x429d26,STOP,count=200000)
    if cpu.reg_read(UC_X86_REG_EIP)!=0x42ac67 or cpu.reg_read(UC_X86_REG_ESP)!=STACK-0x34 or cpu.reg_read(UC_X86_REG_EBP)!=STACK-4:raise RuntimeError('RCI boundary/frame incomplete')
    for base,plane in ((ALTM,alt),(TEXT,text),(UNDER,under),(VALUE,value)):
        if bytes(cpu.mem_read(base,len(plane)))!=plane:raise RuntimeError('read-only plane changed')
    packet=b''.join(bytes(cpu.mem_read(a,n)) for a,n in ((BUILD,16384),(FLAGS,16384),(ZONES,16384),(TRAFFIC,4096),(COUNTS,512),(SECTORS,32),(SCAN,32),(0x4b11a0,8),(0x4b1200,4),(TLS+20,4)))
    return dict(profile=profile,hash=fnv(packet),draws=draws,calls=calls),packet,visited


def run(exe,out):
    exe,out=exe.resolve(),out.resolve();root=Path('work/m1').resolve();targets=[out/'rci-growth.json',out/'rci_growth_expected.h']
    if not out.is_relative_to(root) or any(not p.resolve().is_relative_to(root) or p.is_symlink() or (p.exists() and p.stat().st_nlink!=1) or p==exe or (p.exists() and p.samefile(exe)) for p in targets):raise ValueError('unaliased outputs must stay under work/m1')
    raw=exe.read_bytes()
    if hashlib.sha256(raw).hexdigest()!=HASH:raise ValueError('unsupported executable SHA256')
    pe=pefile.PE(data=raw);corners=struct.unpack('<16H',pe.get_data(0x4c3f08-0x400000,32));rows=[];visited=set()
    for profile in range(CASES):
        baseline=None
        for fill in (0,0x5a,0xa5,0xff):
            row,packet,seen=execute(pe,profile,fill,corners);visited.update(seen)
            if baseline is not None and (row,packet)!=baseline:raise RuntimeError(f'extra stack input at profile {profile}')
            baseline=row,packet
        rows.append(row)
    # Keep the named discriminators live if fixture construction changes.
    if any(0x42b8c7 not in rows[i]['calls'] for i in (306,378,450,870)):raise RuntimeError('positive promotion fixture did not promote')
    if 0x42c151 not in rows[450]['calls']:raise RuntimeError('composed promotion did not split')
    if any(rows[i]['calls']!=[0x42b630,0x42b630] for i in (900,901)):raise RuntimeError('successive cached F7 fixture did not convert both tiles')
    if any(0x42b8c7 not in rows[a]['calls'] or 0x42b8c7 in rows[b]['calls'] for a,b in ((884,888),(885,889),(886,890))):raise RuntimeError('land-value boundary did not discriminate')
    if rows[898]['draws'] or rows[384]['calls']!=[0x42b1fd]:raise RuntimeError('admission/F7 zone control failed')
    if (rows[916]['draws'],rows[917]['draws'])!=(6,5) or rows[916]['hash']==rows[917]['hash']:raise RuntimeError('explicit root-byte pair did not discriminate')
    out.mkdir(parents=True,exist_ok=True);targets[0].write_text(json.dumps(dict(exe_sha256=HASH,scope=__doc__,cases=rows,unique_instructions=len(visited)),indent=2)+'\n',encoding='utf-8')
    header='// Generated by probe_win32_rci_growth.py; actual parent entry, selected RCI tiles.\n#pragma once\nstruct RciGrowthExpected{unsigned hash,draws;};\ninline constexpr RciGrowthExpected rciGrowthExpected[]={'+','.join('{'+f'0x{r["hash"]:08x}u,{r["draws"]}u'+'}' for r in rows)+'};\n'
    targets[1].write_text(header,encoding='utf-8');print(f'{len(rows)} profiles, four literal-packet fills, {len(visited)} instructions')


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('--exe',type=Path,required=True);parser.add_argument('--out',type=Path,required=True);args=parser.parse_args();run(args.exe,args.out)
