"""Actual004546C0 bridge segment query, without helper substitutions or tables."""
import argparse,hashlib,json,struct
from pathlib import Path
import capstone,pefile
from unicorn import Uc,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE,UC_HOOK_MEM_READ,UC_HOOK_MEM_WRITE,UC_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX,UC_X86_REG_EBX,UC_X86_REG_ESI,UC_X86_REG_EDI,UC_X86_REG_EBP,UC_X86_REG_ESP,UC_X86_REG_EIP
from probe_win32_dispatch import HASH,put

STACK,STOP=0x2008000,0x200f000
BUILD,FLAGS,ZONES=0x3000000,0x3010000,0x3020000
CASES=3520

def fixture(profile):
    x,y=17,29;b=[0x61]*4;f=[0]*4;z=0xf0
    if profile<2048:
        b[0]=profile//8;mode=profile%8
        if mode==0:z=0
        elif mode==1:z=0xef;f=[255]*4
        elif mode==2:z=0xf1
        elif mode==3:z=0xff;f[0]=4
        elif mode==4:b[1]=0x4b
        elif mode==5:f[1]=4
        elif mode==6:f[2]=4
        else:b[3]=0x49
    elif profile<2304:b[3]=0x49;f[3]=profile-2048
    elif profile<2560:z=profile-2304;b[0]=0x6a;f[3]=2 if profile%2 else 0
    elif profile<3328:b[1+(profile-2560)//256]=(profile-2560)%256
    elif profile<3392:
        q=(profile-3328)//8;mode=profile%8
        x,y=((0,0),(126,126),(126,127),(127,126),(127,127),(-1,29),(17,128),(32767,-32768))[q]
        if mode<3:b[0]=(0x4b,0x49,0x61)[mode];f[0]=4
        elif mode<7:z=0;b[0]=(0x6b,0x69,0x49,0x50)[mode-3];f[3]=2
        elif x<127:b[0]=0x6a;b[1]=0x4c
        else:b[0]=0x4d
    else:
        q=profile-3392;corner=q//32
        b=[0x49+(q%2)]*4;b[corner]=(0x4b,0x4c,0x49,0x4a,0,0xff,0x61,0x6b)[q%8]
        f[corner]=4 if q&8 else 0
        if corner<3 and q&16:b[corner+1]=0x4b;f[corner+1]=4
    return x,y,b,f,z

def execute(pe,profile,fill,allowed):
    x,y,b,f,z=fixture(profile);cpu=Uc(UC_ARCH_X86,UC_MODE_32)
    cpu.mem_map(0x400000,0x200000);cpu.mem_write(0x400000,pe.get_memory_mapped_image());cpu.mem_map(0x2000000,0x10000)
    planes=((0x4b50f0,BUILD),(0x4b3710,FLAGS),(0x4b2df0,ZONES))
    for table,base in planes:
        cpu.mem_map(base,0x10000)
        for i in range(128):put(cpu,table+i*4,base+i*256)
    for i,(dx,dy) in enumerate(((0,0),(1,0),(1,1),(0,1))):
        if 0<=x+dx<128 and 0<=y+dy<128:
            put(cpu,BUILD+(x+dx)*256+y+dy,b[i],1);put(cpu,FLAGS+(x+dx)*256+y+dy,f[i],1)
    if 0<=x<128 and 0<=y<128:put(cpu,ZONES+x*256+y,z,1)
    cpu.mem_write(STACK-0x2000,bytes([fill])*0x2000)
    for i,v in enumerate((STOP,x,y)):put(cpu,STACK+i*4,v if i==0 else (fill*0x101<<16)|(v&65535))
    saved=(UC_X86_REG_EBP,UC_X86_REG_EBX,UC_X86_REG_ESI,UC_X86_REG_EDI);canaries=[(0x13572468+i*0x12121212)^(fill*0x1010101) for i in range(4)]
    for r,v in zip(saved,canaries):cpu.reg_write(r,v)
    cpu.reg_write(UC_X86_REG_EAX,fill*0x1010101);cpu.reg_write(UC_X86_REG_ESP,STACK);seen=set();reads=[]
    def instruction(m,a,n,d):
        if a not in allowed:raise RuntimeError(f'bridge query instruction escape {a:08X}')
        seen.add(a)
    def access(m,kind,a,n,value,d):
        if STACK-0x2000<=a and a+n<=(STACK if kind==UC_MEM_WRITE else STACK+12):return
        if kind==UC_MEM_WRITE:raise RuntimeError(f'bridge query non-stack write {a:08X}')
        for table,base in planes:
            if table<=a and a+n<=table+512:return
            if base<=a and a+n<=base+0x10000 and (a-base)%256+n<=128 and (a-base)//256<128:
                reads.append((base,a-base,n));return
        raise RuntimeError(f'bridge query unsafe read {a:08X}/{n}')
    cpu.hook_add(UC_HOOK_CODE,instruction);cpu.hook_add(UC_HOOK_MEM_READ,access);cpu.hook_add(UC_HOOK_MEM_WRITE,access)
    cpu.emu_start(0x4546c0,STOP,count=1000)
    if cpu.reg_read(UC_X86_REG_EIP)!=STOP or cpu.reg_read(UC_X86_REG_ESP)!=STACK+4:raise RuntimeError('bridge query return frame')
    if any(cpu.reg_read(r)!=v for r,v in zip(saved,canaries)):raise RuntimeError('bridge query saved registers')
    return dict(profile=profile,result=struct.unpack('<h',struct.pack('<H',cpu.reg_read(UC_X86_REG_EAX)&65535))[0],reads=reads),seen

def run(exe,out):
    exe,out=exe.resolve(),out.resolve();root=Path('work/m1').resolve();targets=[out/'bridge-segment.json',out/'bridge_segment_expected.h']
    if not out.is_relative_to(root)or any(not p.resolve().is_relative_to(root)or p.is_symlink()or(p.exists()and p.stat().st_nlink!=1)or p==exe or(p.exists()and p.samefile(exe))for p in targets):raise ValueError('unaliased outputs must stay under work/m1')
    raw=exe.read_bytes()
    if hashlib.sha256(raw).hexdigest()!=HASH:raise ValueError('unsupported executable')
    pe=pefile.PE(data=raw);allowed=set()
    for ins in capstone.Cs(capstone.CS_ARCH_X86,capstone.CS_MODE_32).disasm(pe.get_data(0x546c0,4096),0x4546c0):
        allowed.add(ins.address)
        if ins.mnemonic=='ret':break
    else:raise ValueError('no bounded native return')
    rows=[];seen=set()
    for profile in range(CASES):
        baseline=None
        for fill in (0,0x5a,0xa5,0xff):
            row,visited=execute(pe,profile,fill,allowed);seen.update(visited)
            if baseline is not None and baseline!=row:raise RuntimeError('bridge query fill dependence')
            baseline=row
        rows.append(row)
        if profile%512==511:print('Captured',profile+1,'bridge segment profiles',flush=True)
    out.mkdir(parents=True,exist_ok=True);targets[0].write_text(json.dumps(dict(exe_sha256=HASH,scope=__doc__,cases=rows,unique_instructions=len(seen)),indent=2)+'\n',encoding='utf-8')
    targets[1].write_text('// Actual004546C0 AX; probe_win32_bridge_segment.py.\n#pragma once\ninline constexpr short bridgeSegmentExpected[]={\n'+','.join(str(r['result'])for r in rows)+'\n};\n',encoding='utf-8');print(f'{CASES} profiles, four fills, {len(seen)} instructions')

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--exe',type=Path,required=True);p.add_argument('--out',type=Path,required=True);a=p.parse_args();run(a.exe,a.out)
