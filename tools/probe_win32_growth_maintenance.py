"""Original00429D26 remaining maintenance admission, stopping before external work.

Highway decline stops at Center entry, underground35 at general removal entry.
No child/Center is acknowledged or faked. Other underground writers execute
unchanged to next-tile42AC67. Static post-Center/child instructions are separate
evidence, not a continuous capture. Synthetic tables only; no original lookup
contents are exported.
"""
import argparse,hashlib,json,struct
from pathlib import Path
import pefile
from unicorn import UC_HOOK_CODE,UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX,UC_X86_REG_EBX,UC_X86_REG_ECX,UC_X86_REG_ESI,UC_X86_REG_EDI,UC_X86_REG_EBP,UC_X86_REG_ESP,UC_X86_REG_EIP
from probe_win32_dispatch import HASH,put,u32,resolve
from probe_win32_terrain import setup,interval,BUILD,FLAGS,ZONES,COUNTS,SECTORS
from probe_win32_census_history import words
from probe_win32_power import function_instructions
from probe_win32_growth_access import fnv
STACK,STOP,TLS,VIEW,UNDER,ACCOUNTS=0x2008000,0x200f000,0x2001000,0x2002000,0x3060000,0x3070000
HIGHWAYS=tuple(range(0x51,0x5d))+(0x6a,0x6b)
ELIGIBLE=tuple(range(1,16))+(31,32,34,35)
COORDS=((16,28),(17,29),(0,0),(127,127),(126,127),(127,126),(0,127),(127,0))
RATES=(0,100,0,0x10064,65535,32767,32768,-32769,-100,0,1,38,39,49,50,255,256,304,305,0,0,0,0,100)
CASES=336+256+456+512+48+512+76

