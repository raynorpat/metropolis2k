"""Execute00463FAC..00464303: monthly ledger/history, inventories and policy tail.

January settlement/callback prefix is excluded. Actual policy, CRT and notice
helpers execute. Only CRT TLS is adapted; all exported data is synthetic.
"""
import argparse
import hashlib
import json
from pathlib import Path
import struct
import capstone
import pefile
from unicorn import UC_HOOK_CODE, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_ESP
from probe_win32_census_history import machine, fnv, words
from probe_win32_dispatch import HASH, put, u32, resolve
from probe_win32_power import function_instructions

START, END, STACK, TLS = 0x463fac, 0x464303, 0x2008000, 0x2001000
ACCOUNTS, COUNTS, QUEUE, PRIORITIES = 0x3000000, 0x3010000, 0x3020000, 0x3030000
CASE_COUNT = 324
POLICY_SEEDS = (84,204,96,79,155,182,47,30,57,133,25,8,35,231,3,123,106,226,302,101)


def fixture(case):
    values = [0, 1, -1, 2147483647, -2147483648, 65535, -65535]
    accounts = [values[(i + case) % len(values)] for i in range(16 * 27)]
    counts = [((i * 733 + case * 1999) & 65535) - 32768 for i in range(256)]
    if 32 <= case < 288:
        counts = [0] * 256
        counts[case - 32] = -32768 if case & 1 else 32767
    f = dict(month=case % 12, latch=(0x80000000 if case & 1 else 0),
                accounts=accounts, counts=counts, bond=values[case % 7],
                support=(case * 7919) & 65535, feedback=(case * 0x1234567) & 0xffffffff,
                population=(case * 0x3456789) & 0xffffffff,
                policies=(1 << (case % 20)) if case < 20 else (0xffffffff if case & 1 else 0),
                seed=(3, 1, 0, 4)[case % 4], treasury=(2147483647 if case % 4 == 0 else 50000),
                suppressed=(0x80000000 if case == 296 else 0),
                disabled=(0x80000000 if case == 292 else 0),
                notice_suppressed=(1 if case == 288 else 0))
    if 300<=case<304:f.update(seed=3,treasury=(57195,57196,57197,-1)[case-300])
    if case>=304:f.update(seed=POLICY_SEEDS[case-304],treasury=2147483647,policies=0xffffffff if case&1 else 0)
    return f


