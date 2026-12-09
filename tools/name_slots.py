#!/usr/bin/env python3
"""Find 8-byte function name slots that follow a 68k epilogue.

Classic Mac compilers emit a short name after a function's final ``UNLK;RTS``
(``4E 5E 4E 75``) or ``RTS`` (``4E 75``).  In this binary the slot is a fixed
8-byte field starting 4 bytes after the epilogue start, which skips the
epilogue itself and, for a bare ``RTS``, the two alignment bytes that follow
it.  The field is space padded or NUL terminated.

The scanner maps a slot to the function whose body ends at that epilogue.  The
function list is ``work/decomp/sc2k_68k.bin/index.tsv`` (exported functions)
plus ``reports/decomp_failures.tsv`` (functions that were not exported), and a
function's range runs to the next entry.  A slot is left ``unmapped`` when no
entry covers it, when the slot overlaps the next entry, or when a ``LINK A6``
prologue sits between the candidate entry and the epilogue: that is evidence
of an unlisted function, so the epilogue is not the candidate's end.

Output columns (tab separated):
    slot_addr  function_entry  slot_text  segment  epilogue  mapped  note
"""
from __future__ import annotations

import argparse
import bisect
import re
import sys
from pathlib import Path

CODE_BASE = 0x00100000
CODE_SPACING = 0x00010000
SLOT_BIAS = 4            # slot starts four bytes after the epilogue start
SLOT_BYTES = 8           # fixed-width name field
MIN_TEXT = 4
MAX_TEXT = 12
ALLOWED = set("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_ ")
EPILOGUES = ((b"\x4e\x5e\x4e\x75", "unlk_rts"), (b"\x4e\x75", "rts"))
HEADER = "slot_addr\tfunction_entry\tslot_text\tsegment\tepilogue\tmapped\tnote"
CODE_NAME = re.compile(r"CODE_(\d+)\.bin$")


def slot_text(data: bytes, start: int) -> str | None:
    """Decode a conservative name field or return None if it is not one."""
    raw = data[start:start + SLOT_BYTES]
    if len(raw) < MIN_TEXT:
        return None
    nul = raw.find(b"\x00")
    if nul >= 0:
        raw = raw[:nul]
    text = raw.decode("latin-1").rstrip(" ")
    if not (MIN_TEXT <= len(text) <= MAX_TEXT):
        return None
    if any(ch not in ALLOWED for ch in text):
        return None
    alnum = sum(1 for ch in text if ch.isalnum())
    if alnum < MIN_TEXT or alnum * 2 < len(text):
        return None
    return text


def find_epilogues(data: bytes):
    """Yield (offset, kind) for every non-overlapping epilogue match."""
    pattern = b"|".join(re.escape(raw) for raw, _ in EPILOGUES)
    kinds = {raw: kind for raw, kind in EPILOGUES}
    for match in re.finditer(pattern, data):
        yield match.start(), kinds[match.group()]


def load_function_entries(paths) -> list[tuple[int, str]]:
    """Read function addresses from index.tsv and the decompile-failure list."""
    entries: dict[int, str] = {}
    for path in paths:
        if not path.exists():
            continue
        lines = path.read_text(encoding="utf-8").splitlines()
        if not lines:
            continue
        if path.name == "index.tsv":
            for line in lines[1:]:
                field = line.split("\t")
                if len(field) >= 2 and re.fullmatch(r"[0-9A-Fa-f]{8}", field[0]):
                    entries.setdefault(int(field[0], 16), field[1])
        else:  # decomp_failures.tsv: address, name, size, reason
            for line in lines[1:]:
                field = line.split("\t")
                if len(field) >= 2 and re.fullmatch(r"[0-9A-Fa-f]{8}", field[0]):
                    entries.setdefault(int(field[0], 16), field[1])
    return sorted(entries.items())


def plausible_prologue(data: bytes, offset: int) -> bool:
    """True when offset starts a 68k C prologue the seeder would recognise."""
    return data[offset:offset + 2] in (
        b"\x4e\x56",  # LINK A6
        b"\x48\xe7",  # MOVEM.L ...,-(SP)
        b"\x2f\x0e",  # MOVE.L A6,-(SP)
        b"\x2f\x0f",  # MOVE.L A7,-(SP)
    )


def collect_slots(code_dir: Path):
    """Return (segment, base, data, epilogue offsets, slot candidates) per file."""
    segments = []
    paths = sorted(code_dir.glob("CODE_*.bin"),
                   key=lambda p: int(CODE_NAME.search(p.name).group(1)))
    for path in paths:
        match = CODE_NAME.search(path.name)
        if match is None:
            continue
        segment = int(match.group(1))
        if segment == 0:
            continue
        data = path.read_bytes()
        base = CODE_BASE + segment * CODE_SPACING
        epilogues = list(find_epilogues(data))
        candidates = []
        for offset, kind in epilogues:
            slot_offset = offset + SLOT_BIAS
            text = slot_text(data, slot_offset)
            if text is not None:
                candidates.append((offset, slot_offset, kind, text))
        segments.append((segment, base, data, epilogues, candidates))
    return segments


