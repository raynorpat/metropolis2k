"""Canonical phase3 growth after real native utility initialization.

Original transport lookup tables remain in the supplied executable. Two visited
stations share saved building quotas but retain the updated frame counter.
Only the CRT TLS accessor is adapted; no admission or creation result is mocked.
"""
import argparse, hashlib, json, struct
from pathlib import Path
import pefile
from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EBX, UC_X86_REG_ESI, UC_X86_REG_EDI, UC_X86_REG_EBP, UC_X86_REG_ESP, UC_X86_REG_EIP
from probe_win32_dispatch import HASH, put, u32, resolve
from probe_win32_terrain import setup, BUILD, FLAGS, ZONES, COUNTS, SECTORS
from probe_win32_entity_transport import original_rules, RANGES
from probe_win32_initial_utilities import capture
from probe_win32_growth_access import fnv
from probe_win32_power import function_instructions

STACK, STOP, TLS, VIEW = 0x2008000, 0x200f000, 0x2001000, 0x2002000
UNDER, TEXT, THINGS, ACCOUNTS = 0x3050000, 0x3060000, 0x3070000, 0x3080000


def fixture(pe, profile):
    ferry = profile != 0
    b, flags, alt, z, terrain, text = [bytearray(n) for n in (16384,16384,32768,16384,16384,16384)]
    flags[:] = bytes([0x80])*16384
    b[1] = 0xc6
    rules = original_rules(pe)
    building, saved, current = (0xf8,18,1) if profile==2 else (0xf8,36,3) if ferry else (0xed,8,1)
    for y in (48,60):
        for d in range(4):
            x1, y1 = 32+rules['fx' if ferry else 'tx'][d], y+rules['fy' if ferry else 'ty'][d]
            if ferry:
                if profile!=2 or y!=48 or d==0: flags[x1*128+y1] |= 4
            else:
                b[x1*128+y1] = 0x2c
                for r in range(4): b[(x1+rules['rx'][r])*128+y1+rules['ry'][r]] = 0x2c
        b[32*128+y] = building
    for y in range(1,saved-1): b[128+y] = building
    counts = struct.pack('<256H',*(b.count(i) for i in range(256)))
    planes = [b,flags,alt,z,terrain,text]
    init, output = capture(pe,0,(planes,bytes(32768),counts,()))
    flags = output[-16384:]
    if any(not flags[32*128+y]&0x40 for y in (48,60)): raise RuntimeError('stations not powered after native Load')
    return dict(build=bytes(b),flags=flags,zones=bytes(z),under=bytes(16384),text=bytes(text),things=bytes(480),counts=counts,current=current,ferry=ferry,profile=profile,initialization=init)


