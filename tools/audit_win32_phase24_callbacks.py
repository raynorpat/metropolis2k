"""Verify phase24 callback bindings and fingerprint inspected code, not UI execution."""
import argparse
import hashlib
import json
from pathlib import Path
import struct

import pefile
from probe_win32_dispatch import HASH, resolve


def audit(exe):
    payload = exe.read_bytes()
    if hashlib.sha256(payload).hexdigest() != HASH:
        raise ValueError('unsupported executable SHA-256')
    pe = pefile.PE(data=payload)
    def raw(address, size):
        return pe.get_data(address - 0x400000, size)
    def word(address):
        return struct.unpack('<I', raw(address, 4))[0]
    getter = resolve(pe, word(0x4c2a10 + 0x1c))
    if raw(getter, 6) != b'\xb8' + struct.pack('<I', 0x4c2940) + b'\xc3':
        raise ValueError('unexpected neighbor message-map getter')
    entries = word(0x4c2944)
    paints = []
    for index in range(256):
        record = struct.unpack('<6I', raw(entries + index * 24, 24))
        if not any(record):
            break
        if record[:4] == (15, 0, 0, 0):
            paints.append(resolve(pe, record[5]))
    if paints != [0x45c82a]:
        raise ValueError('unexpected neighbor WM_PAINT binding')
    # The decompiler loses the saved this pointer; native code stores ECX here.
    if raw(0x477421, 3) != b'\x89\x4d\xec':
        raise ValueError('unexpected status owner save')
    spans = []
    for start, end in ((0x41d0ff, 0x41d167), (0x45c7bc, 0x45c7e5),
                       (0x45c82a, 0x45ccbe), (0x45ce07, 0x45ce71),
                       (0x45ce8b, 0x45d023), (0x45d089, 0x45d35a),
                       (0x477406, 0x477786), (0x47565b, 0x4757a8)):
        code = raw(start, end - start)
        spans.append(dict(entry=f'{start:08X}', end_exclusive=f'{end:08X}',
                          bytes=len(code), sha256=hashlib.sha256(code).hexdigest()))
    return dict(exe_sha256=HASH, neighbor=dict(vtable='004C2A10',
                message_map='004C2940', paint='0045C82A'), inspected_spans=spans,
                scope='static bindings and fingerprints; no callback execution; '
                      'selector/child association is source-audited metadata')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--exe', type=Path, required=True)
    print(json.dumps(audit(parser.parse_args().exe), indent=2))
