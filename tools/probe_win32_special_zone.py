"""Actual0042C393 special-zone placement and all reached numeric children.

Placement/preclear/count/underground/dirty functions execute unchanged. Only
view lookup/invalidation and host USER32 UnionRect are environment adapters.
Synthetic geometry inputs are explicit; original placement lookup bytes remain.
"""
import argparse,hashlib,json,struct,ctypes
from pathlib import Path
from functools import cache
from ctypes import wintypes
import pefile,capstone
from unicorn import UC_HOOK_CODE,UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX,UC_X86_REG_ECX,UC_X86_REG_EBP,UC_X86_REG_EBX,UC_X86_REG_ESI,UC_X86_REG_EDI,UC_X86_REG_EIP,UC_X86_REG_ESP
from probe_win32_dispatch import HASH,put,u32,resolve
from probe_win32_terrain import setup,BUILD,FLAGS,ZONES,COUNTS,SECTORS
from probe_win32_growth_access import fnv
from probe_win32_entity_dirty import USER

STACK,STOP,VIEW,UNION,TLS=0x2008000,0x200f000,0x2002000,0x200f100,0x2001000
ALTM,TERRAIN,UNDER,TEXT,METRICS,THINGS=(0x3050000+i*0x10000 for i in range(6))
SINGLES=(0xe1,0xe2,0xe3,0xe4,0xe5,0xe6,0xe7,0xe8,0xea)
BLOCKS=(0xee,0xef,0xf0,0xf1,0xf2,0xf6)
DX,DY=(0,1,0,-1),(1,0,-1,0)
CASES=1472


