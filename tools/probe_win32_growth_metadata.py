"""Actual00429D26 zone0 FB..FE metadata refresh, with actual Feedback128."""
import argparse,hashlib,json,struct
from pathlib import Path
import pefile
from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE,UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX,UC_X86_REG_EBX,UC_X86_REG_ESI,UC_X86_REG_EDI,UC_X86_REG_EBP,UC_X86_REG_ESP,UC_X86_REG_EIP
from probe_win32_dispatch import HASH,put,u32,resolve
from probe_win32_growth_access import fnv

STACK,STOP,VIEW=0x2008000,0x200f000,0x2002000
BUILD,FLAGS,ZONES,TEXT,MIC,VALUE,CRIME,POLLUTION,COUNTS=(0x3000000+i*0x10000 for i in range(9))
CASES=2896
COORDS=((0,0),(1,1),(2,3),(17,29),(126,127),(127,126),(64,65),(63,62))

def fixture(profile):
    q=profile//4;f=dict(x=COORDS[q%8][0],y=COORDS[q%8][1],building=0xfb+q%4,zone=0x80,marker=51+profile*37%150,record_kind=0xfb+(profile//7)%4,
        bits=(0,0x10,0x40,0x50)[profile%4]|(0xaf if q%2 else 4),seed=(1,64,0x8000,0xffff)[profile%4],
        v=q//64%8*32+(profile*13&31),c=q//8%8*32+((profile*7+11)&31),p=q%8*32+((profile*19+3)&31))
    if 2048<=profile<2304:f['record_kind']=profile-2048
    elif 2304<=profile<2560:f['marker']=profile-2304
    elif 2560<=profile<2624:f['zone']=(profile-2560)//4*16
    elif 2624<=profile<2880:f.update(bits=profile-2624,v=255,c=31,p=0)
    elif profile>=2880:f.update(x=127,y=126,building=0xfe,record_kind=0xfb,marker=51 if profile%8<4 else 200,bits=(0,0x10,0x40,0x50)[profile%4]|0xaf,v=255,c=31,p=0)
    build=bytearray(16384);flags=bytearray((i*19+profile*41)&255 for i in range(16384));zones=bytearray(16384);text=bytearray((i*7+profile)%51 for i in range(16384))
    micro=bytearray((i*29+profile*17)&255 for i in range(1200));value=bytearray((i*31+profile*3)&255 for i in range(4096));crime=bytearray((i*17+profile*7)&255 for i in range(4096));pollution=bytearray((i*43+profile*13)&255 for i in range(4096))
    index=f['x']*128+f['y'];coarse=f['x']//2*64+f['y']//2;build[index]=f['building'];flags[index]=f['bits'];zones[index]=f['zone'];text[index]=f['marker']
    value[coarse],crime[coarse],pollution[coarse]=f['v'],f['c'],f['p']
    if 51<=f['marker']<=200:
        micro[(f['marker']-51)*8]=f['record_kind']
        if profile>=2880:micro[(f['marker']-51)*8+1]=(4,9,9,12)[profile%4]
    f.update(build=bytes(build),flags=bytes(flags),zones=bytes(zones),text=bytes(text),micro=bytes(micro),value=bytes(value),crime=bytes(crime),pollution=bytes(pollution));return f

