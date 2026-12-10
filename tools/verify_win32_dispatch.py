"""Verify private native dispatcher entry/return captures, without pass stubs."""

import argparse
import hashlib
import json
from pathlib import Path
import struct

import pefile

from capture_win32_load import DISPATCH_ENTRY, DISPATCH_RETURN, PLANES
from verify_win32_load import verify as verify_load
from probe_win32_simulation import decay


def verify(exe, city, directory):
    verify_load(exe, city, directory, require_rng=True)
    manifest = json.loads((directory / 'runtime-load.json').read_text())
    count = manifest.get('dispatch_requested_steps', 0)
    records = manifest.get('dispatch_records', [])
    if not isinstance(count, int) or not 1 <= count <= 400 or len(records) != count * 2:
        raise ValueError('incomplete native dispatch capture')
    delta = int(manifest['runtime_image_base'], 16) - 0x400000

    def block(record, name):
        metadata = record['blocks'].get(name)
        if metadata is None:
            raise ValueError(f'required dispatch block missing: {name}')
        data = (directory / record['stage'] / (name + '.bin')).read_bytes()
        if len(data) != metadata['size'] or hashlib.sha256(data).hexdigest() != metadata['sha256']:
            raise ValueError('dispatch block identity mismatch')
        address = int(metadata['address'], 16)
        if name == 'globals':
            if address != 0x4b0000 + delta or len(data) != 0x8000:
                raise ValueError('unexpected dispatcher globals binding')
        elif name == 'crt-tls':
            tls = next(item for item in manifest['rng_observations'] if item['kind'] == 'crt-tls-first-return')
            if (address != int(tls['tls_address'], 16) or len(data) != 112
                    or record['thread'] != tls['thread'] or struct.unpack_from('<I', data)[0] != record['thread']):
                raise ValueError('unexpected dispatcher TLS binding')
        else:
            slot, size = PLANES[name]
            pointer = struct.unpack_from('<I', block(record, 'globals'), slot - 0x4b0000)[0]
            if address != pointer or len(data) != size:
                raise ValueError('unexpected dispatcher plane binding')
        return data

    def state(record):
        data = block(record, 'globals')
        actual = {'steps': struct.unpack_from('<i', data, 0x3a04)[0],
                  'month': struct.unpack_from('<h', data, 0x3c1c)[0],
                  'season': struct.unpack_from('<h', data, 0x3fe8)[0],
                  'elapsed_years': struct.unpack_from('<h', data, 0x3c20)[0]}
        if any(record[key] != value for key, value in actual.items()):
            raise ValueError('dispatch scalar metadata differs from captured bytes')
        return actual

    def rng(record):
        data = block(record, 'globals')
        return (struct.unpack_from('<I', data, 0x6780)[0],
                struct.unpack_from('<I', data, 0x677c)[0],
                struct.unpack_from('<I', block(record, 'crt-tls'), 20)[0])

    loaded = (directory / 'demo-open-loaded' / 'globals.bin').read_bytes()
    previous = struct.unpack_from('<i', loaded, 0x3a04)[0]
    phases, month_boundaries, year_boundaries = set(), [], []
    traffic_checks = counter_checks = settlement_checks = 0
    pe = pefile.PE(str(exe))
    divisors = struct.unpack('<16h', pe.get_data(0x4d1d40 - 0x400000, 32))
    for index in range(count):
        before, after = records[index * 2:index * 2 + 2]
        for record, suffix, site in ((before, 'before', DISPATCH_ENTRY), (after, 'after', DISPATCH_RETURN)):
            if (record['stage'] != f'dispatch-{index + 1:04d}-{suffix}'
                    or record['site'] != f'{site:08X}' or int(record['runtime_site'], 16) != site + delta):
                raise ValueError('unexpected dispatcher stage/site')
            for name in record['blocks']:
                block(record, name)
        a, b = state(before), state(after)
        if before['thread'] != after['thread'] or a['steps'] != previous or b['steps'] != previous + 1:
            raise AssertionError('native dispatcher step continuity mismatch')
        if b['steps'] < 0:
            raise ValueError('negative native step input is outside this reference contract')
        month = b['steps'] // 25 % 12
        if (b['month'], b['season'], b['elapsed_years']) != (month, ((month + 1) % 12) // 3, b['steps'] // 300):
            raise AssertionError('native dispatcher calendar mismatch')
        phase = b['steps'] % 25
        phases.add(phase)
        if a['steps'] // 25 != b['steps'] // 25:
            month_boundaries.append([a['steps'], b['steps']])
        if a['steps'] // 300 != b['steps'] // 300:
            year_boundaries.append([a['steps'], b['steps']])
        if phase == 0:
            if block(after, 'scan-totals') != bytes(32):
                raise AssertionError('native phase-zero accumulators were not cleared')
            counter_checks += 1
            before_globals = block(before, 'globals')
            latch = struct.unpack_from('<i', before_globals, 0x392c)[0]
            auto_budget = struct.unpack_from('<i', before_globals, 0x50b0)[0]
            if month == 0 and latch and auto_budget:
                accounts = block(before, 'accounts')
                change = 0
                for account, factor in enumerate(divisors):
                    numerator = struct.unpack_from('<i', accounts, account * 112 + 104)[0]
                    denominator = factor * 12
                    if denominator:
                        quotient = abs(numerator) // abs(denominator)
                        change += -quotient if (numerator < 0) != (denominator < 0) else quotient
                cash = struct.unpack_from('<i', before_globals, 0x3044)[0]
                expected_cash = (cash + change) & 0xffffffff
                after_globals = block(after, 'globals')
                if (struct.unpack_from('<I', after_globals, 0x3044)[0] != expected_cash
                        or struct.unpack_from('<i', after_globals, 0x392c)[0] != 0):
                    raise AssertionError('native automatic January settlement mismatch')
                settlement_checks += 1
        if phase == 19:
            expected = bytes(value - value // 4 for value in block(before, 'XTRF'))
            total = struct.unpack_from('<I', block(after, 'globals'), 0x52f4)[0]
            if block(after, 'XTRF') != expected or total != sum(expected):
                raise AssertionError('live native traffic decay mismatch')
            if rng(before) != rng(after):
                raise AssertionError('native phase19 changed an RNG stream')
            first = decay(pe, block(before, 'XTRF'), rng(before)[:2])
            second = decay(pe, block(before, 'XTRF'), rng(before)[:2])
            if (first != second or first['output_sha256'] != hashlib.sha256(block(after, 'XTRF')).hexdigest()
                    or first['total'] != total):
                raise AssertionError('isolated native replay differs from live phase19 output')
            traffic_checks += 1
        previous = b['steps']
    result = {'binary_sha256': manifest['binary_sha256'], 'city_sha256': manifest['city_sha256'],
              'verified_native_steps': count, 'phases': sorted(phases),
              'month_boundaries': month_boundaries, 'year_boundaries': year_boundaries,
              'verified_traffic_passes': traffic_checks, 'verified_counter_resets': counter_checks,
              'verified_automatic_january_settlements': settlement_checks,
              'scope': 'native calendar/continuity, phase0 reset, automatic January cash settlement and phase19 bytes/total/RNG; other pass arithmetic observed but not independently verified'}
    (directory / 'dispatch-verification.json').write_text(json.dumps(result, indent=2) + '\n', encoding='utf-8')
    print(json.dumps(result))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--exe', type=Path, required=True)
    parser.add_argument('--city', type=Path, required=True)
    parser.add_argument('--capture', type=Path, required=True)
    args = parser.parse_args()
    verify(args.exe, args.city, args.capture)
