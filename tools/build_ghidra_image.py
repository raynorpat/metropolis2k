"""Lay the 68k CODE segments of a classic Mac app into one flat image for Ghidra.

A classic Mac application floats in memory: its code is in separate CODE
resources, calls between them go through an A5-relative jump table described by
CODE 0, and its globals sit at negative offsets from A5.  This script fixes a
layout a decompiler can resolve:

    0x00000904                           CurrentA5, the low-memory pointer to A5
    0x00010000 - below_a5 .. 0x00010000   globals below A5 (BSS, left zero)
    0x00010000 + jump_table_off + 8*i     loaded slot i: [segment:2][4E F9:2][target:4],
                                           the segment word, JMP absolute long and the
                                           routine the Segment Loader would enter
    0x00100000 + id * 0x10000             CODE resource <id>, id >= 1

The slot is 8 bytes because that is how the Segment Loader expands a jump-table
entry: callers do `JSR $42(A5)` into the `4E F9 <target>` at slot+2, while code
that only wants the address does `MOVEA.L $6C(A5),A0` and reads the target long
at slot+4.

CODE 0 layout, per macrecomp tools/scan_traps.py and resource_dasm
ResourceFile.cc: 16-byte header, then 8-byte entries
(routine_off, $3F3C, segment, $A9F0).  The routine sits at segment start +
routine_off + 4.

The Segment Loader also relocates calls that name a jump-table entry by A5:
the CODE resources encode `jsr $22.l` for the stub at A5+0x22.  This script
decodes each segment with Capstone and rewrites those absolute operands to
A5+operand, so the flat image calls the loaded slot instead of low memory.
"""
from __future__ import annotations

import argparse
import json
import re
import struct
from pathlib import Path

import capstone

A5 = 0x00010000
CODE_BASE = 0x00100000
CODE_SPACING = 0x00010000
ROUTINE_BIAS = 4          # resource_dasm: "need to add 4 to this apparently"
PUSH_IMM = 0x3F3C         # MOVE.W #imm,-(SP)
LOAD_SEG = 0xA9F0         # _LoadSeg
JMP_ABS_L = b"\x4E\xF9"
JSR_ABS_L = b"\x4E\xB9"
MIN_STRING = 6
CURRENT_A5 = 0x00000904   # low-memory CurrentA5
LOADED_FORMAT = "[segment:2][4EF9:2][target:4]"
A5_RELOCATION = ("CREL word bit 0 selects the base (0 = A5 world, 1 = A4 string pool); "
                 "(word & 0xFFFE) is the even 32-bit slot offset, and A5 is added modulo "
                 "2^32; A4 entries are counted but not applied")
TOKENS = ("FORM", "SCDH", "CNAM", "XTER", "ALTM", "PICT", "TMPL", "SCEN")


def fail(message: str):
    raise SystemExit(f"build_ghidra_image: {message}")