def execute(pe,profile,fill):
    f=fixture(profile);cpu=Uc(UC_ARCH_X86,UC_MODE_32);cpu.mem_map(0x400000,0x200000);cpu.mem_write(0x400000,pe.get_memory_mapped_image());cpu.mem_map(0x2000000,0x10000)
    for base,key in ((BUILD,'build'),(FLAGS,'flags'),(ZONES,'zones'),(TEXT,'text'),(MIC,'micro'),(VALUE,'value'),(CRIME,'crime'),(POLLUTION,'pollution')):cpu.mem_map(base,0x10000);cpu.mem_write(base,f[key])
    cpu.mem_map(COUNTS,0x1000);put(cpu,0x4b30c8,COUNTS);put(cpu,0x4b3fec,MIC);put(cpu,0x4b677c,f['seed']);put(cpu,0x4b202c,profile%4,2)
    for table,base,width,rows in ((0x4b50f0,BUILD,128,128),(0x4b3710,FLAGS,128,128),(0x4b2df0,ZONES,128,128),(0x4b3200,TEXT,128,128),(0x4b3ca8,VALUE,64,64),(0x4b30d8,CRIME,64,64),(0x4b3428,POLLUTION,64,64)):
        for i in range(rows):put(cpu,table+i*4,base+i*width)
    cpu.mem_write(STACK-0x2000,bytes([fill])*0x2000)
    for i,v in enumerate((STOP,f['x'],f['y'])):put(cpu,STACK+i*4,v if i==0 else ((fill*0x101)<<16)|v)
    saved=(UC_X86_REG_EBP,UC_X86_REG_EBX,UC_X86_REG_ESI,UC_X86_REG_EDI);canaries=[(0x13572468+i*0x12121212)^(fill*0x1010101) for i in range(4)]
    for r,v in zip(saved,canaries):cpu.reg_write(r,v)
    cpu.reg_write(UC_X86_REG_ESP,STACK);seen=set();draws=0;writes=[]
    def instruction(m,a,n,data):
        nonlocal draws
        if a==0x42ac67:m.emu_stop();return
        if a==0x477937:
            sp=m.reg_read(UC_X86_REG_ESP);m.reg_write(UC_X86_REG_EAX,VIEW);m.reg_write(UC_X86_REG_ESP,sp+4);m.reg_write(UC_X86_REG_EIP,u32(m,sp));return
        if 0x401000<=a<0x403000:
            if resolve(pe,a)not in (0x477937,0x46f668):raise RuntimeError('metadata thunk binding')
        elif not(0x429d26<=a<0x42ac67 or 0x46f668<=a<0x46f6a0):raise RuntimeError(f'metadata code escape {a:08X}')
        seen.add(a)
        if a==0x46f668:draws+=1
    def written(m,access,a,n,value,data):
        if MIC<=a<MIC+1200:
            if n!=1 or a!=MIC+(f['marker']-51)*8+1:raise RuntimeError('metadata record write binding')
            writes.append((a-MIC,n,value&255))
        elif not any(lo<=a and a+n<=hi for lo,hi in ((STACK-0x2000,STACK),(0x4b08f8,0x4b08fa),(0x4b677c,0x4b6780))):raise RuntimeError(f'metadata write escape {a:08X}/{n}')
    cpu.hook_add(UC_HOOK_CODE,instruction);cpu.hook_add(UC_HOOK_MEM_WRITE,written);cpu.emu_start(0x429d26,STOP,count=3000)
    if cpu.reg_read(UC_X86_REG_EIP)!=0x42ac67 or cpu.reg_read(UC_X86_REG_ESP)!=STACK-0x34 or cpu.reg_read(UC_X86_REG_EBP)!=STACK-4:raise RuntimeError('metadata parent frame')
    for v,offset in zip(canaries,(4,0x2c,0x30,0x34)):
        if u32(cpu,STACK-offset)!=v:raise RuntimeError('metadata saved parent canary')
    for base,key in ((BUILD,'build'),(FLAGS,'flags'),(ZONES,'zones'),(TEXT,'text'),(VALUE,'value'),(CRIME,'crime'),(POLLUTION,'pollution')):
        if bytes(cpu.mem_read(base,len(f[key])))!=f[key]:raise RuntimeError('metadata read-only owner changed')
    packet=bytes(cpu.mem_read(MIC,1200))+bytes(cpu.mem_read(0x4b677c,2))
    return dict(profile=profile,hash=fnv(packet),draws=draws,writes=writes),packet,seen

def run(exe,out):
    exe,out=exe.resolve(),out.resolve();root=Path('work/m1').resolve();targets=[out/'growth-metadata.json',out/'growth-metadata.bin',out/'growth_metadata_expected.h']
    if not out.is_relative_to(root)or any(not p.resolve().is_relative_to(root)or p.is_symlink()or(p.exists()and p.stat().st_nlink!=1)or p==exe or(p.exists()and p.samefile(exe))for p in targets):raise ValueError('unaliased outputs must stay under work/m1')
    raw=exe.read_bytes()
    if hashlib.sha256(raw).hexdigest()!=HASH:raise ValueError('unsupported executable')
    pe=pefile.PE(data=raw);rows=[];packets=[];seen=set()
    for profile in range(CASES):
        baseline=None
        for fill in (0,0x5a,0xa5,0xff):
            row,packet,visited=execute(pe,profile,fill);seen.update(visited)
            if baseline is not None and baseline!=(row,packet):raise RuntimeError(f'metadata fill dependence {profile}')
            baseline=row,packet
        rows.append(row);packets.append(packet)
        if profile%256==255:print('Captured',profile+1,'growth metadata profiles',flush=True)
    for r,packet in zip(rows,packets):
        f=fixture(r['profile']);eligible=f['zone']==0x80 and 51<=f['marker']<=200 and 0xfb<=f['record_kind']<=0xfe
        if r['draws']!=1 or len(r['writes'])!=int(eligible):raise RuntimeError('metadata eligibility/write witness')
        if r['profile']>=2880 and packet[:1200]!=f['micro']:raise RuntimeError('metadata same-value store fixture')
    out.mkdir(parents=True,exist_ok=True);targets[0].write_text(json.dumps(dict(exe_sha256=HASH,scope=__doc__,cases=rows,unique_instructions=len(seen)),indent=2)+'\n',encoding='utf-8');targets[1].write_bytes(b''.join(packets))
    h='// Actual00429D26 FB..FE metadata; probe_win32_growth_metadata.py.\n#pragma once\ninline constexpr unsigned growthMetadataExpected[]={\n'
    h+='\n'.join(hex(r['hash'])+'u,' for r in rows)+'\n};\n';targets[2].write_text(h,encoding='utf-8');print(f'{CASES} profiles, four fills, {len(seen)} instructions')

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--exe',type=Path,required=True);p.add_argument('--out',type=Path,required=True);a=p.parse_args();run(a.exe,a.out)
