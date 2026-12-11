"""Capture original fixed traversal queue pop/reset behavior through overflow."""
import argparse
import hashlib
import json
from pathlib import Path
import struct

import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EIP, UC_X86_REG_ESP

from probe_win32_dispatch import HASH, put, resolve
from probe_win32_power import function_instructions

STACK, STOP, DEST = 0x2008000, 0x200f000, 0x2004000
COUNTS = (0,510,511,512,1026)


def capture(pe,count):
    cpu = Uc(UC_ARCH_X86,UC_MODE_32)
    cpu.mem_map(0x400000,0x200000);cpu.mem_write(0x400000,pe.get_memory_mapped_image())
    cpu.mem_map(0x2000000,0x10000)
    allowed = {0x402f13}
    if resolve(pe,0x402f13) != 0x40f2cc: raise ValueError('unexpected queue push thunk')
    for entry in (0x40f2a6,0x40f2cc,0x40f32c): allowed.update(function_instructions(pe,entry))

    def instruction(machine,address,size,data):
        if address not in allowed: raise RuntimeError(f'queue escaped at {address:08X}')

    def written(machine,access,address,size,value,data):
        if not ((0x2006000 <= address and address+size <= 0x2009000) or
                (DEST <= address and address+size <= DEST+8) or
                (0x4b4068 <= address and address+size <= 0x4b5068) or
                (address in (0x4b5508,0x4b3024) and size==2)):
            raise RuntimeError(f'unexpected queue write {address:08X}/{size}')

    cpu.hook_add(UC_HOOK_CODE,instruction);cpu.hook_add(UC_HOOK_MEM_WRITE,written)

    def call(entry,a,b=0):
        put(cpu,STACK,STOP);put(cpu,STACK+4,a);put(cpu,STACK+8,b)
        cpu.reg_write(UC_X86_REG_ESP,STACK)
        cpu.emu_start(entry,STOP,count=100)
        if cpu.reg_read(UC_X86_REG_EIP)!=STOP or cpu.reg_read(UC_X86_REG_ESP)!=STACK+4:
            raise RuntimeError('queue exceeded instruction/stack bound')

    def empty():
        return cpu.mem_read(0x4b5508,2)==cpu.mem_read(0x4b3024,2)

    call(0x40f2a6,63,64)
    for n in range(count):call(0x40f2cc,(n*37+1)%128,(n*53+7)%128)
    points=[]
    while not empty():
        if len(points)>count:raise RuntimeError('native queue did not drain')
        call(0x40f32c,DEST);points.append(struct.unpack('<ii',cpu.mem_read(DEST,8)))
    packed=bytearray(struct.pack('<H',len(points)))
    for x,y in points:packed+=struct.pack('<HH',x,y)
    packed+=bytes([empty()])
    call(0x40f2cc,9,13);call(0x40f2cc,10,14)
    call(0x40f2a6,7,11);packed+=bytes([empty()])
    call(0x40f32c,DEST);reset=struct.unpack('<ii',cpu.mem_read(DEST,8))
    packed+=struct.pack('<HH',*reset)+bytes([empty()])
    checksum=2166136261
    for byte in packed:checksum=((checksum^byte)*16777619)&0xffffffff
    return {'push_count':count,'popped':len(points),'output_fnv1a':f'{checksum:08X}',
            'points':points,'reset_point':reset,'pending_discarded_on_reset':2}


def run(exe,out):
    exe,out=exe.resolve(),out.resolve()
    if not out.is_relative_to(Path('work/m1').resolve()):raise ValueError('queue references must stay under work/m1')
    target=out/'queue.json'
    if target.resolve()==exe or (target.exists() and target.samefile(exe)):raise ValueError('reference cannot overwrite supplied executable')
    data=exe.read_bytes()
    if hashlib.sha256(data).hexdigest()!=HASH:raise ValueError('unsupported original executable SHA-256')
    pe=pefile.PE(data=data);results=[]
    for count in COUNTS:
        result=capture(pe,count)
        if result!=capture(pe,count):raise AssertionError('repeated native queue differs')
        results.append(result)
    report={'exe_sha256':HASH,'substitutions':[],'scope':'original queue helpers, no power/water pass', 'cases':results}
    out.mkdir(parents=True,exist_ok=True);target.write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8')
    print(json.dumps([{k:v for k,v in case.items() if k!='points'} for case in results]))


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--exe',type=Path,required=True);parser.add_argument('--out',type=Path,required=True)
    args=parser.parse_args();run(args.exe,args.out)