def execute(pe, f, fill, reset_counter=False):
    m = setup(pe,f['build'],f['flags'],f['zones'])
    for table, base, key in ((0x4b3dd0,UNDER,'under'),(0x4b3200,TEXT,'text')):
        m.mem_map(base,0x4000); m.mem_write(base,f[key])
        for x in range(128): put(m,table+x*4,base+x*128)
    m.mem_map(THINGS,0x1000); m.mem_write(THINGS,f['things']); put(m,0x4b3034,THINGS)
    m.mem_map(ACCOUNTS,0x1000); put(m,0x4b50cc,ACCOUNTS)
    for i in range(16): put(m,ACCOUNTS+i*112+100,100)
    m.mem_write(COUNTS,f['counts']); m.mem_write(SECTORS,bytes(32))
    counter = 0x4d1860 if f['ferry'] else 0x4d1868
    for a,v,n in ((TLS+20,f['initialization']['seed_after'],4),(0x4b677c,0,4),(0x4b6780,7,4),(0x4b202c,0,2),(0x4b3674,0,4),(0x4ce6f4,VIEW,4),(0x4d1860,0,2),(0x4d1868,0,2),(counter,f['current'],2)):
        put(m,a,v,n)
    m.mem_write(0x4b3948,struct.pack('<4i',11,22,33,44))
    ranges = RANGES+((0x429d26,0x42aca4),(0x46f668,0x46f6a0),(0x46f582,0x46f5a7))
    allowed = function_instructions(pe,0x477937)
    def permitted(a): return a in allowed or any(lo<=a<hi for lo,hi in ranges)
    visits, admissions, children, footers = [], [], [], []
    spans = ((STACK-0x2000,STACK),(0x4b08f8,0x4b08fa),(0x4b677c,0x4b6784),(0x4b394c,0x4b3950),(THINGS,THINGS+480),(TEXT,TEXT+16384),(0x4d1860,0x4d186a))
    def instruction(cpu,a,n,data):
        if not permitted(a) and not (0x401000<=a<0x403000 and permitted(resolve(pe,a))): raise RuntimeError(f'scheduled vehicle escape {a:08X}')
        if a==0x429dee: visits.append((cpu.reg_read(UC_X86_REG_EBX)&65535,cpu.reg_read(UC_X86_REG_ESI)&65535))
        if a in (0x42a211,0x42a27d):
            if reset_counter: put(cpu,counter,f['current'],2)
            admissions.append((*visits[-1],u32(cpu,counter)&65535))
        if a in (0x4453d9,0x4455c4): children.append(visits[-1])
        if a==0x42ac98: footers.append(len(visits))
    def written(cpu,access,a,n,value,data):
        if not any(lo<=a and a+n<=hi for lo,hi in spans): raise RuntimeError(f'scheduled vehicle write {a:08X}/{n}')
    def owner_packet():
        return b''.join(bytes(m.mem_read(a,n)) for a,n in ((BUILD,16384),(FLAGS,16384),(ZONES,16384),(UNDER,16384),(COUNTS,512),(THINGS,480),(TEXT,16384),(0x4b6780,4),(0x4b677c,2),(0x4d1860,2),(0x4d1868,2),(0x4b3948,16)))
    before_hash=fnv(owner_packet())
    m.hook_add(UC_HOOK_CODE,instruction); m.hook_add(UC_HOOK_MEM_WRITE,written)
    m.mem_write(STACK-0x2000,bytes([fill])*0x2000)
    for i,v in enumerate((STOP,0,0)): put(m,STACK+i*4,v)
    saved = (UC_X86_REG_EBP,UC_X86_REG_EBX,UC_X86_REG_ESI,UC_X86_REG_EDI)
    canaries = [0x13572468^(fill*0x1010101)^i for i in range(4)]
    for r,v in zip(saved,canaries): m.reg_write(r,v)
    m.reg_write(UC_X86_REG_ESP,STACK); m.emu_start(0x429d26,STOP,count=2000000)
    if m.reg_read(UC_X86_REG_EIP)!=STOP or m.reg_read(UC_X86_REG_ESP)!=STACK+4 or any(m.reg_read(r)!=v for r,v in zip(saved,canaries)): raise RuntimeError('scheduled vehicle return/registers')
    if visits!=[(x,y) for x in range(0,128,4) for y in range(0,128,4)] or footers!=[1024]: raise RuntimeError('scheduled traversal/footer')
    for base,key in ((BUILD,'build'),(FLAGS,'flags'),(ZONES,'zones'),(UNDER,'under'),(COUNTS,'counts')):
        if bytes(m.mem_read(base,len(f[key])))!=f[key]: raise RuntimeError('scheduled immutable owner changed')
    packet=owner_packet()
    return dict(before_hash=before_hash,hash=fnv(packet),admissions=admissions,children=children,counter=int.from_bytes(m.mem_read(counter,2),'little')),packet


def run(exe,out):
    exe,out=exe.resolve(),out.resolve()
    targets=[out/'scheduled-vehicles.json',out/'scheduled-vehicles.bin',out/'growth_scheduled_vehicles_expected.h']
    if not out.is_relative_to(Path('work/m1').resolve()) or any(p.is_symlink() or (p.exists() and p.stat().st_nlink!=1) or p.resolve()==exe for p in targets): raise ValueError('unaliased outputs must stay under work/m1')
    raw=exe.read_bytes()
    if hashlib.sha256(raw).hexdigest()!=HASH: raise ValueError('unsupported executable')
    pe=pefile.PE(data=raw); rows=[]; packets=[]
    for profile in range(3):
        f=fixture(pe,profile); baseline=None
        for fill in (0,0x5a,0xa5,0xff):
            row,packet=execute(pe,f,fill)
            if baseline is not None and baseline!=(row,packet): raise RuntimeError('scheduled fill dependence')
            baseline=row,packet
        expected=7 if profile==1 else 2
        if row['children']!=[(32,48)] or row['counter']!=expected or row['admissions']!=[(32,48,f['current']),(32,60,expected)]: raise RuntimeError(f'updated count witness {row}')
        control,_=execute(pe,f,0,True)
        if control['children']!=[(32,48),(32,60)]: raise RuntimeError('reset-counter negative control')
        rows.append(dict(profile=profile,initialization=f['initialization'],**row)); packets.append(packet)
    out.mkdir(parents=True,exist_ok=True)
    targets[0].write_text(json.dumps(dict(exe_sha256=HASH,cases=rows),indent=2)+'\n',encoding='utf-8')
    targets[1].write_bytes(b''.join(packets))
    targets[2].write_text('// Computed native owners; probe_win32_growth_scheduled_vehicles.py.\n#pragma once\ninline constexpr unsigned growthScheduledVehiclesExpected[][2]={\n'+''.join('{0x%08xu,0x%08xu},\n'%(r['before_hash'],r['hash']) for r in rows)+'};\n',encoding='utf-8')
    print(json.dumps(rows,indent=2))


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__); p.add_argument('--exe',type=Path,required=True); p.add_argument('--out',type=Path,required=True); a=p.parse_args(); run(a.exe,a.out)
