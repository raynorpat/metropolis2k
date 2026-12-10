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
    args = parser.parse_args()
    out = args.out.resolve()
    if not out.is_relative_to(Path('work/m1').resolve()):
        raise ValueError('output must remain under work/m1')
    for source in (args.exe, args.references):
        if out == source.resolve() or (out.exists() and out.samefile(source)):
            raise ValueError('output cannot overwrite an input')
    if hashlib.sha256(args.exe.read_bytes()).hexdigest() != HASH:
        raise ValueError('expected pinned original Win95 executable')
    pe = pefile.PE(str(args.exe))
    decoder = Cs(CS_ARCH_X86, CS_MODE_32)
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
            results.append({'target': f'{target:08X}', 'encoded_operand': f'{operand:08X}',
                            'ghidra_reference': ref,
                            'status': 'exported' if ref else 'needs-native-attribution'})
    report = {'exe_sha256': HASH, 'reference_sha256': hashlib.sha256(args.references.read_bytes()).hexdigest(),
              'scope': 'literal address occurrences in executable sections; no indirect-alias completeness claim',
              'operands': results}
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text(json.dumps(report, indent=2) + '\n', encoding='utf-8')
    missing = sum(row['ghidra_reference'] is None for row in results)
    print(f'Inventoried {len(results)} encoded addresses; {missing} require native attribution')


if __name__ == '__main__':
    main()
