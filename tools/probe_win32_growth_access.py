"""Complete original0042B083 power and00448D3D transport-access predicates.

No calls, RNG or output substitution. Each signed-short center is tested with
independent powered cells in a5x5 neighbourhood and with unrelated XBIT bits.
Only stack writes are allowed. This does not execute the enclosing growth scan.
"""
import argparse
import hashlib
import json
import struct
from pathlib import Path
import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32, UC_HOOK_CODE, UC_HOOK_MEM_WRITE
from unicorn.x86_const import UC_X86_REG_EAX, UC_X86_REG_EIP, UC_X86_REG_ESP
from probe_win32_dispatch import HASH, put

ENTRY, END = 0x42b083, 0x42b1b2
STACK, STOP, PLANE = 0x2008000, 0x200f000, 0x3000000
TRANSPORT_PLANE = 0x3010000
COORDS = (-32768, -2, -1, 0, 1, 2, 63, 125, 126, 127, 128, 129, 32767)


def fnv(packet):
    value = 2166136261
    for byte in packet:
        value = ((value ^ byte) * 16777619) & 0xffffffff
    return value


def capture(pe):
    cpu = Uc(UC_ARCH_X86, UC_MODE_32)
    cpu.mem_map(0x400000, 0x200000)
    cpu.mem_write(0x400000, pe.get_memory_mapped_image())
    cpu.mem_map(0x2000000, 0x10000)
    cpu.mem_map(PLANE, 0x4000)
    cpu.mem_map(TRANSPORT_PLANE, 0x4000)
    for x in range(128):
        put(cpu, 0x4b3710 + x * 4, PLANE + x * 128)
    visited = set()
    initializing = False
    transport = False

    def instruction(machine, address, size, data):
        if address == STOP:
            machine.emu_stop()
        else:
            if initializing:
                allowed = 0x448baa <= address < 0x448ced or address == 0x4013c5 or 0x449e31 <= address < 0x449e43
            elif transport:
                allowed = 0x448d3d <= address < 0x448df3
            else:
                allowed = ENTRY <= address < END
            if not allowed:
                raise RuntimeError(f'growth access escaped at{address:08X}')
            visited.add(address)

    def written(machine, access, address, size, value, data):
        if not (STACK - 256 <= address <= STACK - size or initializing and 0x4b1ec0 <= address <= 0x4b1f80 - size):
            raise RuntimeError(f'growth access unexpected write{address:08X}/{size}')

    cpu.hook_add(UC_HOOK_CODE, instruction)
    cpu.hook_add(UC_HOOK_MEM_WRITE, written)
    rows = []
    for x in COORDS:
        for y in COORDS:
            packet = bytearray()
            for fill in (0, 0xbf):
                for position in range(26):
                    plane = bytearray([fill] * 16384)
                    if position < 25:
                        px, py = x + position // 5 - 2, y + position % 5 - 2
                        if 0 <= px < 128 and 0 <= py < 128:
                            plane[px * 128 + py] |= 0x40
                    cpu.mem_write(PLANE, bytes(plane))
                    observed = []
                    for stack_fill in (0, 0xa5):
                        cpu.mem_write(STACK - 256, bytes([stack_fill] * 256))
                        for offset, value in ((0, STOP), (4, x), (8, y)):
                            put(cpu, STACK + offset, value & 0xffffffff)
                        cpu.reg_write(UC_X86_REG_ESP, STACK)
                        cpu.reg_write(UC_X86_REG_EAX, 0xdeadbeef)
                        cpu.emu_start(ENTRY, STOP, count=200)
                        if cpu.reg_read(UC_X86_REG_EIP) != STOP or cpu.reg_read(UC_X86_REG_ESP) != STACK + 4:
                            raise RuntimeError('incomplete predicate or stack imbalance')
                        if bytes(cpu.mem_read(PLANE, 16384)) != plane:
                            raise RuntimeError('predicate mutated XBIT')
                        observed.append(cpu.reg_read(UC_X86_REG_EAX))
                    if observed[0] != observed[1] or observed[0] not in (0, 1):
                        raise RuntimeError('undefined predicate output')
                    packet.append(observed[0])
            rows.append(dict(x=x, y=y, results=packet.hex(), hash=fnv(packet)))
    # Run the actual initializer and point constructor, rather than supplying
    # guessed radius offsets to the transport predicate.
    initializing = True
    def reject_inactive_power():
        put(cpu, STACK, STOP)
        cpu.reg_write(UC_X86_REG_ESP, STACK)
        try:
            cpu.emu_start(ENTRY, STOP, count=200)
        except RuntimeError as error:
            if str(error) == f'growth access escaped at{ENTRY:08X}':
                return
            raise
        raise AssertionError('inactive predicate was allowed')
    reject_inactive_power()
    put(cpu, STACK, STOP)
    cpu.reg_write(UC_X86_REG_ESP, STACK)
    cpu.emu_start(0x448baa, STOP, count=200)
    if cpu.reg_read(UC_X86_REG_EIP) != STOP or cpu.reg_read(UC_X86_REG_ESP) != STACK + 4:
        raise RuntimeError('incomplete neighbourhood initializer')
    offsets = struct.unpack('<48i', bytes(cpu.mem_read(0x4b1ec0, 192)))
    initializing, transport = False, True
    reject_inactive_power()
    for x in range(128):
        put(cpu, 0x4b50f0 + x * 4, TRANSPORT_PLANE + x * 128)
    transport_rows = []
    # Exhaustive tile IDs at an interior center, and all boundary centers with
    # rejected/accepted IDs. Include radius3 and cells outside the native24.
    centers = [(63, 63, tile) for tile in range(256)]
    centers += [(x, y, tile) for x in COORDS for y in COORDS for tile in (0, 0x1d, 0xe9)]
    for x, y, tile in centers:
        packet = bytearray()
        for position in range(50):
            plane = bytearray(16384)
            if position < 49:
                # Match the signed16 addition performed before native bounds.
                px = (x + position // 7 - 3 + 32768) % 65536 - 32768
                py = (y + position % 7 - 3 + 32768) % 65536 - 32768
                if 0 <= px < 128 and 0 <= py < 128:
                    plane[px * 128 + py] = tile
            cpu.mem_write(TRANSPORT_PLANE, bytes(plane))
            observed = []
            for stack_fill in (0, 0xa5):
                cpu.mem_write(STACK - 256, bytes([stack_fill] * 256))
                for offset, value in ((0, STOP), (4, x), (8, y)):
                    put(cpu, STACK + offset, value & 0xffffffff)
                cpu.reg_write(UC_X86_REG_ESP, STACK)
                cpu.reg_write(UC_X86_REG_EAX, 0xdeadbeef)
                cpu.emu_start(0x448d3d, STOP, count=2000)
                if cpu.reg_read(UC_X86_REG_EIP) != STOP or cpu.reg_read(UC_X86_REG_ESP) != STACK + 4:
                    raise RuntimeError('incomplete transport predicate')
                if bytes(cpu.mem_read(TRANSPORT_PLANE, 16384)) != plane:
                    raise RuntimeError('transport predicate mutated XBLD')
                observed.append(cpu.reg_read(UC_X86_REG_EAX))
            if observed[0] != observed[1] or observed[0] not in (0, 1):
                raise RuntimeError('undefined transport output')
            packet.append(observed[0])
        transport_rows.append(dict(x=x, y=y, tile=tile, results=packet.hex(), hash=fnv(packet)))
    return rows, transport_rows, offsets, len(visited)


def run(exe, out):
    exe, out = exe.resolve(), out.resolve()
    root = Path('work/m1').resolve()
    targets = [out / 'growth-access.json', out / 'growth_access_expected.h']
    if not out.is_relative_to(root) or any(not p.resolve().is_relative_to(root) or p.is_symlink() or (p.exists() and p.stat().st_nlink != 1) or p == exe or (p.exists() and p.samefile(exe)) for p in targets):
        raise ValueError('unaliased output must stay under work/m1')
    raw = exe.read_bytes()
    if hashlib.sha256(raw).hexdigest() != HASH:
        raise ValueError('unsupported executable SHA256')
    rows, transport, offsets, instructions = capture(pefile.PE(data=raw))
    out.mkdir(parents=True, exist_ok=True)
    targets[0].write_text(json.dumps(dict(exe_sha256=HASH, scope=__doc__, cases=rows, transport=transport, offsets=offsets, unique_instructions=instructions), indent=2) + '\n', encoding='utf-8')
    header = '// Generated by probe_win32_growth_access.py; complete original0042B083 and00448D3D.\n#pragma once\n'
    header += 'inline constexpr short growthAccessCoordinates[]={' + ','.join(map(str, COORDS)) + '};\n'
    header += 'inline constexpr unsigned growthAccessHashes[]={' + ','.join(hex(r['hash']) + 'u' for r in rows) + '};\n'
    header += 'struct GrowthTransportReference{short x,y;unsigned tile,hash;};\n'
    header += 'inline constexpr GrowthTransportReference growthTransportReferences[]={'+','.join('{'+f'{r["x"]},{r["y"]},{r["tile"]},{hex(r["hash"])}u'+'}' for r in transport)+'};\n'
    targets[1].write_text(header, encoding='utf-8')
    print(f'{len(rows)*52} power and{len(transport)*50} transport cases,two stack fills,{instructions} unique instructions')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--exe', type=Path, required=True)
    parser.add_argument('--out', type=Path, required=True)
    args = parser.parse_args()
    run(args.exe, args.out)
