"""Make private synthetic reference inputs from a supplied city.

Default: change MISC steps/latch/automatic-budget for a January boundary.
Explicit overrides/optional chunk omissions are recorded in a private manifest.
No fixture is the result of evolving the city through a year.
"""

import argparse
import hashlib
import json
from pathlib import Path
import struct

from cityfile import parse_city, rle_decode


def make(city, out, overrides=None, drop=()):
    root = Path(__file__).resolve().parents[1] / 'work' / 'm1'
    if not out.resolve().is_relative_to(root.resolve()):
        raise ValueError('reference cities must remain under ignored work/m1')
    target = out / 'DEMOCITY.SC2'
    if not target.resolve().is_relative_to(root.resolve()):
        raise ValueError('reference target must remain under ignored work/m1')
    if target.resolve() == city.resolve() or target.exists() and target.samefile(city):
        raise ValueError('reference output must not overwrite its source')
    _, chunks = parse_city(city)
    misc = [chunk for chunk in chunks if chunk['id'] == 'MISC']
    if len(misc) != 1:
        raise ValueError('expected exactly one MISC chunk')
    original = city.read_bytes()
    chunk = misc[0]
    offset = chunk['offset']
    raw = rle_decode(original[offset + 8:offset + 8 + chunk['size']])
    words = list(struct.unpack('>1200I', raw))
    if any(name not in ('XLAB', 'XGRP') for name in drop):
        raise ValueError('only recovered optional XLAB/XGRP absence cases are supported')
    if any(name not in {chunk['id'] for chunk in chunks} for name in drop):
        raise ValueError('cannot drop a chunk absent from the source')
    changes = {4: 9899, 911: 1, 1020: 1} if overrides is None else dict(overrides)
    if any(not 0 <= word < 1200 or not -(1 << 31) <= value <= 0xffffffff for word, value in changes.items()):
        raise ValueError('MISC override must name a word0..1199 and a signed/unsigned32 value')
    changes = {word: value & 0xffffffff for word, value in changes.items()}
    before = {word: words[word] for word in changes}
    for word, value in changes.items():
        words[word] = value
    modified = struct.pack('>1200I', *words)
    encoded = bytearray()
    for start in range(0, len(modified), 127):
        part = modified[start:start + 127]
        encoded.append(len(part))
        encoded.extend(part)
    parts = []
    for item in chunks:
        if item['id'] in drop:
            continue
        if item['id'] == 'MISC':
            parts.append(b'MISC' + len(encoded).to_bytes(4, 'big') + encoded)
        else:
            start = item['offset']
            parts.append(original[start:start + 8 + item['size']])
    result = bytearray(b'FORM\0\0\0\0SCDH' + b''.join(parts))
    result[4:8] = (len(result) - 8).to_bytes(4, 'big')
    out.mkdir(parents=True, exist_ok=True)
    target.write_bytes(result)
    parse_city(target)
    manifest = {'case': 'synthetic-january-settlement' if overrides is None else 'synthetic-load-controls',
                'source_sha256': hashlib.sha256(original).hexdigest(),
                'output_sha256': hashlib.sha256(result).hexdigest(),
                'misc_changes': [{'word': word, 'before': before[word], 'after': value}
                                 for word, value in changes.items()],
                'dropped_chunks': list(drop),
                'scope': 'input fixture only; no simulated year or asserted outputs supplied'}
    (out / 'fixture.json').write_text(json.dumps(manifest, indent=2) + '\n', encoding='utf-8')
    print(json.dumps(manifest))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--city', type=Path, required=True)
    parser.add_argument('--out', type=Path, required=True)
    parser.add_argument('--misc', action='append', help='WORD=VALUE; supplying overrides replaces the January defaults')
    parser.add_argument('--drop-chunk', action='append', choices=('XLAB', 'XGRP'), default=[])
    args = parser.parse_args()
    overrides = None
    if args.misc is not None:
        overrides = [tuple(int(part, 0) for part in item.split('=')) for item in args.misc]
        if any(len(item) != 2 for item in overrides):
            parser.error('--misc requires WORD=VALUE')
    make(args.city, args.out, overrides, args.drop_chunk)
