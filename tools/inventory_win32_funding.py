"""Compare Ghidra funding references with native absolute-address operands.

This inventories direct operands, not indirect aliases or complete consumers.
Requires optional pefile/Capstone; output belongs under ignored work/m1.
"""
import argparse
import csv
import hashlib
import json
from pathlib import Path

import pefile
from capstone import Cs, CS_ARCH_X86, CS_MODE_32

HASH = '4aa2e3a2c11cea2ceb0a2475042623bdcddbbc631d4fc874bf51fadb4fd58ff0'


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--exe', type=Path, required=True)
    parser.add_argument('--references', type=Path, required=True)
    parser.add_argument('--out', type=Path, required=True)
    parser.add_argument('--survey', type=Path, action='append', default=[],
                        help='native function survey directory with listing/*.asm')
    parser.add_argument('--require-attributed', action='store_true')
    args = parser.parse_args()
    out = args.out.resolve()
    if not out.is_relative_to(Path('work/m1').resolve()):
        raise ValueError('output must remain under work/m1')
    listings = []
    for directory in args.survey:
        files = sorted((directory / 'listing').glob('*.asm'))
        if not files:
            raise ValueError(f'no native listings in survey: {directory}')
        listings.extend(files)
    for source in (args.exe, args.references, *listings):
        if out == source.resolve() or (out.exists() and out.samefile(source)):
            raise ValueError('output cannot overwrite an input')
    if hashlib.sha256(args.exe.read_bytes()).hexdigest() != HASH:
        raise ValueError('expected pinned original Win95 executable')
    pe = pefile.PE(str(args.exe))
    decoder = Cs(CS_ARCH_X86, CS_MODE_32)
    native = {}
    verified_instructions = 0
    for listing in listings:
        entry = int(listing.stem, 16)
        for line in listing.read_text(encoding='utf-8').splitlines():
            address, encoded, *_ = line.split('\t')
            site, data = int(address, 16), bytes.fromhex(encoded)
            if pe.get_data(site - 0x400000, len(data)) != data:
                raise AssertionError(f'listing bytes do not match PE: {listing}/{address}')
            instruction = next(decoder.disasm(data, site))
            if instruction.size != len(data):
                raise AssertionError(f'listing row is not one native instruction: {address}')
            verified_instructions += 1
            for target in (0x4b50cc, 0x4b2ddc):
                pattern = target.to_bytes(4, 'little')
                for offset in range(len(data) - 3):
                    if data[offset:offset + 4] != pattern:
                        continue
                    operand = site + offset
                    if operand in native and native[operand] != entry:
                        raise AssertionError(f'conflicting native function attribution: {operand:08X}')
                    native[operand] = entry
    with args.references.open(encoding='utf-8', newline='') as source:
        refs = list(csv.DictReader(source, delimiter='\t'))
    results = []
    for target in (0x4b50cc, 0x4b2ddc):
        pattern = target.to_bytes(4, 'little')
        covered = {}
        for ref in refs:
            if int(ref['target'], 16) != target:
                continue
            site = int(ref['site'], 16)
            instruction = next(decoder.disasm(pe.get_data(site - 0x400000, 16), site))
            matched = False
            for offset in range(instruction.size - 3):
                if instruction.bytes[offset:offset + 4] == pattern:
                    covered[site + offset] = ref
                    matched = True
            if not matched:
                raise AssertionError(f'reference operand does not match PE: {site:08X}/{target:08X}')
        found = set()
        for section in pe.sections:
            if not section.Characteristics & 0x20000000:
                continue
            data = section.get_data()
            for offset in range(len(data) - 3):
                if data[offset:offset + 4] == pattern:
                    found.add(0x400000 + section.VirtualAddress + offset)
        if not set(covered).issubset(found):
            raise AssertionError('export reference is outside scanned executable sections')
        for operand in sorted(found):
            ref = covered.get(operand)
            function = native.get(operand)
            if ref and ref['function'] != 'unattributed':
                original = int(ref['function'], 16)
                if function is not None and function != original:
                    raise AssertionError(f'export/native function disagreement: {operand:08X}')
                function = original
            results.append({'target': f'{target:08X}', 'encoded_operand': f'{operand:08X}',
                            'ghidra_reference': ref,
                            'native_function': f'{function:08X}' if function is not None else None,
                            'status': 'attributed' if function is not None else 'needs-native-attribution'})
    missing = sum(row['ghidra_reference'] is None for row in results)
    unattributed = sum(row['native_function'] is None for row in results)
    if args.require_attributed and unattributed:
        raise AssertionError(f'{unattributed} encoded uses lack function attribution')
    report = {'exe_sha256': HASH, 'reference_sha256': hashlib.sha256(args.references.read_bytes()).hexdigest(),
              'scope': 'literal address occurrences in executable sections; no indirect-alias completeness claim',
              'verified_listing_instructions': verified_instructions,
              'unattributed': unattributed,
              'operands': results}
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text(json.dumps(report, indent=2) + '\n', encoding='utf-8')
    print(f'Inventoried {len(results)} encoded addresses; {missing} absent from reference export; '
          f'{unattributed} lack function attribution')


if __name__ == '__main__':
    main()