def parse_code0(data: bytes) -> dict:
    """Decode and validate the CODE 0 header and its jump table."""
    if len(data) < 16:
        fail(f"CODE 0 is {len(data)} bytes, need at least 16")
    above, below, table_len, table_off = struct.unpack_from(">IIII", data, 0)
    if table_len % 8:
        fail(f"CODE 0 jump_table_len {table_len:#x} is not a multiple of 8")
    if 16 + table_len > len(data):
        fail(f"CODE 0 jump table {table_len:#x} bytes runs past the end of the resource")
    if table_off + table_len > above:
        fail(f"CODE 0 jump table {table_off:#x}+{table_len:#x} runs past above_a5 {above:#x}")
    body = data[16:]
    entries = []
    for i in range(0, table_len, 8):
        offset, push, segment, trap = struct.unpack_from(">HHHH", body, i)
        if push == PUSH_IMM and trap == LOAD_SEG:
            entries.append({"index": i // 8, "a5_offset": table_off + i, "segment": segment, "routine_off": offset})
    if len(entries) != table_len // 8:
        fail(f"CODE 0 jump table has {len(entries)} well-formed entries, expected {table_len // 8}")
    return {"above_a5": above, "below_a5": below, "jump_table_len": table_len,
            "jump_table_off": table_off, "entries": entries}


def find_strings(data: bytes, base: int) -> list[dict]:
    """ASCII runs of MIN_STRING or more bytes, each with its address and length."""
    return [{"addr": base + m.start(), "text": m.group().decode("ascii"), "length": len(m.group())}
            for m in re.finditer(rb"[\x20-\x7E]{%d,}" % MIN_STRING, data)]


def find_tokens(data: dict[int, bytes], tokens=TOKENS) -> list[dict]:
    """Every occurrence of each 4-character token in every segment.

    `data` maps segment id to resource bytes.  Each hit records its address,
    segment, offset and the up-to-4 bytes before it, which separates a string
    pointer (`SCDH` after `00 00 00 00`) from an instruction immediate
    (`FORM` after `2D 7C`).
    """
    found = []
    for sid, blob in sorted(data.items()):
        if sid == 0:
            continue
        base = CODE_BASE + sid * CODE_SPACING
        for token in tokens:
            needle = token.encode("ascii")
            start = 0
            while True:
                pos = blob.find(needle, start)
                if pos < 0:
                    break
                found.append({"token": token, "addr": base + pos, "segment": sid,
                              "offset": pos, "context": blob[max(0, pos - 4):pos].hex(" ")})
                start = pos + 1
    found.sort(key=lambda hit: (hit["addr"], hit["token"]))
    return found


def load_segments(code_dir: Path) -> dict[int, bytes]:
    files = {}
    names = {}
    for path in sorted(code_dir.glob("CODE_*.bin")):
        match = re.fullmatch(r"CODE_(\d+)\.bin", path.name)
        if not match:
            continue
        sid = int(match.group(1))
        if sid in files:
            fail(f"duplicate CODE id {sid}: {names[sid]} and {path.name}")
        files[sid] = path.read_bytes()
        names[sid] = path.name
    return files


def write_json(path: Path, payload) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(payload, indent=2) + "\n", encoding="utf-8", newline="\n")


def write_slot(flat: bytearray, slot_addr: int, loaded: bytes) -> None:
    """Write a loaded jump-table slot, refusing to grow the image buffer."""
    if slot_addr + len(loaded) > len(flat):
        fail(f"slot {slot_addr:#x} runs past the {len(flat):#x}-byte image")
    flat[slot_addr:slot_addr + len(loaded)] = loaded


def apply_crel(code_dir: Path, files: dict[int, bytes], segments: dict[int, dict]):
    """Apply CREL_<id> to CODE <id>.

    A CREL resource is a flat array of 16-bit words.  Bit 0 selects the base
    (0 = A5 world, 1 = A4 string pool); the remaining bits are an even offset
    whose 32-bit slot gets that base added at load.  The A4 string pool is not
    part of the flat image, so those entries are counted and left unchanged.
    """
    out = dict(files)
    entries = {}
    relocated = {}
    a4_entries = {}
    for sid in sorted(segments):
        path = code_dir / f"CREL_{sid}.bin"
        if not path.exists():
            continue
        raw = path.read_bytes()
        if len(raw) % 2:
            fail(f"CREL {sid} is {len(raw)} bytes, not a whole number of 16-bit words")
        data = bytearray(out[sid])
        words = struct.unpack(f">{len(raw) // 2}H", raw)
        n_relocated = 0
        n_a4 = 0
        for word in words:
            offset = word & 0xFFFE
            if offset + 4 > len(data):
                fail(f"CREL {sid} offset {offset:#x} + 4 is past the end of CODE {sid} "
                     f"({len(data):#x} bytes)")
            if word & 1:
                n_a4 += 1
                continue
            value = struct.unpack_from(">I", data, offset)[0]
            struct.pack_into(">I", data, offset, (value + A5) & 0xFFFFFFFF)
            n_relocated += 1
        out[sid] = bytes(data)
        entries[sid] = len(words)
        relocated[sid] = n_relocated
        a4_entries[sid] = n_a4
    return out, entries, relocated, a4_entries


def drel_metadata(code_dir: Path):
    """DREL_0 exists (it relocates DATA_0), but the flat image has no DATA image."""
    path = code_dir / "DREL_0.bin"
    if not path.exists():
        return False, 0
    raw = path.read_bytes()
    if len(raw) % 2:
        fail(f"DREL 0 is {len(raw)} bytes, not a whole number of 16-bit words")
    return True, len(raw) // 2


def verify_relocations(files: dict[int, bytes], segments: dict[int, dict],
                       jmp_offsets: set[int]) -> None:
    """Fail if an absolute call or below-A5 operand was missed by CREL.

    Capstone is a verifier here, not a mutator.  Only absolute operands are
    checked: `op.type == 3` with `mem.disp == 0` is an absolute memory operand,
    while A5/A6-relative operands carry a displacement.  The linear sweep can
    lose alignment after inline data, so a validated resync also checks raw
    `4E B9`/`4E F9` six-byte calls that Capstone did not reach.
    """
    decoder = capstone.Cs(capstone.CS_ARCH_M68K,
                          capstone.CS_MODE_BIG_ENDIAN | capstone.CS_MODE_M68K_000)
    decoder.skipdata = True
    decoder.detail = True
    for sid in sorted(segments):
        data = files[sid]
        for insn in decoder.disasm(data, 0):
            if insn.id == 0:
                continue
            if insn.mnemonic in ("jsr", "jmp") and insn.size == 6 and insn.operands:
                value = getattr(insn.operands[0], "imm", None)
                if value in jmp_offsets:
                    fail(f"CREL did not relocate call operand {value:#x} at "
                         f"CODE {sid}+{insn.address:#x}")
            for op in insn.operands:
                if op.type == 3 and getattr(op, "mem", None) is not None and op.mem.disp == 0:
                    value = getattr(op, "imm", None)
                    if value is not None and 0xFFFF8F92 <= value <= 0xFFFFFFFF:
                        fail(f"CREL did not relocate A5 operand {value:#x} at "
                             f"CODE {sid}+{insn.address:#x}")
        for offset in range(len(data) - 5):
            if data[offset:offset + 2] not in (JSR_ABS_L, JMP_ABS_L):
                continue
            insns = list(decoder.disasm(data[offset:offset + 6], offset))
            if len(insns) != 1 or insns[0].size != 6 or insns[0].mnemonic not in ("jsr", "jmp"):
                continue
            value = getattr(insns[0].operands[0], "imm", None) if insns[0].operands else None
            if value in jmp_offsets:
                fail(f"CREL did not relocate call operand {value:#x} at "
                     f"CODE {sid}+{offset:#x}")


def build(code_dir: Path, image_out: Path, map_out: Path, strings_out: Path,
          tsv_out: Path, tokens_out: Path, require_relocations: bool = False) -> dict:
    """Write the flat image, layout reports and string/token lists; return the map."""
    files = load_segments(code_dir)
    if 0 not in files:
        fail(f"need CODE_0.bin in {code_dir}")
    if not any(sid >= 1 for sid in files):
        fail(f"need at least one CODE_N.bin in {code_dir}")
    code0 = parse_code0(files[0])
    if A5 + code0["above_a5"] > CODE_BASE:
        fail(f"A5 world {A5:#x}+{code0['above_a5']:#x} overlaps CODE_BASE {CODE_BASE:#x}")
    for sid, data in sorted(files.items()):
        if sid == 0:
            continue
        if len(data) < ROUTINE_BIAS + 2:
            fail(f"CODE {sid} is {len(data)} bytes, too short for a segment header")
        if struct.unpack_from(">H", data, 0)[0] == 0xFFFF:
            fail(f"CODE {sid}: far-model CODE is not supported")
        if len(data) > CODE_SPACING:
            fail(f"CODE {sid} is {len(data):#x} bytes, larger than CODE_SPACING {CODE_SPACING:#x}")
    segments = {sid: {"base": CODE_BASE + sid * CODE_SPACING, "size": len(data)}
                for sid, data in sorted(files.items()) if sid >= 1}
    end = max(seg["base"] + seg["size"] for seg in segments.values())
    for entry in code0["entries"]:
        segment = segments.get(entry["segment"])
        if segment is None:
            fail(f"entry {entry['index']} names CODE {entry['segment']}, which is absent")
        data = files[entry["segment"]]
        if entry["routine_off"] + ROUTINE_BIAS >= len(data):
            fail(f"entry {entry['index']}: routine offset {entry['routine_off']:#x} + {ROUTINE_BIAS} "
                 f"is past the end of CODE {entry['segment']} ({len(data):#x} bytes)")
        target = segment["base"] + entry["routine_off"] + ROUTINE_BIAS
        if target + 2 > segment["base"] + segment["size"]:
            fail(f"routine at {target:#x} leaves fewer than 2 bytes in CODE {entry['segment']}")
        entry["slot_addr"] = A5 + entry["a5_offset"]
        entry["jmp_addr"] = entry["slot_addr"] + 2
        entry["target"] = target
        loaded = struct.pack(">H", entry["segment"]) + JMP_ABS_L + struct.pack(">I", target)
        entry["loaded"] = loaded.hex()

    jmp_offsets = {entry["jmp_addr"] - A5: entry["index"] for entry in code0["entries"]}
    relocated_files, crel_entries, crel_relocated, crel_a4 = apply_crel(
        code_dir, files, segments)
    drel_present, drel_entries = drel_metadata(code_dir)
    total_entries = sum(crel_entries.values())
    total_relocated = sum(crel_relocated.values())
    total_a4 = sum(crel_a4.values())
    if require_relocations and total_relocated == 0:
        fail("no A5 CREL relocations applied; the relocation data no longer matches this binary")
    verify_relocations(relocated_files, segments, set(jmp_offsets))

    flat = bytearray(end)
    flat[CURRENT_A5:CURRENT_A5 + 4] = struct.pack(">I", A5)
    for sid, seg in segments.items():
        data = relocated_files[sid]
        flat[seg["base"]:seg["base"] + len(data)] = data
    strings = []
    for sid, seg in segments.items():
        for found in find_strings(relocated_files[sid], seg["base"]):
            strings.append({"addr": found["addr"], "text": found["text"],
                            "length": found["length"], "segment": sid})
    tokens = find_tokens(relocated_files)
    for entry in code0["entries"]:
        write_slot(flat, entry["slot_addr"], bytes.fromhex(entry["loaded"]))
    plan = {"a5": A5, "current_a5_addr": CURRENT_A5,
            "globals_low": A5 - code0["below_a5"], "above_a5": code0["above_a5"],
            "below_a5": code0["below_a5"], "jump_table_off": code0["jump_table_off"],
            "jump_table_len": code0["jump_table_len"],
            "routine_bias": ROUTINE_BIAS, "code_base": CODE_BASE,
            "code_spacing": CODE_SPACING, "min_string": MIN_STRING,
            "loaded_format": LOADED_FORMAT, "a5_relocation": A5_RELOCATION,
            "crel_entries": {"total": total_entries, "per_segment": crel_entries},
            "crel_relocated": {"total": total_relocated, "per_segment": crel_relocated},
            "crel_a4_entries": {"total": total_a4, "per_segment": crel_a4},
            "drel_present": drel_present, "drel_entries": drel_entries,
            "segments": segments, "entries": code0["entries"],
            "strings": len(strings), "tokens": len(tokens)}
    # Plain-text copy of the layout for the Ghidra script, so it needs no JSON library.
    tsv = [f"a5\t{A5:#x}",
           f"range\t{min(s['base'] for s in segments.values()):#x}\t{end - 1:#x}"]
    for entry in code0["entries"]:
        tsv.append(f"entry\t{entry['slot_addr']:#x}\t{entry['jmp_addr']:#x}\t{entry['target']:#x}")
    for out in (image_out, map_out, strings_out, tsv_out, tokens_out):
        out.parent.mkdir(parents=True, exist_ok=True)
    image_out.write_bytes(flat)
    write_json(map_out, plan)
    write_json(strings_out, strings)
    write_json(tokens_out, tokens)
    tsv_out.write_text("\n".join(tsv) + "\n", encoding="utf-8", newline="\n")
    return plan


def main(argv=None) -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("code_dir", type=Path, help="directory holding CODE_*.bin from resfork.py dump")
    parser.add_argument("--image", type=Path, default=Path("work/ghidra/sc2k_68k.bin"))
    parser.add_argument("--map", type=Path, default=Path("reports/segments.json"))
    parser.add_argument("--strings", type=Path, default=Path("reports/strings.json"))
    parser.add_argument("--tokens", type=Path, default=Path("reports/tokens.json"))
    parser.add_argument("--tsv", type=Path, default=Path("reports/segments.tsv"))
    args = parser.parse_args(argv)
    plan = build(args.code_dir, args.image, args.map, args.strings, args.tsv, args.tokens,
                 require_relocations=True)
    print(f"{len(plan['segments'])} code segments, {len(plan['entries'])} jump-table entries, "
          f"{plan['crel_relocated']['total']} A5 CREL relocations "
          f"({plan['crel_entries']['total']} entries, {plan['crel_a4_entries']['total']} A4), "
          f"{plan['strings']} strings, {plan['tokens']} token hits, "
          f"image {args.image.stat().st_size:#x} bytes")
    for sid in sorted(plan["crel_entries"]["per_segment"]):
        print(f"  CODE {sid}: {plan['crel_relocated']['per_segment'][sid]} A5, "
              f"{plan['crel_a4_entries']['per_segment'][sid]} A4 of "
              f"{plan['crel_entries']['per_segment'][sid]} CREL entries")
    for entry in plan["entries"]:
        print(f"  entry {entry['index']:3d}: slot {entry['slot_addr']:#08x} jmp {entry['jmp_addr']:#08x} "
              f"-> CODE {entry['segment']}+{entry['routine_off']:#06x} -> {entry['target']:#x}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
