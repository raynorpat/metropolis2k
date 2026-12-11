"""Verify static timer records/poster bindings and fingerprint inspected callbacks.

This does not dispatch Windows messages, execute virtual callbacks or prove
transitive purity. Main-frame installation is separately source-audited.
"""
import argparse
import hashlib
import json
from pathlib import Path
import struct
import pefile
from probe_win32_dispatch import HASH,resolve


def audit(exe):
    payload=exe.read_bytes()
    if hashlib.sha256(payload).hexdigest()!=HASH:raise ValueError('unsupported executable SHA256')
    pe=pefile.PE(data=payload)
    def raw(address,size):return pe.get_data(address-0x400000,size)
    def word(address):return struct.unpack('<I',raw(address,4))[0]
    expected=((0x4bb0b0,0x407aca),(0x4bd9e8,0x411bae),(0x4c1230,0x4223e1),
              (0x4c45f8,0x46950a),(0x4c6798,0x478401),(0x4ca3e0,0x49d926))
    records=[];needle=struct.pack('<4I',0x113,0,0,0)
    for section in pe.sections:
        data=section.get_data();start=0
        while True:
            offset=data.find(needle,start)
            if offset<0:break
            start=offset+4
            if offset+24>len(data):continue
            signature,target=struct.unpack_from('<2I',data,offset+16)
            if 0x400000<=target<0x4b0000:
                if signature!=11:raise ValueError('unexpected timer signature')
                records.append((0x400000+section.VirtualAddress+offset,resolve(pe,target)))
    if tuple(records)!=expected:raise ValueError('unexpected static timer records')
    getter=resolve(pe,word(0x4bb418+0x1c))
    if getter!=0x404f8a or raw(getter,6)!=b'\xb8'+struct.pack('<I',0x4bb000)+b'\xc3':raise ValueError('unexpected main-frame map getter')
    if word(0x4bb004)!=0x4bb008 or raw(0x405b3c,6)!=bytes.fromhex('c70018b44b00'):raise ValueError('unexpected main-frame installation')
    imports={i.address:i.name.decode() for entry in pe.DIRECTORY_ENTRY_IMPORT for i in entry.imports if i.name}
    if imports.get(0x4d7cec)!='PostMessageA' or imports.get(0x4d7dc8)!='timeGetTime':raise ValueError('unexpected timer poster imports')
    prefix=bytes.fromhex('6a006a016813010000');post=bytes.fromhex('ff15ec7c4d00')
    for thunk,target,start,send,end,ret in ((0x401910,0x408e23,0x408e23,0x408e30,0x408e36,16),
                                          (0x402aef,0x408e00,0x408e06,0x408e13,0x408e19,20)):
        if resolve(pe,thunk)!=target or raw(start,9)!=prefix or raw(send,6)!=post or raw(end,3)!=b'\xc2'+struct.pack('<H',ret):
            raise ValueError('unexpected timer poster code')
    if raw(0x476445,7)!=bytes.fromhex('83bef400000000'):raise ValueError('unexpected idle busy gate')
    spans=[]
    for start,end in ((0x44c72d,0x44c7b6),(0x42dcfb,0x42df01),(0x429c65,0x429ce6),
                      (0x407aca,0x407ad9),(0x4763a6,0x4768e6),(0x476a8b,0x476af4),
                      (0x408e00,0x408e1c),(0x408e23,0x408e39)):
        code=raw(start,end-start);spans.append(dict(entry=f'{start:08X}',end_exclusive=f'{end:08X}',bytes=len(code),sha256=hashlib.sha256(code).hexdigest()))
    return dict(exe_sha256=HASH,timers=[dict(entry=f'{a:08X}',handler=f'{b:08X}')for a,b in records],
        main_frame=dict(vtable='004BB418',message_map='004BB000',entries='004BB008',constructor_install='00405B3C'),
        inspected_spans=spans,scope=__doc__)


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--exe',type=Path,required=True)
    print(json.dumps(audit(p.parse_args().exe),indent=2))
