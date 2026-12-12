"""Complete original00429D26 returns for traversal and numeric maintenance.

All selected numeric children execute. No Center/removal, RCI, vehicle, metadata
or special-zone callback is substituted. These families have separate composition
gates. Captures distinguish whole-pass return evidence from tile-boundary probes.
"""
import argparse,hashlib,json,struct
from pathlib import Path
import pefile
from unicorn import UC_HOOK_CODE,UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX,UC_X86_REG_EBX,UC_X86_REG_ECX,UC_X86_REG_ESI,UC_X86_REG_EDI,UC_X86_REG_EBP,UC_X86_REG_ESP,UC_X86_REG_EIP
from probe_win32_dispatch import HASH,put,u32,resolve
from probe_win32_terrain import setup,interval,BUILD,FLAGS,ZONES,COUNTS,SECTORS
from probe_win32_census_history import words
from probe_win32_growth_access import fnv
from probe_win32_power import function_instructions

STACK,STOP,TLS,VIEW,UNDER,ACCOUNTS=0x2008000,0x200f000,0x2001000,0x2002000,0x3050000,0x3060000
EXTRA=((4,9),(17,29),(124,127),(127,124),(128,0),(0,128),(255,255),(32767,127))
GATES=((0,0),(1,2499),(1,2500),(1,2501),(65535,0xffffffff),(32767,81917500),(32768,0xffffffff),(65535,0xfffff63c),(65535,0x80000000),(65535,0xfffff63d))
MIXED_START=16*3+len(EXTRA)+1+len(GATES)
FUNDING_START=MIXED_START+16
CASES=FUNDING_START+4

def owner_hash(packet):
    # CRT/feedback call counts remain native diagnostics. The public owner
    # compares their resulting streams, not inferred synthetic draw receipts.
    return fnv(packet[:66106]+packet[66114:])

