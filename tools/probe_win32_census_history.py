"""Original census-total block, complete traffic decay and graph-history update.

No calls or computations substituted. Census scope stops before demand math:
FP scratch for the following demand calculation is not an exported output.
"""
import argparse
import hashlib
import json
from pathlib import Path
import struct

import pefile
from unicorn import Uc,UcError,UC_ARCH_X86,UC_MODE_32,UC_HOOK_CODE,UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EBP,UC_X86_REG_EIP,UC_X86_REG_ESP,UC_X86_REG_FPCW
from probe_win32_dispatch import HASH,put

STOP,STACK=0x200f000,0x2008000
SCAN,SECTORS,GRAPHS,MAXIMA,COUNTS,ACCOUNTS=0x3000000,0x3010000,0x3020000,0x3030000,0x3040000,0x3050000

def words(values):return b''.join(struct.pack('<I',v&0xffffffff) for v in values)
def fnv(data):
    h=2166136261
    for b in data:h=((h^b)*16777619)&0xffffffff
    return f'{h:08X}'

def machine(pe):
    cpu=Uc(UC_ARCH_X86,UC_MODE_32);cpu.mem_map(0x400000,0x200000)
    cpu.mem_write(0x400000,pe.get_memory_mapped_image());cpu.mem_map(0x2000000,0x10000)
    return cpu

def census_fixture(v):
    scan=[0xdeadbeef,0,0,0,0,0,0,0];population=accumulator=0
    if v in (1,2):scan=[999,1,2,3,4,5,6,7];population=123 if v==1 else 1000;accumulator=456
    elif 3<=v<=9:scan[v-2]=10000;population=77;accumulator=0xfffffff0
    elif v==10:scan=[0xffffffff]*8;population=4000000000;accumulator=0xffffffff
    elif v==11:scan=[0,0x80000000,0x80000000,0,0,0,0,0];population=0x80000000
    elif v==12:scan=[0,0x1999999a,0,0,0,0,0,0];population=3;accumulator=0xfffffffd
    elif v==13:scan=[(i*0x1234567+0x456)&0xffffffff for i in range(8)];population=0xdeadbeef;accumulator=0xabcdef01
    return scan,population,accumulator

def census(pe,v,passes=1):
    scan,population,accumulator=census_fixture(v);cpu=machine(pe)
    cpu.mem_map(SCAN,0x1000);cpu.mem_map(SECTORS,0x1000)
    cpu.mem_write(SCAN,words(scan));cpu.mem_write(SECTORS,words([0xdeadbeef]*3))
    put(cpu,0x4b3028,SCAN);put(cpu,0x4b3530,SECTORS)
    for a,value in [(0x4b3674,population),(0x4b31f0,accumulator),(0x4b3da8,0xdeadbeef),(0x4b30cc,0xdeadbeef)]:put(cpu,a,value)
    cpu.reg_write(UC_X86_REG_FPCW,0x027f)
    instructions=0
    def instruction(m,a,n,d):
        nonlocal instructions
        instructions+=1
        if not 0x45896e<=a<0x458a3b:raise RuntimeError(f'census escaped {a:08X}')
    def written(m,access,a,n,value,d):
        if not ((STACK-0x200<=a and a+n<=STACK+0x100) or (SECTORS<=a and a+n<=SECTORS+12) or
                (a in (SCAN,0x4b3674,0x4b31f0,0x4b3da8,0x4b30cc) and n==4)):
            raise RuntimeError(f'census write {a:08X}/{n}')
    cpu.hook_add(UC_HOOK_CODE,instruction);cpu.hook_add(UC_HOOK_MEM_WRITE,written)
    for _ in range(passes):
        cpu.reg_write(UC_X86_REG_EBP,STACK);cpu.reg_write(UC_X86_REG_ESP,STACK-0x44)
        cpu.emu_start(0x45896e,0x458a3b,count=10000)
        if cpu.reg_read(UC_X86_REG_EIP)!=0x458a3b or cpu.reg_read(UC_X86_REG_ESP)!=STACK-0x44:raise RuntimeError('census bounds')
    output=bytes(cpu.mem_read(SCAN,32))+b''.join(bytes(cpu.mem_read(a,4)) for a in (0x4b3674,0x4b31f0,0x4b3da8,0x4b30cc))+bytes(cpu.mem_read(SECTORS,12))
    return {'case':v,'passes':passes,'input_sha256':hashlib.sha256(words(scan+[population,accumulator])).hexdigest(),
            'output_fnv1a':fnv(output),'output_words':list(struct.unpack('<15I',output)),'instructions':instructions},output