def execute(pe, case, fill):
    f = fixture(case); cpu = machine(pe);cpu.mem_map(0,0x1000);put(cpu,0,0xffffffff)
    for base in (ACCOUNTS, COUNTS, QUEUE, PRIORITIES): cpu.mem_map(base, 0x1000)
    for i in range(16): cpu.mem_write(ACCOUNTS + i * 112, words(f['accounts'][i*27:(i+1)*27]) + b'\xef\xbe\xad\xde')
    cpu.mem_write(COUNTS, struct.pack('<256h', *f['counts']))
    queue = b''.join(struct.pack('<HH4B', 100+i, (8-i)*3, 50+i, 0, 1, 2) for i in range(9))
    cpu.mem_write(QUEUE, queue)
    priority_values=[(i*7) % 31 - 15 for i in range(80)]
    if case>=304:priority_values[41]=(30,24,15)[case%3]
    priorities = struct.pack('<80h', *priority_values)
    cpu.mem_write(PRIORITIES, priorities)
    for address, value, size in ((0x4b50cc, ACCOUNTS, 4), (0x4b30c8, COUNTS, 4),
        (0x4b2dc0, QUEUE, 4), (0x4b621c, PRIORITIES, 4), (0x4b3c1c, f['month'], 2),
        (0x4b392c, f['latch'], 4), (0x4b50e8, f['bond'], 4), (0x4b301c, f['support'], 2),
        (0x4b20c4, f['feedback'], 4), (0x4b3674, f['population'], 4),
        (0x4b3640, f['policies'], 4), (0x4b50d4, f['suppressed'], 4),
        (0x4b3044, f['treasury'], 4), (0x4b6b74, f['disabled'], 4),
        (0x4b3914, f['notice_suppressed'], 4), (TLS+20, f['seed'], 4)):
        put(cpu, address, value, size)
    cpu.mem_write(STACK-0x2000, bytes([fill])*0x2000);cpu.reg_write(UC_X86_REG_ESP, STACK)
    decoder = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    allowed = {i.address for i in decoder.disasm(pe.get_data(START-0x400000, END-START), START)}
    for entry in (0x424101, 0x479d15, 0x46b500): allowed.update(function_instructions(pe, entry))
    for thunk, target in ((0x4013c0, 0x424101), (0x40297d, 0x46b500)):
        if resolve(pe, thunk) != target: raise ValueError('unexpected helper thunk')
        allowed.add(thunk)
    visited=set();draws=0;notices=[]
    def instruction(m, address, size, data):
        nonlocal draws
        if address == 0x47f4ab:
            sp=m.reg_read(UC_X86_REG_ESP)
            if u32(m,sp)!=0x479d1a:raise RuntimeError('unexpected TLS caller')
            m.reg_write(UC_X86_REG_EAX,TLS);m.reg_write(UC_X86_REG_ESP,sp+4);m.reg_write(UC_X86_REG_EIP,u32(m,sp));return
        if address not in allowed:raise RuntimeError(f'ledger escape {address:08X}')
        visited.add(address)
        if address==0x479d15:draws+=1
        if address==0x46b500:
            sp=m.reg_read(UC_X86_REG_ESP)
            if u32(m,sp+4)!=41:raise RuntimeError('unexpected notice ID')
            notices.append(u32(m,sp+8)&255)
    def written(m, access, address, size, value, data):
        if not ((STACK-0x2000<=address and address+size<=STACK) or
                (ACCOUNTS<=address and address+size<=ACCOUNTS+16*112) or
                (QUEUE<=address and address+size<=QUEUE+56) or
                (address in (0,0x4b392c,0x4b3640,TLS+20) and size==4)):
            raise RuntimeError(f'ledger write {address:08X}/{size}')
    cpu.hook_add(UC_HOOK_CODE,instruction);cpu.hook_add(UC_HOOK_MEM_WRITE,written)
    cpu.emu_start(START,END,count=100000)
    if cpu.reg_read(UC_X86_REG_EIP)!=END or cpu.reg_read(UC_X86_REG_ESP)!=STACK:raise RuntimeError('incomplete ledger')
    if any(u32(cpu,ACCOUNTS+i*112+108)!=0xdeadbeef for i in range(16)) or u32(cpu,0)!=0xffffffff:raise RuntimeError('ledger canary changed')
    output=b''.join(bytes(cpu.mem_read(ACCOUNTS+i*112,108)) for i in range(16))
    output+=words([u32(cpu,0x4b392c),u32(cpu,0x4b3640),u32(cpu,TLS+20),draws,bool(notices),notices[0] if notices else 0])
    output+=bytes(cpu.mem_read(QUEUE,72))
    inputs=words([f[k] for k in ('month','latch','bond','support','feedback','population','policies','seed','treasury','suppressed','disabled','notice_suppressed')])
    inputs+=words(f['accounts'])+struct.pack('<256h',*f['counts'])+priorities+queue
    return dict(case=case,input_fnv1a=fnv(inputs),output_fnv1a=fnv(output),crt_draws=draws,notices=notices),output,visited


def run(exe, out):
    root=Path('work/m1').resolve();out=out.resolve();exe=exe.resolve()
    targets=[out/'monthly-ledger.json',out/'monthly-ledger.bin']
    if not out.is_relative_to(root) or any(not p.resolve().is_relative_to(root) or p.is_symlink() or
            (p.exists() and p.stat().st_nlink!=1) for p in targets):raise ValueError('unaliased outputs must stay under work/m1')
    if any(p==exe or (p.exists() and p.samefile(exe)) for p in targets):raise ValueError('source overwrite')
    raw=exe.read_bytes()
    if hashlib.sha256(raw).hexdigest()!=HASH:raise ValueError('unsupported PE SHA256')
    pe=pefile.PE(data=raw);rows=[];packets=[];visited=set()
    for case in range(CASE_COUNT):
        baseline=None
        for fill in (0,0x5a,0xa5,0xff):
            row,packet,seen=execute(pe,case,fill);again,repeated,_=execute(pe,case,fill)
            if row!=again or packet!=repeated or (baseline is not None and baseline!=packet):raise RuntimeError('unstable monthly ledger')
            baseline=packet;rows.append(dict(row,fill=fill));packets.append(packet);visited.update(seen)
        if case%25==24:print(f'Captured {case+1} ledger profiles',flush=True)
    if {r['crt_draws'] for r in rows}!={0,1,2,3} or {n for r in rows for n in r['notices']}!=set(range(20)):
        raise RuntimeError('incomplete policy selection coverage')
    out.mkdir(parents=True,exist_ok=True);targets[1].write_bytes(b''.join(packets))
    targets[0].write_text(json.dumps(dict(exe_sha256=HASH,scope=__doc__,cases=rows,
        unique_instructions=len(visited),combined_fnv1a=fnv(b''.join(packets))),indent=2)+'\n',encoding='utf-8')
    print(f'{len(rows)} repeated cases; {len(visited)} instructions; FNV {fnv(b"".join(packets))}')


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--exe',type=Path,required=True);parser.add_argument('--out',type=Path,required=True)
    args=parser.parse_args();run(args.exe,args.out)