def fixture(case):
    mixed=case>=16;variant=case%16;starts=[(variant//4,variant%4)]
    if case>=48:starts=[EXTRA[case-48]]if case<56 else[(i//4,i%4)for i in range(16)]if case==56 else[(128,0)]if case<MIXED_START else[((case-MIXED_START)//4,(case-MIXED_START)%4)]if case<FUNDING_START else[(0,0)]
    f=dict(starts=starts,mixed=mixed,rotation=case%4,seed=(0,20057,30091,0xdeadbeef)[case%4],feedback=(64,2,0x8000,0x1234)[case%4],rate=100 if case<32 else 0,
           count=(0,1,65535,32767,32768)[case%5],population=(0,2499,2500,2501,0xffffffff)[case%5])
    if 57<=case<MIXED_START:f['count'],f['population']=GATES[case-57]
    ids=(0,5,0x1d,0x2c,0x49,0x51,0x6a,0xff,0x3f,0x4d,0x6c,0x60)
    b=bytearray(16384);flags=bytearray(16384);z=bytearray(16384);under=bytearray(16384)
    for x in range(128):
        for y in range(128):
            i=x*128+y;k=(x*13+y*7+case)%len(ids)
            b[i]=ids[k]if mixed else(x+y+case)%29;flags[i]=(i*19+case*41)&255;z[i]=((x+y+case)%16)<<4
            if mixed and(x*3+y+case)%7==0:z[i]|=10+(x+y)%6;under[i]=1+(x*7+y)%15
    if case>=FUNDING_START:
        kind=case-FUNDING_START;b=bytearray(16384);z=bytearray(16384);under=bytearray(16384)
        b[0]=(0x1d,0x2c,0x49,0)[kind];z[0]=10 if kind==3 else 0;under[0]=1
        f.update(seed=0,feedback=64,account=(10,13,11,14)[kind])
    f['planes']=bytes(b),bytes(flags),bytes(z),bytes(under);return f

def execute(pe,case,fill,control=None):
    f=fixture(case);b,flags,z,under=f['planes'];m=setup(pe,b,flags,z)
    m.mem_map(UNDER,0x4000);m.mem_write(UNDER,under);m.mem_write(0x4b3dd0,words([UNDER+x*128 for x in range(128)]));m.mem_map(ACCOUNTS,0x1000);put(m,0x4b50cc,ACCOUNTS)
    for account in range(16):put(m,ACCOUNTS+account*112+100,100 if account==12 else f['rate'])
    if MIXED_START<=case<FUNDING_START:
        for account,rates in((10,(0,100,37,80)),(11,(100,0,80,37)),(13,(37,80,0,100)),(14,(80,37,100,0))):put(m,ACCOUNTS+account*112+100,rates[(case-MIXED_START)%4])
    if case>=FUNDING_START:
        for account in range(16):put(m,ACCOUNTS+account*112+100,0 if account==f['account']else 100)
    if control=='road_rate_for_all':
        for account in(11,13,14):put(m,ACCOUNTS+account*112+100,u32(m,ACCOUNTS+10*112+100))
    if control=='wrong_isolated_account':put(m,ACCOUNTS+f['account']*112+100,100)
    for a,v,n in((TLS+20,f['seed'],4),(0x4b677c,f['feedback'],4),(0x4b202c,f['rotation'],2),(0x4b3674,f['population'],4),(COUNTS+0x1ee,f['count'],2),(0x4b301c,0,2),(0x4ce6f4,VIEW,4),(0x4b3a0c,255,1)):
        put(m,a,v,n)
    m.mem_write(0x4c3f00,struct.pack('<4H',0x10,0x20,0x40,0x80));m.mem_write(0x4b3948,struct.pack('<4i',11,22,33,44))
    allowed=interval(pe,0x429d26,0x42aca4)|interval(pe,0x435488,0x4356c8)|interval(pe,0x435840,0x4358da)
    allowed|=function_instructions(pe,0x479d15)|function_instructions(pe,0x46f668)|function_instructions(pe,0x477937)
    thunks={0x402725:0x477937,0x402bb7:0x46f668,0x40175d:0x435488,0x401edd:0x435840}
    if any(resolve(pe,a)!=v for a,v in thunks.items()):raise RuntimeError('scan thunk binding')
    allowed|=set(thunks);visits=[];contexts=[];seen=set();draws=[0,0];boundaries=0;getters=0;footers=[];writers=[];families=[0]*5
    def code(cpu,a,n,data):
        nonlocal boundaries,getters
        sp=cpu.reg_read(UC_X86_REG_ESP)
        if a==0x47f4ab:
            if u32(cpu,sp)!=0x479d1a:raise RuntimeError('scan TLS getter caller')
            cpu.reg_write(UC_X86_REG_EAX,TLS);cpu.reg_write(UC_X86_REG_ESP,sp+4);cpu.reg_write(UC_X86_REG_EIP,u32(cpu,sp));return
        if a not in allowed:raise RuntimeError(f'scan instruction escape {a:08X}')
        seen.add(a)
        if a==0x477937:
            if u32(cpu,sp)!=0x429d39 or cpu.reg_read(UC_X86_REG_ECX)!=0x4b6a70:raise RuntimeError('scan view getter binding')
            getters+=1
        if a==0x429d79:contexts.append((int.from_bytes(cpu.mem_read(0x4b08f8,2),'little'),u32(cpu,STACK-0x24),u32(cpu,STACK-0x20)))
        if a==0x429dee:
            x,y=cpu.reg_read(UC_X86_REG_EBX)&65535,cpu.reg_read(UC_X86_REG_ESI)&65535
            if x>=128 or y>=128:raise RuntimeError('scan reached unsafe coordinate')
            i=x*128+y;surface=cpu.reg_read(UC_X86_REG_EDI)&65535;zone=cpu.reg_read(UC_X86_REG_EAX)&255
            if surface!=cpu.mem_read(BUILD+i,1)[0]or zone!=cpu.mem_read(ZONES+i,1)[0]or int.from_bytes(cpu.mem_read(STACK-12,2),'little')!=(zone&15):raise RuntimeError('native branch input/plane disagreement')
            visits.append((x,y,surface,zone))
        if a==0x42ac67:boundaries+=1
        if a==0x479d15:draws[0]+=1
        if a==0x46f668:draws[1]+=1
        if a==0x42aca3 and control=='clobbered_save':cpu.reg_write(UC_X86_REG_EBX,cpu.reg_read(UC_X86_REG_EBX)^1)
        if a in(0x42a143,0x42a135,0x429f50,0x42a0cd,0x42ac1b):families[(0x42a143,0x42a135,0x429f50,0x42a0cd,0x42ac1b).index(a)]+=1
        if a in(0x435488,0x435840):writers.append((int(a==0x435840),*(u32(cpu,sp+i)&65535 for i in(4,8,12)),u32(cpu,sp)))
    spans=((STACK-0x2000,STACK),(BUILD,BUILD+16384),(FLAGS,FLAGS+16384),(COUNTS,COUNTS+512),(SECTORS,SECTORS+32),(UNDER,UNDER+16384),(TLS+20,TLS+24),(0x4b677c,0x4b6780),(0x4b08f8,0x4b08fa),(0x4b301c,0x4b301e),(0x4b394c,0x4b3950))
    def written(cpu,access,a,n,value,data):
        if not any(lo<=a and a+n<=hi for lo,hi in spans):raise RuntimeError(f'scan unexpected write {a:08X}/{n}')
        if a==0x4b394c:
            if cpu.reg_read(UC_X86_REG_EIP)!=0x42ac98 or n!=4 or value&0xffffffff!=0xfffffc18 or boundaries!=len(visits):raise RuntimeError('scan footer store/order')
            footers.append((len(contexts),len(visits)))
    m.hook_add(UC_HOOK_CODE,code);m.hook_add(UC_HOOK_MEM_WRITE,written)
    saved=(UC_X86_REG_EBP,UC_X86_REG_EBX,UC_X86_REG_ESI,UC_X86_REG_EDI);canaries=[(0x13572468+i*0x11111111)^(fill*0x1010101)for i in range(4)]
    for sx,sy in f['starts']:
        m.mem_write(STACK-0x2000,bytes([fill])*0x2000);m.mem_write(STACK,words([STOP,(fill*0x101<<16)|sx,(fill*0x101<<16)|sy]));m.reg_write(UC_X86_REG_ESP,STACK)
        for r,v in zip(saved,canaries):m.reg_write(r,v)
        m.emu_start(0x429d26,STOP,count=2000000)
        if m.reg_read(UC_X86_REG_EIP)!=STOP or m.reg_read(UC_X86_REG_ESP)!=STACK+4 or any(m.reg_read(r)!=v for r,v in zip(saved,canaries)):raise RuntimeError('scan cdecl return/callee-saved registers')
        if bytes(m.mem_read(0x4b3948,16))!=struct.pack('<4i',11,-1000,33,44):raise RuntimeError('scan footer dirty owner')
        if len(footers)!=f['starts'].index((sx,sy))+1 or footers[-1]!=(len(contexts),len(visits)):raise RuntimeError('scan footer multiplicity')
    expected=[(x,y)for sx,sy in f['starts']for x in range(sx,128,4)for y in range(sy,128,4)]
    if [(x,y)for x,y,_,_ in visits]!=expected or boundaries!=len(visits)or getters!=len(f['starts'])or len(contexts)!=getters:raise RuntimeError('scan traversal/prologue coverage')
    count=f['count']if f['count']<32768 else f['count']-65536
    if any(c!=((0x10,0x20,0x40,0x80)[f['rotation']],int(((count*2500)&0xffffffff)<f['population']),VIEW)for c in contexts):raise RuntimeError('scan captured prologue fields')
    if bytes(m.mem_read(ZONES,16384))!=z:raise RuntimeError('scan zones changed')
    changed=sum(surface!=b[x*128+y]for x,y,surface,_ in visits)
    if case==56 and changed!=32:raise RuntimeError('sequential scan must observe32 earlier-pass tile changes')
    if case>=FUNDING_START and families[(0,1,2,4)[case-FUNDING_START]]!=1:raise RuntimeError('isolated numeric funding path not reached')
    packet=b''.join(bytes(m.mem_read(a,n))for a,n in((BUILD,16384),(FLAGS,16384),(ZONES,16384),(UNDER,16384),(COUNTS,512),(SECTORS,32),(0x4b301c,2),(0x4b3948,16),(TLS+20,4),(0x4b677c,4)))
    packet+=struct.pack('<3I',*draws,len(contexts))+b''.join(struct.pack('<HII',*c)for c in contexts)+struct.pack('<I',len(visits))+b''.join(struct.pack('<HHBB',*v)for v in visits)
    return dict(case=case,starts=f['starts'],hash=fnv(packet),visits=len(visits),changed_inputs=changed,crt=draws[0],feedback=draws[1],contexts=contexts,families=families,writers=writers,footers=footers),packet,seen

def run(exe,out):
    exe,out=exe.resolve(),out.resolve();root=Path('work/m1').resolve();targets=[out/'growth-scan.json',out/'growth-scan.bin',out/'growth_scan_expected.h']
    if not out.is_relative_to(root)or any(not p.resolve().is_relative_to(root)or p.is_symlink()or(p.exists()and p.stat().st_nlink!=1)or p==exe or(p.exists()and p.samefile(exe))for p in targets):raise ValueError('unaliased outputs must stay under work/m1')
    raw=exe.read_bytes()
    if hashlib.sha256(raw).hexdigest()!=HASH:raise ValueError('unsupported executable')
    pe=pefile.PE(data=raw);rows=[];packets=[];seen=set()
    for case in range(CASES):
        baseline=None
        for fill in(0,0xa5):
            r,b,s=execute(pe,case,fill);seen.update(s)
            if baseline is not None and baseline!=(r,b):raise RuntimeError(f'scan fill dependence {case}')
            baseline=r,b
        rows.append(r);packets.append(b)
        if case%16==15:print('Captured',case+1,'complete growth scans',flush=True)
    if any(not sum(r['families'][i]for r in rows)for i in range(5))or any(not sum(w[0]==kind for r in rows for w in r['writers'])for kind in(0,1)):raise RuntimeError('scan numeric family/writer coverage')
    differences=0
    for case in range(MIXED_START,FUNDING_START):
        _,wrong,_=execute(pe,case,0,'road_rate_for_all');differences+=wrong!=packets[case]
    if not differences:raise RuntimeError('mixed funding cannot distinguish wrong account reuse')
    isolated=[]
    for case in range(FUNDING_START,CASES):
        _,wrong,_=execute(pe,case,0,'wrong_isolated_account');isolated.append(wrong!=packets[case])
    if not all(isolated):raise RuntimeError('isolated funding branch does not discriminate its account')
    wrong_zero_extension=wrong_max_only=0
    for r in rows:
        f=fixture(r['case'])
        for _,gate,_ in r['contexts']:
            wrong_zero_extension+=gate!=int(f['count']*2500<f['population'])
            wrong_max_only+=gate!=int(f['population']==0xffffffff)
    if not wrong_zero_extension or not wrong_max_only:raise RuntimeError('F7 witnesses cannot distinguish wrong signedness/threshold')
    try:execute(pe,0,0,'clobbered_save')
    except RuntimeError as error:
        if str(error)!='scan cdecl return/callee-saved registers':raise
    else:raise RuntimeError('corrupted callee-save negative control accepted')
    controls=dict(wrong_account_profiles=differences,isolated_account_differences=isolated,wrong_zero_extension=wrong_zero_extension,wrong_max_only=wrong_max_only,clobbered_save_rejected=True)
    out.mkdir(parents=True,exist_ok=True);targets[0].write_text(json.dumps(dict(exe_sha256=HASH,scope=__doc__,unique_instructions=len(seen),controls=controls,cases=rows),indent=2)+'\n',encoding='utf-8');targets[1].write_bytes(b''.join(packets))
    targets[2].write_text('// Original complete growth scan owner projection; probe_win32_growth_scan.py.\n#pragma once\ninline constexpr unsigned growthScanExpected[]={'+','.join(f'0x{owner_hash(b):08x}u'for b in packets)+'};\n',encoding='utf-8')
    print(f'{CASES} scan profiles, two fills, {len(seen)} instructions; controls {controls}',flush=True)

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--exe',type=Path,required=True);p.add_argument('--out',type=Path,required=True);a=p.parse_args();run(a.exe,a.out)