def history_fixture(v):
    graph=[(i*10000+j*73+v*11)*(1 if j%2 else -1) for i in range(16) for j in range(52)]
    maxima=[i*1000-500 for i in range(16)]
    scan=[100,1,2,3,4,5,6,5];sectors=[10,20,30];counts=[0]*256;amounts=[1,2,3]
    # Ordered scalar inputs: traffic,pollution,value,crime,regional supplement,
    # power metric,water metric,demographic B/A,regional B/A,regional control,
    # active word,month word,elapsed-year word.
    values=[12345,400,500,600,17,13,74,60,80,234567,123456,3,12,1,34]
    if v==1:values[-2:]=[0,35]
    elif v==2:values[-2:]=[6,35]
    elif v==3:values[-2:]=[0,34]
    elif v==4:values[-2:]=[0,-5]
    elif v==5:values[-2:]=[6,0]
    elif v==6:values[-2:]=[0,0]
    elif v==7:values[12]=0xffff
    elif v==8:values[12]=0xfff8;values[1]=0xffffffff
    elif v==9:values[12]=0xfffc
    elif v==10:amounts=[-1,0,0]
    elif v==11:scan[0]=0xffffffff;scan[7]=0
    elif v==12:values[5:9]=[0xffffffff,200,0xffffffff,0xffffffff];values[11]=0xffff
    elif v==13:
        for i in (0xfb,0xfc,0xfd,0xfe):counts[i]=32767
        values[4]=0xf0000000
    elif v==14:
        for i in (0xfb,0xfc,0xfd,0xfe):counts[i]=-32768
    elif v in (15,16):counts[0xfb]=2240 if v==15 else 2256
    elif v==17:maxima=[-0x80000000]*16;values[0:4]=[0xffffffff]*4
    elif v==18:values[11]=0x8000
    elif v==19:graph=[((i*0x1234567+0x80000000)&0xffffffff) for i in range(832)]
    elif v==20:values[4]=0xffffffed
    elif v==21:amounts=[0x7fffffff,0,0];values[0]=0xffffffff
    elif v==22:values[12]=0x8000;values[1:4]=[0xffffffff]*3
    elif v==23:amounts=[0x7fffffff,0x7fffffff,2];values[0]=0xffffffff
    elif v==24:values[9:11]=[100,7654321]
    elif v==25:
        maxima[4:8]=[-0x80000000]*4;amounts=[0,0,0];values[0:4]=[0xffffffff]*4;values[12]=0
    return graph,maxima,scan,sectors,counts,amounts,values

def history(pe,v):
    graph,maxima,scan,sectors,counts,amounts,values=history_fixture(v);cpu=machine(pe)
    for base,size,data in [(SCAN,0x1000,words(scan)),(SECTORS,0x1000,words(sectors)),
            (GRAPHS,0x1000,words(graph)),(MAXIMA,0x1000,words(maxima)),
            (COUNTS,0x1000,struct.pack('<256h',*counts)),(ACCOUNTS,0x1000,b'')]:
        cpu.mem_map(base,size)
        if data:cpu.mem_write(base,data)
    for row in range(16):put(cpu,0x4b5070+row*4,GRAPHS+row*208)
    for a,value in [(0x4b3028,SCAN),(0x4b3530,SECTORS),(0x4b30c8,COUNTS),(0x4b50cc,ACCOUNTS),(0x4b52f0,MAXIMA)]:put(cpu,a,value)
    for offset,value in zip((0x4c0,0x530,0x5a0),amounts):put(cpu,ACCOUNTS+offset,value)
    addresses=[0x4b52f4,0x4b5510,0x4b3040,0x4b4054,0x4b20c4,0x4b3650,0x4b50b8,0x4b4010,0x4b50b4,0x4b3c14,0x4b3528,0x4b3538,0x4b1fb4,0x4b3c1c,0x4b3c20]
    for i,(address,value) in enumerate(zip(addresses,values)):put(cpu,address,value,4 if i<11 else 2)
    put(cpu,0x4b31f8,0xdeadbeef);put(cpu,STACK,STOP);cpu.reg_write(UC_X86_REG_ESP,STACK)
    instructions=0
    def instruction(m,a,n,d):
        nonlocal instructions
        instructions+=1
        if not 0x40f3dc<=a<0x40f731:raise RuntimeError(f'history escaped {a:08X}')
    def written(m,access,a,n,value,d):
        if not ((STACK-0x200<=a and a+n<=STACK+0x100) or (GRAPHS<=a and a+n<=GRAPHS+3328) or
                (MAXIMA<=a and a+n<=MAXIMA+64) or (a==0x4b31f8 and n==4)):
            raise RuntimeError(f'history write {a:08X}/{n}')
    cpu.hook_add(UC_HOOK_CODE,instruction);cpu.hook_add(UC_HOOK_MEM_WRITE,written)
    inputs=words(graph+maxima+scan+sectors)+struct.pack('<256h',*counts)+words(amounts+values)
    result={'case':v,'input_sha256':hashlib.sha256(inputs).hexdigest()}
    try:cpu.emu_start(0x40f3dc,STOP,count=100000)
    except UcError:
        address=cpu.reg_read(UC_X86_REG_EIP)
        if address not in (0x40f521,0x40f54c,0x40f61a) or v not in (9,10,11):raise
        return {**result,'native_divide_fault':f'{address:08X}','instructions':instructions},None
    if cpu.reg_read(UC_X86_REG_EIP)!=STOP or cpu.reg_read(UC_X86_REG_ESP)!=STACK+4:raise RuntimeError('history bounds')
    output=bytes(cpu.mem_read(GRAPHS,3328))+bytes(cpu.mem_read(MAXIMA,64))+bytes(cpu.mem_read(0x4b31f8,4))
    return {**result,'output_fnv1a':fnv(output),'instructions':instructions},output

