"""Lay the 68k CODE segments of a classic Mac app into one flat image for Ghidra.

A classic Mac application floats in memory: its code is in separate CODE
resources, calls between them go through an A5-relative jump table described by
CODE 0, and its globals sit at negative offsets from A5.  This script fixes a
layout a decompiler can resolve:

    0x00010000 - below_a5 .. 0x00010000   globals (negative A5 offsets)
    0x00010000 + jump_table_off + 8*i     jump-table entry i, rewritten as JMP <target>.L,
                                           which is what the Segment Loader does once the
                                           segment is resident
    0x00100000 + id * 0x10000             CODE resource <id>, id >= 1

CODE 0 layout, per macrecomp tools/scan_traps.py and resource_dasm
ResourceFile.cc: 16-byte header, then 8-byte entries
(routine_off, $3F3C, segment, $A9F0).  The routine sits at segment start +
routine_off + 4.
"""
from __future__ import annotations

import argparse
import json
import re
import struct
from pathlib import Path

A5 = 0x00010000
CODE_BASE = 0x00100000
CODE_SPACING = 0x00010000
ROUTINE_BIAS = 4          # resource_dasm: "need to add 4 to this apparently"
PUSH_IMM = 0x3F3C         # MOVE.W #imm,-(SP)
LOAD_SEG = 0xA9F0         # _LoadSeg
JMP_ABS_L = b"\x4E\xF9"
MIN_STRING = 6


def parse_code0(data: bytes) -> dict:
    """Decode the CODE 0 header and its jump table."""
    above, below, table_len, table_off = struct.unpack_from(">IIII", data, 0)
    body = data[16:]
    entries = []
    for i in range(0, min(table_len, len(body)) - 7, 8):
        offset, push, segment, trap = struct.unpack_from(">HHHH", body, i)
        if push == PUSH_IMM and trap == LOAD_SEG:
            entries.append({"index": i // 8, "a5_offset": table_off + i, "segment": segment, "routine_off": offset})
    return {"above_a5": above, "below_a5": below, "jump_table_len": table_len,
            "jump_table_off": table_off, "entries": entries}


def find_strings(data: bytes, base: int) -> list[dict]:
    """ASCII runs of MIN_STRING or more bytes, each with its address."""
    return [{"addr": base + m.start(), "text": m.group().decode("ascii")}
            for m in re.finditer(rb"[\x20-\x7E]{%d,}" % MIN_STRING, data)]


def load_segments(code_dir: Path) -> dict[int, bytes]:
    files = {}
    for path in code_dir.glob("CODE_*.bin"):
        match = re.fullmatch(r"CODE_(\d+)\.bin", path.name)
        if match:
            files[int(match.group(1))] = path.read_bytes()
    return files


def build(code_dir: Path, image_out: Path, map_out: Path, strings_out: Path, tsv_out: Path) -> dict:
    """Write the flat image, the segment map (JSON and TSV) and the string list; return the map."""
    files = load_segments(code_dir)
    if 0 not in files or not any(sid >= 1 for sid in files):
        raise SystemExit(f"need CODE_0.bin and at least one CODE_N.bin in {code_dir}")
    code0 = parse_code0(files[0])
    segments = {sid: {"base": CODE_BASE + sid * CODE_SPACING, "size": len(data)}
                for sid, data in sorted(files.items()) if sid >= 1}
    end = max(seg["base"] + seg["size"] for seg in segments.values())
    flat = bytearray(end)
    strings = []
    for sid, seg in segments.items():
        data = files[sid]
        flat[seg["base"]:seg["base"] + len(data)] = data
        for found in find_strings(data, seg["base"]):
            strings.append({"addr": found["addr"], "text": found["text"], "segment": sid})
    for entry in code0["entries"]:
        entry["stub_addr"] = A5 + entry["a5_offset"]
        segment = segments.get(entry["segment"])
        entry["target"] = None if segment is None else segment["base"] + entry["routine_off"] + ROUTINE_BIAS
        if entry["target"] is not None and entry["stub_addr"] + 8 <= end:
            flat[entry["stub_addr"]:entry["stub_addr"] + 8] = JMP_ABS_L + struct.pack(">I", entry["target"]) + b"\x00\x00"
    plan = {"a5": A5, "globals_low": A5 - code0["below_a5"], "above_a5": code0["above_a5"],
            "below_a5": code0["below_a5"], "jump_table_off": code0["jump_table_off"],
            "segments": segments, "entries": code0["entries"], "strings": len(strings)}
    # Plain-text copy of the layout for the Ghidra script, so it needs no JSON library.
    tsv = [f"a5\t{A5:#x}", f"range\t{min(s['base'] for s in segments.values()):#x}\t{end - 1:#x}"]
    for entry in code0["entries"]:
        target = "-" if entry["target"] is None else f"{entry['target']:#x}"
        tsv.append(f"entry\t{entry['stub_addr']:#x}\t{target}")
    for out in (image_out, map_out, strings_out, tsv_out):
        out.parent.mkdir(parents=True, exist_ok=True)
    image_out.write_bytes(flat)
    map_out.write_text(json.dumps(plan, indent=2), encoding="utf-8")
    strings_out.write_text(json.dumps(strings, indent=2), encoding="utf-8")
    tsv_out.write_text("\n".join(tsv) + "\n", encoding="utf-8")
    return plan


def main(argv=None) -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("code_dir", type=Path, help="directory holding CODE_*.bin from resfork.py dump")
    parser.add_argument("--image", type=Path, default=Path("work/ghidra/sc2k_68k.bin"))
    parser.add_argument("--map", type=Path, default=Path("reports/segments.json"))
    parser.add_argument("--strings", type=Path, default=Path("reports/strings.json"))
    parser.add_argument("--tsv", type=Path, default=Path("reports/segments.tsv"))
    args = parser.parse_args(argv)
    plan = build(args.code_dir, args.image, args.map, args.strings, args.tsv)
    print(f"{len(plan['segments'])} code segments, {len(plan['entries'])} jump-table entries, "
          f"{plan['strings']} strings, image {args.image.stat().st_size:#x} bytes")
    for entry in plan["entries"]:
        target = "no such segment" if entry["target"] is None else f"{entry['target']:#x}"
        print(f"  entry {entry['index']:3d}: A5+{entry['a5_offset']:#06x} -> CODE {entry['segment']}+{entry['routine_off']:#06x} -> {target}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
