"""Check phase23 MFC bindings in the supplied original PE; emit metadata only.

This verifies virtual/message-map targets and fingerprints inspected code spans.
It does not execute window callbacks or prove transitive purity of their callees.
Selector/child associations are source-audited metadata, not checked dispatch code.
"""
import argparse
import hashlib
import json
from pathlib import Path
import struct

import pefile
from probe_win32_dispatch import HASH, resolve


def audit(exe):
    payload=exe.read_bytes()
    if hashlib.sha256(payload).hexdigest()!=HASH:
        raise ValueError('unsupported executable SHA-256')
    pe=pefile.PE(data=payload)
    def word(address):return struct.unpack('<I',pe.get_data(address-0x400000,4))[0]
    def map_for(vtable):
        getter=resolve(pe,word(vtable+0x1c))
        code=pe.get_data(getter-0x400000,6)
        if code[0]!=0xb8 or code[5]!=0xc3:raise ValueError('unexpected message-map getter')
        return struct.unpack_from('<I',code,1)[0]
    def paint(message_map):
        entries=word(message_map+4)
        for index in range(256):
            record=struct.unpack('<6I',pe.get_data(entries-0x400000+24*index,24))
            if record==(0,)*6:break
            if record[:4]==(15,0,0,0):return resolve(pe,record[5])
        return None
    panels=[]
    for selector,offset,vtable,expected_map,expected_ddx,expected_paint in (
        (0x80,0xc8,0x4c2d58,0x4c2bf0,0x45d9a1,0x45dcf5),
        (0xa0,0xd4,0x4c35a8,0x4c3420,0x4613a4,0x4614f8),
        (0x98,0xc4,0x4c3268,0x4c2f50,0x45f04d,0x45f4bc),
        (0xf6,0xcc,0x4c6150,0x4c5fe8,0x4730d7,0x47533f)):
        message_map=map_for(vtable);ddx=resolve(pe,word(vtable+0x54));on_paint=paint(message_map)
        if (message_map,ddx,on_paint)!=(expected_map,expected_ddx,expected_paint):
            raise ValueError('unexpected panel binding')
        panels.append(dict(selector=f'{selector:02X}',frame_offset=f'{offset:X}',
            vtable=f'{vtable:08X}',message_map=f'{message_map:08X}',ddx=f'{ddx:08X}',paint=f'{on_paint:08X}'))
    view_vtable=0x4bcd18;view_map=map_for(view_vtable)
    base_map=word(view_map)
    bindings=(view_map,paint(view_map),base_map,paint(base_map),
        resolve(pe,word(view_vtable+0x98)),resolve(pe,word(view_vtable+0x9c)),
        resolve(pe,word(view_vtable+0x8c)))
    if bindings!=(0x4bc210,None,0x4c9b78,0x497e79,0x40aeb7,0x40adb6,0x498228):
        raise ValueError('unexpected main-view paint/update binding')
    spans=[]
    for entry,end in ((0x45f04d,0x45f18c),(0x45f4bc,0x460005),
        (0x45dcf5,0x45e7d6),(0x4614f8,0x461b7e),(0x47533f,0x4753bf),
        (0x46039a,0x460475),(0x497e79,0x497edf),(0x40adb6,0x40ae84),
        (0x40e163,0x40e29d),(0x42d4e5,0x42d657),(0x40aeb7,0x40af0c)):
        raw=pe.get_data(entry-0x400000,end-entry)
        spans.append(dict(entry=f'{entry:08X}',end_exclusive=f'{end:08X}',
            bytes=len(raw),sha256=hashlib.sha256(raw).hexdigest()))
    return dict(exe_sha256=HASH,panels=panels,view=dict(vtable=f'{view_vtable:08X}',
        message_map=f'{view_map:08X}',inherited_paint='00497E79',prepare='00498228',
        update='0040AEB7',draw='0040ADB6'),
        inspected_spans=spans,scope='static bindings and code-span fingerprints; no callback execution')


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--exe',type=Path,required=True)
    args=parser.parse_args()
    print(json.dumps(audit(args.exe),indent=2))