def traffic_fixture(v):
    data=bytearray(4096)
    if v==0:data[:]=bytes(i%256 for i in range(4096))
    elif v==2:data[:]=bytes([255])*4096
    elif v==3:
        for i,value in [(0,1),(63,2),(4032,3),(4095,4),(67,5),(129,254)]:data[i]=value
    return data

def traffic(pe,v,passes=1):
    data=traffic_fixture(v);cpu=machine(pe);cpu.mem_map(SCAN,0x1000);cpu.mem_write(SCAN,bytes(data))
    for row in range(64):put(cpu,0x4b3540+row*4,SCAN+row*64)
    put(cpu,0x4b52f4,0xdeadbeef);instructions=0
    def instruction(m,a,n,d):
        nonlocal instructions
        instructions+=1
        if not 0x449dd0<=a<0x449e1a:raise RuntimeError(f'traffic escaped {a:08X}')
    def written(m,access,a,n,value,d):
        if not ((STACK-0x200<=a and a+n<=STACK+0x100) or (SCAN<=a and a+n<=SCAN+4096) or (a==0x4b52f4 and n==4)):
            raise RuntimeError(f'traffic write {a:08X}/{n}')
    cpu.hook_add(UC_HOOK_CODE,instruction);cpu.hook_add(UC_HOOK_MEM_WRITE,written)
    for _ in range(passes):
        put(cpu,STACK,STOP);cpu.reg_write(UC_X86_REG_ESP,STACK);cpu.emu_start(0x449dd0,STOP,count=100000)
        if cpu.reg_read(UC_X86_REG_EIP)!=STOP or cpu.reg_read(UC_X86_REG_ESP)!=STACK+4:raise RuntimeError('traffic bounds')
    output=bytes(cpu.mem_read(0x4b52f4,4))+bytes(cpu.mem_read(SCAN,4096))
    return {'case':v,'passes':passes,'input_sha256':hashlib.sha256(data).hexdigest(),'output_fnv1a':fnv(output),'instructions':instructions},output

def run(exe,out):
    exe,out=exe.resolve(),out.resolve()
    if not out.is_relative_to(Path('work/m1').resolve()):raise ValueError('references must stay under work/m1')
    cases=[('census',i,1) for i in range(14)]+[('census',1,2)]+[('traffic',i,1) for i in range(4)]+[('traffic',0,2)]+[('history',i,1) for i in range(26)]
    targets=[out/'census-history.json',*(out/f'{kind}-{v}-{passes}.bin' for kind,v,passes in cases)]
    if any(p.resolve()==exe or (p.exists() and p.samefile(exe)) for p in targets):raise ValueError('cannot overwrite executable')
    payload=exe.read_bytes()
    if hashlib.sha256(payload).hexdigest()!=HASH:raise ValueError('unsupported executable SHA-256')
    pe=pefile.PE(data=payload);results=[];outputs=[]
    for kind,v,passes in cases:
        function={'census':census,'history':history,'traffic':traffic}[kind]
        args=(pe,v) if kind=='history' else (pe,v,passes)
        result,output=function(*args)
        if (result,output)!=function(*args):raise AssertionError('native repeat differs')
        results.append(dict(kind=kind,**result));outputs.append(output);print(json.dumps(results[-1]),flush=True)
    out.mkdir(parents=True,exist_ok=True)
    for target,data in zip(targets[1:],outputs):
        if data is not None:target.write_bytes(data)
    report={'exe_sha256':HASH,'substitutions':[],
        'scope':'census globals0045896E..00458A3B only (x87 scratch excluded), full traffic00449DD0, full history0040F3DC',
        'census_fpu_control': '027F; no FP output compared or reconstructed',
        'packing':{'census':'scan8u32,population,accumulator,decrease,increase,sector3u32',
                   'traffic':'totalu32,4096 bytes','history':'graph16x52i32,maxima16i32,004B31F8u32'},
        'cases':results}
    targets[0].write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8')

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--exe',type=Path,required=True);p.add_argument('--out',type=Path,required=True)
    a=p.parse_args();run(a.exe,a.out)