def fixture(case):
    v=case%24;f=dict(x=COORDS[v%8][0],y=COORDS[v%8][1],building=0x51,zone=0,under=1,
        rate=RATES[v],feedback=64 if v in(1,3,20,23)else 2 if v in(2,19)else 0x8000 if v==21 else 0,
        seed=20057 if v in(9,10)else 30091 if v in(11,12)else 0,weather=(0,1,49,50,99,100,254,255)[v%8],
        count=(0,1,65535,32768)[case%4],rotation=case%4)
    if case<336:f.update(building=HIGHWAYS[case//24],zone=(v%16)<<4)
    elif case<592:f.update(building=case*17&255,zone=0xba,under=case-336,rate=0,feedback=0,seed=0)
    elif case<1048:f.update(building=case*29&255,zone=((v%16)<<4)|10+v%6,under=ELIGIBLE[(case-592)//24])
    elif case<1560:
        q=case-1048;weather=q//2
        f.update(building=0x51 if q%2 else 0x6b,zone=0xf0,rate=weather+38+q%2,weather=weather,feedback=0,seed=0)
    elif case<1608:
        q=case-1560;f.update(building=(0,255,0x51,0xc9,0x3f,0xe3,0x70,0)[q%8],zone=(q%16<<4)|10+q//8,under=(0,1,15,16,31,33,35,255)[q%8],rate=0,feedback=0,seed=0)
    elif case<2120:
        q=case-1608;weather=q//2
        f.update(building=0x6a if q%2 else 0x58,zone=0xa0,rate=weather+17+q%2,weather=weather,feedback=0,seed=30091)
    else:
        q=case-2120;k=q%4
        f.update(building=case*13&255,zone=(v%16<<4)|10+v%6,under=ELIGIBLE[q//4],rate=(67,68,39,0)[k],weather=0,feedback=64 if k==3 else 0,seed=30091 if k<2 else 0)
    f['highway']=case<336 or 1048<=case<1560 or 1608<=case<2120
    f['account']=12 if f['highway']else 14
    return f

def context(pe):
    allowed=interval(pe,0x429d26,0x42ac67)|interval(pe,0x435840,0x4358da)|function_instructions(pe,0x479d15)|function_instructions(pe,0x46f668)
    thunks={0x402725:0x477937,0x402bb7:0x46f668,0x401edd:0x435840,0x4019b0:0x4348fc,0x4022a2:0x44a2b1}
    if any(resolve(pe,a)!=b for a,b in thunks.items()):raise ValueError('maintenance thunk binding changed')
    return allowed|set(thunks)

def execute(pe,case,fill,allowed,f=None):
    f=fixture(case)if f is None else f;root=f['x']*128+f['y']
    build=bytearray(16384);flags=bytearray([0xa5])*16384;zones=bytearray([0xf7])*16384
    build[root]=f['building'];zones[root]=f['zone'];cpu=setup(pe,build,flags,zones)
    cpu.mem_map(UNDER,0x4000);cpu.mem_map(ACCOUNTS,0x1000);under=bytearray([0xd3])*16384;under[root]=f['under'];cpu.mem_write(UNDER,bytes(under))
    cpu.mem_write(0x4b3dd0,words([UNDER+x*128 if f['feedback']!=2 else 0 for x in range(128)]))
    put(cpu,0x4b50cc,ACCOUNTS if f['feedback']!=2 and(f['highway']or f['under']in ELIGIBLE)else 0)
    for a in range(16):put(cpu,ACCOUNTS+a*112+100,0 if f['rate']&65535==100 else 100)
    put(cpu,ACCOUNTS+f['account']*112+100,f['rate']&0xffffffff)
    for a,v,n in((0x4b202c,f['rotation'],2),(0x4b3a0c,f['weather'],1),(0x4b301c,f['count'],2),(0x4b677c,f['feedback'],4),(TLS+20,f['seed'],4),(0x4b3674,3000,4),(COUNTS+0x1ee,1,2)):put(cpu,a,v,n)
    cpu.mem_write(0x4c3f00,struct.pack('<4H',0x10,0x20,0x40,0x80))
    cpu.mem_write(STACK-0x400,bytes([fill])*0x400);cpu.mem_write(STACK,words([STOP,(fill*0x101<<16)|f['x'],(fill*0x101<<16)|f['y']]))
    saved=(UC_X86_REG_EBP,UC_X86_REG_EBX,UC_X86_REG_ESI,UC_X86_REG_EDI);canaries=[(0x13572468+i*0x11111111)^(fill*0x1010101)for i in range(4)]
    for r,v in zip(saved,canaries):cpu.reg_write(r,v)
    cpu.reg_write(UC_X86_REG_ESP,STACK);route=None;events=[];draws=[];request=None;crt=feedback=getters=0;seen=set()
    def instruction(m,a,n,data):
        nonlocal route,request,crt,feedback,getters
        sp=m.reg_read(UC_X86_REG_ESP)
        if a in(0x4348fc,0x44a2b1):
            route=1 if a==0x4348fc else 2
            expected=0x42a115 if route==1 else 0x42ac5d
            if u32(m,sp)!=expected:raise RuntimeError('maintenance call-site return')
            x,y=(u32(m,sp+i*4)&65535 for i in(1,2))
            if(x,y)!=(f['x'],f['y'])or(route==2 and(u32(m,sp+12)!=0 or m.reg_read(UC_X86_REG_ECX)!=VIEW)):raise RuntimeError('maintenance request binding')
            request=dict(kind='Center'if route==1 else'Removal',x=x,y=y,return_pc=expected)
            if route==2:request.update(animated=0,view=m.reg_read(UC_X86_REG_ECX))
            events.append([3 if route==1 else 4,x,y]);m.emu_stop();return
        if a==0x42ac67:route=3 if any(e[0]==2 for e in events)else 0;m.emu_stop();return
        if a in(0x477937,0x47f4ab):
            ret=u32(m,sp)
            if a==0x477937:
                if ret!=0x429d39 or m.reg_read(UC_X86_REG_ECX)!=0x4b6a70:raise RuntimeError('maintenance entry view getter')
                getters+=1;value=VIEW
            else:
                if ret!=0x479d1a:raise RuntimeError('maintenance CRT TLS getter')
                value=TLS
            m.reg_write(UC_X86_REG_EAX,value);m.reg_write(UC_X86_REG_ESP,sp+4);m.reg_write(UC_X86_REG_EIP,ret);return
        if a not in allowed:raise RuntimeError(f'maintenance code escape {a:08X}')
        seen.add(a)
        if a in(0x42a0ec,0x42ac36):draws.append(m.reg_read(UC_X86_REG_EAX));events.append([5,m.reg_read(UC_X86_REG_EAX)&65535])
        if a==0x46f668:feedback+=1;events.append([0])
        if a==0x479d15:crt+=1;events.append([1])
        if a==0x435840:
            args=[u32(m,sp+i*4)&65535 for i in(1,2,3)]
            if args!=[f['x'],f['y'],0]or u32(m,sp)!=0x42ac64:raise RuntimeError('underground writer binding')
            events.append([2,*args])
    def written(m,access,a,n,value,data):
        if not any(lo<=a and a+n<=hi for lo,hi in((STACK-0x400,STACK),(0x4b08f8,0x4b08fa),(UNDER+root,UNDER+root+1),(0x4b301c,0x4b301e),(TLS+20,TLS+24),(0x4b677c,0x4b6780))):raise RuntimeError(f'maintenance write escape {a:08X}/{n}')
    cpu.hook_add(UC_HOOK_CODE,instruction);cpu.hook_add(UC_HOOK_MEM_WRITE,written);cpu.emu_start(0x429d26,STOP,count=5000)
    expected_sp=STACK-(0x40 if route==1 else 0x44 if route==2 else 0x34)
    if route is None or cpu.reg_read(UC_X86_REG_EBP)!=STACK-4 or cpu.reg_read(UC_X86_REG_ESP)!=expected_sp or getters!=1:raise RuntimeError('maintenance terminal frame')
    if [u32(cpu,STACK-off)for off in(4,0x2c,0x30,0x34)]!=canaries or u32(cpu,STACK-4-0x1c)!=VIEW:raise RuntimeError('maintenance saved frame/view')
    if any(bytes(cpu.mem_read(a,16384))!=bytes(b)for a,b in((BUILD,build),(FLAGS,flags),(ZONES,zones))):raise RuntimeError('maintenance surface plane changed')
    current=bytes(cpu.mem_read(UNDER,16384));expected=bytearray(under)
    if route==3:expected[root]=0
    if current!=bytes(expected):raise RuntimeError('maintenance underground collateral write')
    if len(draws)!=crt or any(v>32767 for v in draws):raise RuntimeError('maintenance CRT return observation')
    q=request or dict(x=0,y=0)
    packet=struct.pack('<BBHIIHIBB',route,current[root],int.from_bytes(cpu.mem_read(0x4b301c,2),'little'),u32(cpu,TLS+20),u32(cpu,0x4b677c),int.from_bytes(cpu.mem_read(0x4b08f8,2),'little'),u32(cpu,STACK-4-0x20),crt,feedback)
    packet+=struct.pack('<5I',u32(cpu,STACK-4-0x1c),q.get('view',0),q['x'],q['y'],q.get('animated',0))+bytes([len(events)])
    for e in events:packet+=bytes([e[0]])+b''.join(struct.pack('<H',v)for v in e[1:])
    return dict(case=case,hash=fnv(packet),route=route,crt=crt,feedback=feedback,crt_values=draws,request=request,events=events),packet,seen


def validate(rows):
    if len(rows)!=CASES:raise RuntimeError('maintenance corpus incomplete')
    if any(r['feedback']!=1 for r in rows):raise RuntimeError('maintenance feedback admission duplicated/omitted')
    for case in range(336,592):
        tile=case-336;expected=2 if tile==35 else 3 if tile in ELIGIBLE else 0
        if rows[case]['route']!=expected or rows[case]['crt']!=int(tile in ELIGIBLE):raise RuntimeError('underground byte classification sweep')
    for case in range(0,336,24):
        if rows[case]['route']!=1 or rows[case+1]['route']!=0 or rows[case+2]['route']!=0:raise RuntimeError('highway admission coverage')
    for case in range(1048,1560):
        f=fixture(case);q=case-1048;expected=1 if q%2==0 and f['rate']!=100 else 0
        if rows[case]['route']!=expected or rows[case]['crt']!=int(f['rate']!=100):raise RuntimeError('weather equality/adjacent preservation')
    weather_coverage=set()
    for case in list(range(1048,1560))+list(range(1608,2120)):
        f=fixture(case);q=case-(1048 if case<1560 else 1608);r=rows[case]
        if r['route']!=(1 if q%2==0 and f['rate']!=100 else 0)or r['crt']!=int(f['rate']!=100):raise RuntimeError('alternate weather residue boundary')
        if r['crt']:weather_coverage.add((f['weather'],q%2))
    if weather_coverage!={(weather,adjacent)for weather in range(256)for adjacent in range(2)}:raise RuntimeError('weather comparison bypass gap')
    for case in range(2120,CASES):
        f=fixture(case);k=(case-2120)%4;r=rows[case];expected=(2 if f['under']==35 else 3)if k in(0,3)else 0
        if r['route']!=expected or r['crt']!=1:raise RuntimeError('underground modulo/feedback straddle')
        if r['crt_values']!=([32767]if k<2 else[38]):raise RuntimeError('straddling CRT fixture changed')
    for row in rows:
        f=fixture(row['case'])
        if row['route']==1 and not f['highway']:raise RuntimeError('Center outside highway path')
        if row['route']==2 and(f['highway']or f['under']!=35):raise RuntimeError('unanimated removal outside underground35')
        if row['route']==3 and(f['highway']or f['under']not in ELIGIBLE or f['under']==35):raise RuntimeError('invalid underground writer route')
        if f['feedback']==2 and(row['route']or row['crt']):raise RuntimeError('rejected feedback reached later work')
        if f['rate']&65535==100 and(row['route']or row['crt']):raise RuntimeError('full funding reached CRT/body')
        if f['feedback']==64 and f['rate']==0 and(row['route']==0 or row['crt']!=1):raise RuntimeError('zero-result nonzero feedback state skipped')


def run(exe,out):
    exe,out=exe.resolve(),out.resolve();root=Path('work/m1').resolve();targets=[out/'growth-maintenance.json',out/'growth-maintenance.bin',out/'growth_maintenance_expected.h',out/'growth_maintenance_tile_expected.h']
    if not out.is_relative_to(root)or any(not p.resolve().is_relative_to(root)or p.is_symlink()or(p.exists()and p.stat().st_nlink!=1)or p==exe or(p.exists()and p.samefile(exe))for p in targets):raise ValueError('unaliased outputs must stay under work/m1')
    raw=exe.read_bytes()
    if hashlib.sha256(raw).hexdigest()!=HASH:raise ValueError('unsupported executable')
    pe=pefile.PE(data=raw);allowed=context(pe);rows=[];packets=[];seen=set()
    for case in range(CASES):
        f=fixture(case);baseline=None
        for fill in(0,0x5a,0xa5,0xff):
            for repeat in range(2):
                row,packet,visited=execute(pe,case,fill,allowed,f);seen.update(visited)
                if baseline is not None and baseline!=(row,packet):raise RuntimeError('maintenance fill/repeat dependence')
                baseline=row,packet
        rows.append(baseline[0]);packets.append(baseline[1])
        if case%256==255:print('Captured',case+1,'maintenance rows',flush=True)
    validate(rows);out.mkdir(parents=True,exist_ok=True)
    targets[0].write_text(json.dumps(dict(exe_sha256=HASH,scope=__doc__,unique_instructions=len(seen),cases=rows),indent=2)+'\n',encoding='utf-8');targets[1].write_bytes(b''.join(packets))
    targets[2].write_text('// Original00429D26 first maintenance boundary/writer return.\n#pragma once\nstruct GrowthMaintenanceExpected{unsigned hash,route,crt,feedback;};\ninline constexpr GrowthMaintenanceExpected growthMaintenanceExpected[]={'+','.join('{'+','.join(hex(r['hash'])+'u'if k=='hash'else str(r[k])+'u'for k in('hash','route','crt','feedback'))+'}'for r in rows)+'};\n',encoding='utf-8')
    targets[3].write_text('// Native per-tile projection; excludes pass prologue and ISA call trace.\n#pragma once\ninline constexpr unsigned growthMaintenanceTileExpected[]={'+','.join(hex(fnv(packet[:12]+packet[18:20]+packet[24:40]))+'u'for packet in packets)+'};\n',encoding='utf-8')
    print(CASES,'maintenance cases, four fills twice,',len(seen),'instructions')

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--exe',type=Path,required=True);p.add_argument('--out',type=Path,required=True);a=p.parse_args();run(a.exe,a.out)