def infer_entries(segments) -> dict[int, str | None]:
    """Add function starts visible after a name slot even when index.tsv misses them.

    ``index.tsv`` lists functions that decompiled and ``decomp_failures.tsv``
    those that did not, but a tiny stub can be in neither.  Its structure is
    still visible: a prologue immediately after a complete name slot.  Without
    these entries the stub's own epilogue would be attributed to the preceding
    listed function.
    """
    inferred: dict[int, str | None] = {}
    for _segment, base, data, _epilogues, candidates in segments:
        for _offset, slot_offset, _kind, _text in candidates:
            entry_offset = slot_offset + SLOT_BYTES
            if entry_offset + 2 <= len(data) and plausible_prologue(data, entry_offset):
                inferred.setdefault(base + entry_offset, None)
    return inferred


def map_slot(epilogue_offset: int, slot_offset: int, data: bytes, base: int,
             entries: dict[int, str | None], epilogue_offsets: list[int],
             inferred: set[int]) -> tuple[int | None, str]:
    """Return (function entry or None, note) for one epilogue/slot pair."""
    addresses = sorted(entries)
    epilogue_addr = base + epilogue_offset
    slot_addr = base + slot_offset
    index = bisect.bisect_right(addresses, epilogue_addr) - 1
    if index < 0:
        return None, "no function entry at or before the epilogue"
    entry = addresses[index]
    if entry < base or entry >= base + len(data):
        return None, "no function entry in this segment before the epilogue"
    next_index = index + 1
    limit = addresses[next_index] if next_index < len(addresses) else base + len(data)
    limit = min(limit, base + len(data))
    next_offset = limit - base
    if any(epilogue_offset < offset < next_offset for offset in epilogue_offsets):
        return None, "another epilogue follows before the next function entry"
    if slot_addr >= limit:
        return None, "name slot lies past the next function entry"
    if slot_offset + SLOT_BYTES > next_offset:
        return None, "name slot overlaps the next function entry"
    if entry in inferred:
        return entry, "entry inferred from a prologue after the previous name slot"
    return entry, ""


def scan(code_dir: Path, index_paths) -> list[dict]:
    known = load_function_entries(index_paths)
    segments = collect_slots(code_dir)
    inferred = infer_entries(segments)
    entries: dict[int, str | None] = dict(known)
    inferred_extra = {address: name for address, name in inferred.items()
                      if address not in entries}
    entries.update(inferred_extra)
    inferred_set = set(inferred_extra)
    rows = []
    for segment, base, data, epilogues, candidates in segments:
        epilogue_offsets = [offset for offset, _kind in epilogues]
        for offset, slot_offset, kind, text in candidates:
            entry, note = map_slot(offset, slot_offset, data, base, entries,
                                   epilogue_offsets, inferred_set)
            slot_addr = base + slot_offset
            if entry is None:
                function_entry = "-"
                mapped = "no"
            else:
                function_entry = f"{entry:08x}"
                mapped = "yes"
            rows.append({
                "slot_addr": f"{slot_addr:08x}",
                "function_entry": function_entry,
                "slot_text": text,
                "segment": str(segment),
                "epilogue": kind,
                "mapped": mapped,
                "note": note,
            })
    rows.sort(key=lambda row: int(row["slot_addr"], 16))
    return rows


def write_tsv(path: Path, rows: list[dict]) -> None:
    lines = [HEADER]
    for row in rows:
        lines.append("\t".join(
            row[key] for key in
            ("slot_addr", "function_entry", "slot_text", "segment", "epilogue", "mapped", "note")
        ))
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text("\n".join(lines) + "\n", encoding="utf-8", newline="\n")


def main(argv=None) -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--code-dir", type=Path, default=Path("work/rsrc/app"))
    parser.add_argument("--decomp", type=Path, default=Path("work/decomp/sc2k_68k.bin"))
    parser.add_argument("--failures", type=Path, default=Path("reports/decomp_failures.tsv"))
    parser.add_argument("--output", type=Path, default=Path("reports/name_slots.tsv"))
    args = parser.parse_args(argv)
    rows = scan(args.code_dir, [args.decomp / "index.tsv", args.failures])
    write_tsv(args.output, rows)
    mapped = sum(1 for row in rows if row["mapped"] == "yes")
    print(f"wrote {len(rows)} name slots to {args.output} ({mapped} mapped, "
          f"{len(rows) - mapped} unmapped)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
