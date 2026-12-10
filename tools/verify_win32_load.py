"""Verify private original load snapshots against city bytes and integer rules."""

import argparse
import hashlib
import json
from pathlib import Path
import struct

import pefile

from capture_win32_load import STAGES, RNG_POINTS
from cityfile import parse_city, rle_decode
from probe_win32_dispatch import HASH
from probe_win32_misc import fields


def verify(exe, city, directory, require_rng=False):
    manifest = json.loads((directory / 'runtime-load.json').read_text())
    if hashlib.sha256(exe.read_bytes()).hexdigest() != HASH or manifest['binary_sha256'] != HASH:
        raise ValueError('unexpected executable identity')
    if hashlib.sha256(city.read_bytes()).hexdigest() != manifest['city_sha256']:
        raise ValueError('unexpected city identity')
    if 'input_observations' in manifest:
        observed = manifest['input_observations']
        if (len(observed) != 1 or manifest.get('missing_input_observations')
                or observed[0]['kind'] != 'city-file-open' or observed[0]['site'] != '00427284'
                or observed[0]['sha256'] != manifest['city_sha256']
                or manifest['expected_city_sha256'] != manifest['city_sha256']):
            raise ValueError('native city-file input observation mismatch')
    if manifest['failure'] is not None or manifest['missing_stages']:
        raise ValueError('incomplete runtime capture')
    if [record['stage'] for record in manifest['snapshots']] != list(STAGES.values()):
        raise ValueError('unexpected capture stage order')
    records = {record['stage']: record for record in manifest['snapshots']}
    delta = int(manifest['runtime_image_base'], 16) - 0x400000
    for record in manifest['snapshots']:
        for name, block in record['blocks'].items():
            data = (directory / record['stage'] / (name + '.bin')).read_bytes()
            if len(data) != block['size'] or hashlib.sha256(data).hexdigest() != block['sha256']:
                raise ValueError('snapshot payload identity mismatch')

    payload = city.read_bytes()
    _, chunks = parse_city(city)
    decoded = {}
    for chunk in chunks:
        offset = chunk['offset'] + 8
        raw = payload[offset:offset + chunk['size']]
        decoded[chunk['id']] = raw if chunk['stored'] == 'raw' else rle_decode(raw)

    def block(stage, name):
        metadata = records[stage]['blocks'].get(name)
        if metadata is None:
            raise ValueError(f'required block is absent from manifest: {stage}/{name}')
        data = (directory / stage / (name + '.bin')).read_bytes()
        if len(data) != metadata['size'] or hashlib.sha256(data).hexdigest() != metadata['sha256']:
            raise ValueError(f'required block identity mismatch: {stage}/{name}')
        if name == 'globals' and int(metadata['address'], 16) != 0x4b0000 + delta:
            raise ValueError('unexpected native globals address')
        return data

    comparisons = 0
    default_history_bytes = 0
    for name in ('ALTM', 'XTER', 'XBLD', 'XZON', 'XUND', 'XTXT', 'XBIT',
                 'XTRF', 'XPLT', 'XVAL', 'XCRM', 'XPLC', 'XFIR', 'XPOP',
                 'XROG', 'XGRP', 'XLAB', 'XMIC', 'XTHG'):
        if name not in decoded and name == 'XLAB':
            continue  # Pre-normalization contents are not an approved default.
        if name not in decoded and name == 'XGRP':
            expected = bytearray(3328)  # Explicit native graph allocator clear.
            default_history_bytes = 3328
        else:
            expected = bytearray(decoded[name])
        width = 2 if name == 'ALTM' else 4 if name == 'XGRP' else 1
        if width > 1:
            expected = b''.join(expected[i:i + width][::-1] for i in range(0, len(expected), width))
        if name == 'XMIC':
            for start in range(0, len(expected), 8):
                for offset in (2, 4, 6):
                    expected[start + offset:start + offset + 2] = expected[start + offset:start + offset + 2][::-1]
        actual = block('chunks-loaded', name)
        if actual != expected:
            raise AssertionError(f'original loaded {name} differs from decoded file')
        if name in decoded:
            comparisons += len(actual)

    words = struct.unpack('>1200I', decoded['MISC'])
    assignments = 0
    misc_globals = block('misc-assigned', 'globals')
    for field in fields():
        actual = block('misc-assigned', 'misc-' + field.name)
        expected_address = (struct.unpack_from('<I', misc_globals, field.destination - 0x4b0000)[0]
                            if field.indirect else field.destination + delta)
        metadata = records['misc-assigned']['blocks']['misc-' + field.name]
        if int(metadata['address'], 16) != expected_address:
            raise AssertionError(f'original MISC destination mismatch: {field.name}')
        for word, offset in field.elements():
            expected = words[word]
            if field.transform == 'sign-extend-16':
                expected = expected & 0xffff
                expected = expected if expected < 0x8000 else expected - 0x10000
            elif field.transform == 'packed-x':
                expected = 64 if expected & 0xffff == 0xffff else expected & 0x7f
            elif field.transform == 'packed-y':
                low = expected & 0xffff
                expected = 128 if low == 0xffff else (low if low < 0x8000 else low - 0x10000) >> 8
            mask = (1 << field.bits) - 1
            observed = int.from_bytes(actual[offset:offset + field.bits // 8], 'little')
            if observed != expected & mask:
                raise AssertionError(f'original MISC assignment mismatch: {field.name}/{word}')
            assignments += 1

    expected_counts = [0] * 256
    for building, zone in zip(decoded['XBLD'], decoded['XZON']):
        if zone & 15 != 7:
            expected_counts[building] += 1
    if block('recount-complete', 'building-counts') != struct.pack('<256H', *expected_counts):
        raise AssertionError('original building recount mismatch')
    bond_count = words[6]
    if not 0 <= bond_count <= 50:
        raise ValueError('bond reference count outside bounded record inventory')
    bond_total = sum(struct.unpack('<h', struct.pack('<H', words[388 + i] & 0xffff))[0]
                     for i in range(bond_count)) & 0xffffffff
    if struct.unpack_from('<I', block('scratch-complete', 'globals'), 0x3000)[0] != bond_total:
        raise AssertionError('original post-load bond aggregate mismatch')
    pe = pefile.PE(str(exe))
    minima = struct.unpack('<16i', pe.get_data(0x4cf180 - 0x400000, 64))
    histories = struct.unpack('>832i', decoded.get('XGRP', bytes(3328)))
    maxima = [max([minima[i], *histories[i * 52:(i + 1) * 52]]) for i in range(16)]
    maxima[:4] = [maxima[0]] * 4
    # Graph maxima are indirect, captured by the debugger as their own block.
    captured_maxima = block('graphs-complete', 'graph-maxima')
    if captured_maxima != struct.pack('<16i', *maxima):
        raise AssertionError('original graph maxima mismatch')
    expected_labels = bytearray(decoded.get('XLAB', bytes(6400)))
    for start in range(0, 6400, 25):
        length = min(expected_labels[start], 23)
        expected_labels[start:start + length] = expected_labels[start + 1:start + 1 + length]
        expected_labels[start + length] = 0
    if block('wrapper-availability-complete', 'XLAB') != expected_labels:
        raise AssertionError('original label normalization mismatch')
    rng_states = None
    if require_rng and 'rng_observations' not in manifest:
        raise ValueError('RNG initialization observations are required')
    if 'rng_observations' in manifest:
        observations = manifest['rng_observations']
        by_kind = {record['kind']: record for record in observations}
        if (manifest.get('missing_rng_observations') or len(observations) != len(RNG_POINTS)
                or set(by_kind) != set(RNG_POINTS.values())):
            raise ValueError('incomplete RNG initialization observations')
        for site, kind in RNG_POINTS.items():
            if by_kind[kind]['site'] != f'{site:08X}':
                raise ValueError('unexpected RNG observation site')
        tls = by_kind['crt-tls-first-return']
        if tls['state'] != 1 or int(tls['tls_address'], 16) != tls['eax']:
            raise AssertionError('CRT first TLS return did not expose default seed 1')
        seeded = by_kind['game-feedback-seeded']
        if (seeded['game'] != by_kind['game-tick-result']['eax'] | 1
                or seeded['feedback'] != by_kind['feedback-tick-result']['eax'] | 1):
            raise AssertionError('native seeds differ from captured tick results OR 1')
        explicit = by_kind['crt-first-explicit-seed']
        tick_low = by_kind['newspaper-tick-result']['eax'] & 0xffff
        signed_tick = tick_low if tick_low < 0x8000 else tick_low - 0x10000
        if (explicit['seed'] != signed_tick & 0xffffffff or explicit['caller_return'] != '004699DE'
                or explicit['eax'] != tls['eax']):
            raise AssertionError('CRT startup reseed differs from signed16 newspaper tick input')
        if any(record['thread'] != tls['thread'] for record in observations):
            raise AssertionError('RNG initialization used different threads')
        rng_states = {}
        for stage, record in records.items():
            data = block(stage, 'crt-tls')
            metadata = record['blocks']['crt-tls']
            if (metadata['address'] != tls['tls_address'] or record['thread'] != tls['thread']
                    or struct.unpack_from('<I', data)[0] != tls['thread']):
                raise AssertionError('CRT TLS pointer/thread binding mismatch')
            globals_data = block(stage, 'globals')
            rng_states[stage] = {'game': struct.unpack_from('<I', globals_data, 0x6780)[0],
                                 'feedback_raw32': struct.unpack_from('<I', globals_data, 0x677c)[0],
                                 'crt': struct.unpack_from('<I', data, 20)[0]}
    result = {'binary_sha256': HASH, 'city_sha256': manifest['city_sha256'],
              'verified_loaded_chunk_bytes': comparisons, 'verified_misc_assignments': assignments,
              'verified_default_history_bytes': default_history_bytes,
              'verified_building_counts': 256, 'verified_graph_maxima': 16,
              'verified_bond_records': bond_count,
              'verified_label_records': 256,
              'verified_rng_initialization': rng_states is not None,
              'captured_rng_states': rng_states,
              'scope': 'original runtime load snapshots; utility outputs and scratch arithmetic not independently verified here'}
    (directory / 'verification.json').write_text(json.dumps(result, indent=2) + '\n', encoding='utf-8')
    print(json.dumps(result))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--exe', type=Path, required=True)
    parser.add_argument('--city', type=Path, required=True)
    parser.add_argument('--capture', type=Path, required=True)
    parser.add_argument('--require-rng', action='store_true')
    args = parser.parse_args()
    verify(args.exe, args.city, args.capture, args.require_rng)