def fixture(profile):
    f=dict(x=17,y=29,building=0xe9,zone=7,rotation=profile%4,ddcount=profile%2,zoom=profile//4%3,
           origin=(profile%3*11-7,profile%5*13-9),automatic=profile%2,labels=profile%3,dirty=(11,22,33,44) if profile%2 else (0,-1000,0,0))
    build=bytearray(16384);flags=bytearray((i*19+profile*41)&0xbb for i in range(16384));zones=bytearray(16384)
    terrain=bytearray(16384);under=bytes((i*13+profile)%36 for i in range(16384));text=bytes((i*7+profile)%51 for i in range(16384));alt=[0x8000|((i+profile)&31)|(((i*3+profile)&31)<<5) for i in range(16384)]
    def tile(x,y,b=0,z=None,bits=None):
        if 0<=x<128 and 0<=y<128:
            i=x*128+y;build[i]=b;zones[i]=f['zone']&15 if z is None else z
            if bits is not None:flags[i]=bits
    def region():
        for x in range(12,37):
            for y in range(24,47):tile(x,y)
    if profile<256:
        f.update(x=16+(profile&1),y=28+((profile>>1)&1),building=0xdd,ddcount=profile>>2&1,rotation=(profile>>3)%4,zone=(7,8,9,0x107)[profile//32%4]);region()
        if profile>=128:
            for dx,dy,b in ((1,0,0xdd),(0,1,0xdd),(2,0,0xde),(0,2,0xde)):tile(f['x']+dx,f['y']+dy,b,bits=(profile>>4)&2)
    elif profile<512:
        j=profile-256;d=j%4;f.update(x=16+(j//4&1),y=28+(j//8&1),building=0xe0,rotation=j//16%4,zone=(7,8,9,0x107)[j//64]);region()
        for k in range(1,6):tile(f['x']+DX[d]*k,f['y']+DY[d]*k,bits=4|(profile&2))
        alt[(f['x']+DX[d]*5)*128+f['y']+DY[d]*5]=0x8000|5|(7<<5)
    elif profile<800:
        j=profile-512;f.update(building=SINGLES[j//32],zone=(7,8,9,0x107)[j//8%4]);region()
        old=(0,4,5,12,13,0x1c,0xc6,0xe1)[j%8];tile(f['x'],f['y'],old,bits=4 if j%8==1 else None)
        if j%8==3:terrain[f['x']*128+f['y']]=1
    elif profile<992:
        j=profile-800;v=j%32;f.update(building=BLOCKS[j//32],zone=(7,8,9,0x107)[v//8]);region()
        x,y=f['x']&~1,f['y']&~1
        if v%8==1:tile(x,y,5)
        elif v%8==2:tile(x,y,0x1d)
        elif v%8==3:tile(x,y,0xc6)
        elif v%8==4:tile(x+1,y,0xeb)
        elif v%8==5:tile(x,y,0xeb)
        elif v%8==6:tile(x+1,y+1,0xdd)
        elif v%8==7:tile(x,y,0,(f['zone']+1)&15)
    elif profile<1120:
        j=profile-992;f.update(x=18,y=30,building=0xf9,zone=(7,8,9,0x107)[j//32]);region()
        # Mismatches can stop after zero/one/two left/up moves.
        if j%4<2:tile(17,30,0,0)
        elif j%4==2:tile(16,30,0,0)
        origin_x=18 if j%4<2 or f['zone']>15 else 17 if j%4==2 else 16
        if j//4%4<2:tile(origin_x,29,0,0)
        elif j//4%4==2:tile(origin_x,28,0,0)
    elif profile<1184:
        j=profile-1120;region()
        if j<16:
            f.update(x=20,y=21,building=0xdd,zone=8,rotation=j%4);region()
            for x in range(20,28):tile(x,21)
            if j<8:tile(20,21,0xc6);tile(21,21,0xdd)
            else:tile(21,21,0xc6)
        elif j<40:
            v=j-16;d=v%4;f.update(x=16,y=28,building=0xe0,zone=8);region()
            for k in range(1,6):tile(16+DX[d]*k,28+DY[d]*k,bits=4)
            last=(16+DX[d]*5)*128+28+DY[d]*5;alt[last]=5|(7<<5)
            if v//4==0:alt[last]=5|(6<<5)
            elif v//4==1:tile(16+DX[d]*3,28+DY[d]*3,0x1d,bits=4)
            elif v//4==2:tile(16+DX[d]*4,28+DY[d]*4,bits=0)
            elif v//4==3:terrain[16*128+28]=1
            elif v//4==4:tile(16,28,0xc6)
            else:
                # Earlier valid water neighbour wins, even with a blocked path.
                tile(16,29,0x1d,bits=4)
        else:
            v=j-40;edges=(0,1,126,127);f.update(x=edges[v%4],y=edges[v//4%4],building=BLOCKS[v//4%6],zone=7)
            x,y=f['x']&~1,f['y']&~1
            for dx in range(2):
                for dy in range(2):tile(x+dx,y+dy,0xc6 if dx==dy==0 else 0)
    elif profile<1440:
        f['building']=profile-1184;zones[:]=bytes([7])*16384
    else:
        f.update(building=(-32768,-1,256,32767)[(profile-1440)%4],zone=(7,8,0x107,0)[(profile-1440)//4%4])
    if profile==1460:
        f.update(x=127,y=127,building=0xf9,zone=7)
        for x,y in ((126,127),(125,127),(125,126),(125,125)):tile(x,y)
        tile(125,125,0xef,0xa7);tile(127,127,0xe1,0xb8)
    if profile==1461:f.update(x=1,y=29,building=0xf9,zone=7);tile(1,29)
    if f['zone']!=7 and profile!=1088 and profile<1456:flags[(f['x']-1)*128+f['y']]|=0x40
    if profile==536:zones[f['x']*128+f['y']]=0xa6
    if profile==808:tile(16,28,0xe1,0xa8,0xfb);tile(17,28,13,0xb8)
    if profile in (321,520):
        text=bytearray(text);text[f['x']*128+f['y']]=201;text=bytes(text)
    f['planes']=(bytes(build),bytes(flags),bytes(zones),struct.pack('<16384H',*alt),bytes(terrain),under,text)
    return f


RANGES=((0x42c393,0x42cfd9),(0x42d336,0x42d48e),(0x4342f7,0x4347c8),(0x435488,0x4356c8),
        (0x435840,0x4358da),(0x42b083,0x42b1b2),(0x43f82f,0x43f9da),(0x42e439,0x42e860),(0x443c05,0x443f8c))
PORT_RANGES=((0x4448e9,0x444b96),(0x444c3e,0x444d4b),(0x444d8a,0x444f9a),(0x442cad,0x442cde),(0x44389c,0x443935))
VEHICLE_WORDS=(0x4d1850,0x4d1854,0x4d1858,0x4d1864)


@cache
def context(pe,parent=False,ports=False,extra_ranges=(),extra_entries=()):
    imports={i.name.decode():i.address for e in pe.DIRECTORY_ENTRY_IMPORT for i in e.imports if i.name}
    decoder=capstone.Cs(capstone.CS_ARCH_X86,capstone.CS_MODE_32);thunks=set()
    ranges=RANGES+(((0x429d26,0x42aca4),(0x479d15,0x479d37)) if parent else ())+(PORT_RANGES if ports else ())+extra_ranges
    entries=set(extra_entries)|{a for a,b in ranges}|{0x477937,0x40af21,0x47f4ab}|({0x41ea6f} if ports else set())
    for lo,hi in ranges:
        for ins in decoder.disasm(pe.get_data(lo-0x400000,hi-lo),lo):
            if ins.mnemonic=='call' and ins.op_str.startswith('0x'):
                target=int(ins.op_str,16)
                if 0x400000<=target<0x500000 and resolve(pe,target) in entries:thunks.add(target)
    return imports['UnionRect'],frozenset(thunks),ranges


def execute(pe,profile,fill,supplied=None,continuation=None):
    f=fixture(profile) if supplied is None else supplied;ports=bool(f.get('port_growth'));parent='military_mode' in f or ports;whole=bool(f.get('full_scan'))
    build,flags,zones,alt,terrain,under,text=f['planes'];cpu=setup(pe,build,flags,zones);union,thunks,ranges=context(pe,parent,ports,continuation.ranges if continuation else (),continuation.entries if continuation else ());geometry_profile=f.get('geometry_profile',profile)
    for table,base,stride,plane in ((0x4b3a10,ALTM,256,alt),(0x4b2b58,TERRAIN,128,terrain),(0x4b3dd0,UNDER,128,under),(0x4b3200,TEXT,128,text)):
        cpu.mem_map(base,0x10000);cpu.mem_write(base,plane)
        for row in range(128):put(cpu,table+row*4,base+row*stride)
    cpu.mem_map(METRICS,0x10000);cpu.mem_map(THINGS,0x10000);put(cpu,0x4b3db8,METRICS);put(cpu,0x4b3034,THINGS)
    cpu.mem_write(0x4cff38,bytes(34));cpu.mem_write(0x4d00a0,bytes(17));cpu.mem_write(0x4d00b8,bytes(17));cpu.mem_write(0x4d00d0,bytes(17))
    if geometry_profile==321:
        cpu.mem_write(THINGS,bytes((1,0,0,f['x'],f['y'],0,0,0,0,0,0,0)))
        put(cpu,0x4d00a1,40,1);put(cpu,0x4d00b9,37,1);put(cpu,0x4d00d1,25,1)
    for i in range(1500):cpu.mem_write(METRICS+i*8+4,struct.pack('<2H',(i*13+geometry_profile)%127+1,(i*7+geometry_profile)%97+1))
    for i in range(72):put(cpu,0x4cf4b0+i*2,(i*3+geometry_profile)%100,2);put(cpu,0x4cf540+i*2,(i*5+geometry_profile)%100,2)
    for a,v,n in ((VIEW+0x140,f['zoom'],2),(VIEW+0x142,f['automatic'],4),(0x4b3918,f['origin'][0],2),(0x4b391c,f['origin'][1],2),(0x4d1cd8,0,4),(0x4d1ce4,f['labels'],4),(0x4b202c,f['rotation'],2),(union,UNION,4),(0x4b301c,0xfffe,2),(COUNTS+0x1ba,f['ddcount'],2)):put(cpu,a,v,n)
    cpu.mem_write(VIEW+0x130,struct.pack('<4i',-100000,-100000,100000,100000));cpu.mem_write(0x4b3948,struct.pack('<4i',*f['dirty']))
    for a,v in zip((0x4b3a00,0x4b3c24,0x4b2de4,0x4b3420),(1000,1000,0,0)):put(cpu,a,v,2)
    cpu.mem_write(STACK-0x2000,bytes([fill])*0x2000)
    for i,v in enumerate((STOP,f['x'],f['y']) if parent else (STOP,f['x'],f['y'],f['building'],f['zone'])):put(cpu,STACK+i*4,v&0xffffffff)
    if parent:
        put(cpu,0x4b50e4,f.get('military_mode',0),1);put(cpu,TLS+20,f['seed']);cpu.mem_write(SECTORS,struct.pack('<16H',*f['sectors']))
    if ports:
        cpu.mem_write(COUNTS,struct.pack('<256H',*f['normal_counts']));cpu.mem_write(THINGS,f['things'])
        for a,v in zip(VEHICLE_WORDS,f['vehicle_words']):put(cpu,a,v,2)
        put(cpu,0x4d1870,f['timer']);put(cpu,0x4cff5c,f['ship'][0],2);put(cpu,0x4cff60,f['ship'][1],2)
        for a,key in ((0x4d00a0,'upper'),(0x4d00b8,'lower'),(0x4d00d0,'half')):cpu.mem_write(a,bytes(f[key]))
    if whole:
        put(cpu,0x4d1860,0x1357,2);put(cpu,0x4d1868,0x2468,2)
        if not ports:
            for a,v in zip(VEHICLE_WORDS,(0x1111,0x2222,0x3333,0x4444)):put(cpu,a,v,2)
            put(cpu,0x4d1870,0x55667788);put(cpu,0x4cff5c,-1234&65535,2);put(cpu,0x4cff60,2345,2)
    if continuation:continuation.prepare(cpu,f)
    canaries={r:v^(fill*0x01010101) for r,v in ((UC_X86_REG_EBP,0x12345678),(UC_X86_REG_EBX,0xa1b2c3d4),(UC_X86_REG_ESI,0xf0e0d0c0),(UC_X86_REG_EDI,0x76543210))}
    for r,v in canaries.items():cpu.reg_write(r,v)
    cpu.reg_write(UC_X86_REG_ESP,STACK);visited=set();calls=[];dirty_zones=[];invalidations=0;draws=0;attempts=[];pending=None;creations=[];sounds=[];visits=[];host_events=[];footers=0
    def instruction(m,a,n,data):
        nonlocal invalidations,draws,pending,footers
        if a==STOP:m.emu_stop();return
        if continuation and continuation.instruction(m,a,visits):return
        if parent and not whole and a==0x42ac67:m.emu_stop();return
        if whole and a==0x429dee:
            x,y=m.reg_read(UC_X86_REG_EBX)&65535,m.reg_read(UC_X86_REG_ESI)&65535
            visits.append((x,y,m.reg_read(UC_X86_REG_EDI)&65535,m.reg_read(UC_X86_REG_EAX)&255))
        if whole and a==0x42ac98:footers+=1
        if pending is not None and a==pending:
            accepted=m.reg_read(UC_X86_REG_EAX)
            if accepted not in (0,1):raise RuntimeError('military child return')
            attempts[-1]['accepted']=bool(accepted);pending=None
        if a in (0x40af21,UNION) or (a==0x477937 and not(continuation and any(lo<=a<hi for lo,hi in continuation.ranges))) or (parent and a==0x47f4ab) or (ports and a==0x41ea6f):
            sp=m.reg_read(UC_X86_REG_ESP);ret=u32(m,sp);adjust=0;result=0
            if a==0x477937:result=VIEW
            elif a==0x47f4ab:result=TLS
            elif a==0x41ea6f:
                if m.reg_read(UC_X86_REG_ECX)!=0x4b6a70 or u32(m,sp+4)!=0x205:raise RuntimeError('port ship sound binding')
                sx,sy=(struct.unpack('<h',m.mem_read(a,2))[0] for a in (0x4cff5c,0x4cff60))
                if struct.unpack('<H',m.mem_read(0x4d1858,2))[0]!=f['vehicle_words'][2] or m.mem_read(TEXT+sx*128+sy,1)[0]!=text[sx*128+sy]:raise RuntimeError('port ship sound order')
                slot=next(i for i in range(1,40) if f['things'][i*12]==0);record=bytes(m.mem_read(THINGS+slot*12,12))
                if record[0]!=3 or (record[3],record[4])!=(sx,sy) or record[10]!=text[sx*128+sy] or any(record[i]!=f['things'][slot*12+i] for i in (8,9,11)):raise RuntimeError('port ship sound record order')
                sounds.append(0x205);adjust=4;result=1
                if whole:host_events.append((*visits[-1][:2],1))
            elif a==0x40af21:
                if m.reg_read(UC_X86_REG_ECX)!=VIEW or u32(m,sp+4) or u32(m,sp+8):raise RuntimeError('special-zone invalidate binding')
                invalidations+=1;adjust=8
                if whole:host_events.append((*visits[-1][:2],0))
            else:
                dst,left,right=(u32(m,sp+i)for i in(4,8,12))
                if dst!=0x4b3948 or left!=dst or not STACK-0x2000<=right<=STACK-16:raise RuntimeError('special-zone UnionRect ownership')
                ra=wintypes.RECT(*struct.unpack('<4i',m.mem_read(left,16)));rb=wintypes.RECT(*struct.unpack('<4i',m.mem_read(right,16)));out=wintypes.RECT()
                result=int(USER.UnionRect(ctypes.byref(out),ctypes.byref(ra),ctypes.byref(rb)));m.mem_write(dst,struct.pack('<4i',out.left,out.top,out.right,out.bottom));adjust=12
            m.reg_write(UC_X86_REG_EAX,result);m.reg_write(UC_X86_REG_ESP,sp+4+adjust);m.reg_write(UC_X86_REG_EIP,ret);return
        if not(a in thunks or any(lo<=a<hi for lo,hi in ranges)):raise RuntimeError(f'special-zone code escaped {a:08X} at {profile}')
        visited.add(a)
        if a==0x479d15:draws+=1
        if ports and a in (0x4448e9,0x444c3e,0x444d8a):
            sp=m.reg_read(UC_X86_REG_ESP);creations.append((a,tuple(u32(m,sp+i*4)&65535 for i in range(1,4 if a==0x4448e9 else 3))))
        if parent and a==0x42c393:
            sp=m.reg_read(UC_X86_REG_ESP);pending=u32(m,sp);attempts.append(dict(building=u32(m,sp+12)&65535))
            if ports or whole:
                args=tuple(u32(m,sp+i*4)&65535 for i in range(1,5))
                if (args[:2]!=visits[-1][:2] if whole else args[0]!=f['x'] or args[1]!=f['y'])or args[3]!=(f['zone']if ports else 7):raise RuntimeError('special placement argument binding')
                attempts[-1]['arguments']=args
        if a in (0x42d336,0x4342f7,0x435488,0x435840,0x42e439,0x42b083,0x43f82f,0x443c05):
            sp=m.reg_read(UC_X86_REG_ESP);argc={0x4342f7:4,0x435488:3,0x435840:3,0x43f82f:3,0x443c05:1}.get(a,2)
            args=tuple(u32(m,sp+i*4)&65535 for i in range(1,argc+1));calls.append((a,args))
            if a==0x42e439:dirty_zones.append(m.mem_read(ZONES+args[0]*128+args[1],1)[0]&15)
    def written(m,access,a,n,v,data):
        if continuation and continuation.writable(a,n):return
        spans=((STACK-0x2000,STACK),(STACK+4,STACK+6),(STACK+8,STACK+10),(BUILD,BUILD+16384),(FLAGS,FLAGS+16384),(ZONES,ZONES+16384),(UNDER,UNDER+16384),(COUNTS,COUNTS+512),(SECTORS,SECTORS+32),(0x4b301c,0x4b301e),(0x4b3948,0x4b3958),(0x4b3a00,0x4b3a02),(0x4b3c24,0x4b3c26),(0x4b2de4,0x4b2de6),(0x4b3420,0x4b3422))+(((TLS+20,TLS+24),(0x4b08f8,0x4b08fa)) if parent else ())
        if ports:spans+=((THINGS,THINGS+480),(TEXT,TEXT+16384),(0x4d1870,0x4d1874),(0x4cff5c,0x4cff5e),(0x4cff60,0x4cff62))+tuple((a,a+2) for a in VEHICLE_WORDS)
        if not any(lo<=a and a+n<=hi for lo,hi in spans):raise RuntimeError(f'special-zone write escaped {a:08X}/{n}')
    cpu.hook_add(UC_HOOK_CODE,instruction);cpu.hook_add(UC_HOOK_MEM_WRITE,written);cpu.emu_start(0x429d26 if parent else 0x42c393,STOP,count=2000000 if whole else 100000)
    result=cpu.reg_read(UC_X86_REG_EAX)
    if whole:
        expected=[(x,y)for x in range(f['x'],128,4)for y in range(f['y'],128,4)]
        if cpu.reg_read(UC_X86_REG_EIP)!=STOP or cpu.reg_read(UC_X86_REG_ESP)!=STACK+4 or pending is not None or any(cpu.reg_read(r)!=v for r,v in canaries.items()):raise RuntimeError('whole special-zone cdecl return')
        if [(x,y)for x,y,_,_ in visits]!=expected or footers!=1 or u32(cpu,0x4b394c)!=0xfffffc18:raise RuntimeError('whole special-zone traversal/footer')
    elif parent:
        if cpu.reg_read(UC_X86_REG_EIP)!=0x42ac67 or cpu.reg_read(UC_X86_REG_ESP)!=STACK-0x34 or cpu.reg_read(UC_X86_REG_EBP)!=STACK-4 or pending is not None:raise RuntimeError('military parent frame/boundary incomplete')
        if any(u32(cpu,STACK-offset)!=canaries[r] for r,offset in ((UC_X86_REG_EBP,4),(UC_X86_REG_EBX,0x2c),(UC_X86_REG_ESI,0x30),(UC_X86_REG_EDI,0x34))):raise RuntimeError('military saved parent frame clobber')
    else:
        if cpu.reg_read(UC_X86_REG_EIP)!=STOP or cpu.reg_read(UC_X86_REG_ESP)!=STACK+4 or result not in (0,1):raise RuntimeError('special-zone return/frame incomplete')
        if any(cpu.reg_read(r)!=v for r,v in canaries.items()):raise RuntimeError('special-zone callee-saved register clobber')
    for base,plane in ((ALTM,alt),(TERRAIN,terrain))+(() if ports else ((TEXT,text),)):
        if bytes(cpu.mem_read(base,len(plane)))!=plane:raise RuntimeError('special-zone read-only plane mutated')
    packet=b''.join(bytes(cpu.mem_read(a,n))for a,n in ((BUILD,16384),(FLAGS,16384),(ZONES,16384),(UNDER,16384),(COUNTS,512),(SECTORS,32),(0x4b301c,2),(0x4b3948,16)))
    packet+=b''.join(bytes(cpu.mem_read(a,2))for a in(0x4b3a00,0x4b3c24,0x4b2de4,0x4b3420))+struct.pack('<2I',invalidations,u32(cpu,TLS+20) if parent else result)
    if parent:row=dict(profile=profile,hash=fnv(packet),invalidations=invalidations,calls=calls,dirty_zones=dirty_zones,attempts=attempts,draws=draws)
    else:row=dict(profile=profile,hash=fnv(packet),accepted=bool(result),invalidations=invalidations,calls=calls,dirty_zones=dirty_zones)
    if ports:
        packet+=bytes(cpu.mem_read(THINGS,480))+bytes(cpu.mem_read(TEXT,16384))+b''.join(bytes(cpu.mem_read(a,2)) for a in VEHICLE_WORDS)+bytes(cpu.mem_read(0x4d1870,4))+bytes(cpu.mem_read(0x4cff5c,2))+bytes(cpu.mem_read(0x4cff60,2))+struct.pack('<I',len(sounds))
        row.update(hash=fnv(packet),creations=creations,sounds=sounds)
    if whole:
        if bytes(cpu.mem_read(0x4d1860,2))+bytes(cpu.mem_read(0x4d1868,2))!=struct.pack('<2H',0x1357,0x2468):raise RuntimeError('unrelated vehicle counters changed')
        if not ports:packet+=b''.join(bytes(cpu.mem_read(a,2))for a in VEHICLE_WORDS)+bytes(cpu.mem_read(0x4d1870,4))+bytes(cpu.mem_read(0x4cff5c,2))+bytes(cpu.mem_read(0x4cff60,2))
        packet+=bytes(cpu.mem_read(0x4d1860,2))+bytes(cpu.mem_read(0x4d1868,2))
        packet+=struct.pack('<I',len(visits))+b''.join(struct.pack('<HHBB',*v)for v in visits)+struct.pack('<I',len(host_events))+b''.join(struct.pack('<HHB',*v)for v in host_events)
        row.update(hash=fnv(packet),visits=visits,host_events=host_events)
    if continuation:
        extension,diagnostics=continuation.finish(cpu,visits);packet+=extension;row.update(diagnostics,hash=fnv(packet))
    return row,packet,visited


def validate_rows(rows):
    if len(rows)!=CASES or any(any(z!=0 for z in r['dirty_zones'])for r in rows):raise RuntimeError('dirty schedule discriminator changed')
    if not rows[321]['accepted'] or rows[321]['invalidations']!=2 or not any(c[0]==0x443c05 for c in rows[321]['calls']):raise RuntimeError('active entity composition not reached')
    if rows[1088]['accepted'] or [c[0] for c in rows[1088]['calls']]!=[0x42b083]:raise RuntimeError('raw-zone power control not reached')
    if not rows[536]['accepted'] or rows[536]['dirty_zones']!=[0]:raise RuntimeError('raw-zone child success not reached')
    if [c[0] for c in rows[808]['calls']]!=[0x42b083,0x42d336,0x435488,0x42d336,0x4342f7]:raise RuntimeError('preclear/refused-child discriminator changed')
    if any(not rows[i]['accepted'] for i in (1120,1128,1460,1461)):raise RuntimeError('live runway/border controls not reached')
    for profile in (1120,1128):
        if [tuple(c[1][:2]) for c in rows[profile]['calls'] if c[0]==0x435488 and c[1][2]==0xdd]!=[(x,21) for x in range(20,25)]:raise RuntimeError('runway live-count discriminator changed')
    if not rows[1417]['accepted'] or rows[1417]['calls']:raise RuntimeError('unknown metadata-kind ID was not a no-op')
    if not rows[1460]['accepted'] or [c[0] for c in rows[1460]['calls']]!=[a for _ in range(9)for a in (0x435488,0x435840)]:raise RuntimeError('F9 edge writer order changed')


def run(exe,out):
    exe,out=exe.resolve(),out.resolve();root=Path('work/m1').resolve();targets=[out/'special-zone.json',out/'special_zone_expected.h']
    if not out.is_relative_to(root) or any(not p.resolve().is_relative_to(root) or p.is_symlink() or (p.exists() and p.stat().st_nlink!=1) or p==exe or (p.exists() and p.samefile(exe))for p in targets):raise ValueError('unaliased outputs must stay under work/m1')
    raw=exe.read_bytes()
    if hashlib.sha256(raw).hexdigest()!=HASH:raise ValueError('unsupported executable SHA256')
    pe=pefile.PE(data=raw);rows=[];visited=set()
    for profile in range(CASES):
        baseline=None
        for fill in (0,0x5a,0xa5,0xff):
            row,packet,seen=execute(pe,profile,fill);visited.update(seen)
            if baseline is not None and (row,packet)!=baseline:raise RuntimeError(f'extra native stack input at {profile}')
            baseline=row,packet
        rows.append(row)
    validate_rows(rows)
    out.mkdir(parents=True,exist_ok=True);targets[0].write_text(json.dumps(dict(exe_sha256=HASH,scope=__doc__,cases=rows,unique_instructions=len(visited)),indent=2)+'\n',encoding='utf-8')
    header='// Generated by probe_win32_special_zone.py; complete parent with actual numeric children.\n#pragma once\ninline constexpr unsigned specialZoneExpected[]={'+','.join(f'0x{r["hash"]:08x}u' for r in rows)+'};\n'
    targets[1].write_text(header,encoding='utf-8');print(f'{len(rows)} profiles, four literal-packet/ordered-child fills, {len(visited)} instructions')


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('--exe',type=Path,required=True);parser.add_argument('--out',type=Path,required=True);args=parser.parse_args();run(args.exe,args.out)
