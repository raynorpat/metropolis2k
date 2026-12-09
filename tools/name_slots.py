#!/usr/bin/env python3
"""Find 8-byte function name slots after decoded 68k epilogues.

Classic Mac compilers emit a short name after a function's final ``UNLK;RTS``
(``4E 5E 4E 75``) or ``RTS`` (``4E 75``).  This scanner uses Capstone's 68k
decoder so only real instruction boundaries participate: an epilogue is a
decoded ``unlk`` immediately followed by a decoded ``rts``, or a decoded ``rts``
alone.  Slot bytes are then skipped rather than decoded, which keeps an embedded
``4E 75`` in a name such as ``DrawNumb`` from becoming a second epilogue.

The slot starts four bytes after the epilogue start.  It is a fixed 8-byte
prefix: the first 8 printable bytes after the epilogue, space padded.  Names
longer than 8 characters are truncated by the compiler, so the report records
the prefix, never a 9-12 byte reading.

Ownership comes from the decoded prologues (``link a6`` / ``movem`` to the
stack) and from the known entries in ``index.tsv`` and
``decomp_failures.tsv``.  Each epilogue belongs to the nearest preceding
function start; a slot with another epilogue before the next start is a
mid-body false positive and stays unmapped.

Output columns (tab separated):
    slot_addr  function_entry  slot_text  segment  epilogue  mapped
    entry_source  confidence  note

``entry_source`` is ``index`` (a known Ghidra entry), ``inferred`` (a decoded
prologue not in either list), or ``-`` for an unmapped candidate.  ``confidence``
is ``high`` (index entry + unique slot), ``medium`` (inferred entry + unique
slot), or ``low`` (unmapped, duplicate slot text, or a rejected candidate).
"""
from __future__ import annotations

import argparse
import collections
import re
import sys
from pathlib import Path

import capstone

CODE_BASE = 0x00100000
CODE_SPACING = 0x00010000
SLOT_BIAS = 4            # slot starts four bytes after the epilogue start
SLOT_BYTES = 8           # fixed 8-character prefix
MIN_TEXT = 4
ALLOWED = set("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_ ")
HEADER = ("slot_addr\tfunction_entry\tslot_text\tsegment\tepilogue\tmapped\t"
          "entry_source\tconfidence\tnote")
CODE_NAME = re.compile(r"CODE_(\d+)\.bin$")
COLUMNS = ("slot_addr", "function_entry", "slot_text", "segment", "epilogue",
           "mapped", "entry_source", "confidence", "note")


def make_decoder() -> capstone.Cs:
    decoder = capstone.Cs(capstone.CS_ARCH_M68K,
                          capstone.CS_MODE_BIG_ENDIAN | capstone.CS_MODE_M68K_000)
    decoder.skipdata = True
    decoder.detail = True
    return decoder


def slot_text(raw: bytes) -> str | None:
    """Decode the fixed 8-byte prefix, or return None if it is not a name."""
    if len(raw) < SLOT_BYTES:
        return None
    field = raw[:SLOT_BYTES]
    if not all(0x20 <= byte <= 0x7E for byte in field):
        return None
    text = field.decode("latin-1").rstrip(" ")
    if not (MIN_TEXT <= len(text) <= SLOT_BYTES):
        return None
    if any(ch not in ALLOWED for ch in text):
        return None
    alnum = sum(1 for ch in text if ch.isalnum())
    if alnum < MIN_TEXT or alnum * 2 < len(text):
        return None
    return text


def printable_prefix(raw: bytes) -> str:
    """Printable bytes at the start of a rejected field, for the report."""
    out = []
    for byte in raw:
        if 0x20 <= byte <= 0x7E:
            out.append(chr(byte))
        else:
            break
    return "".join(out).rstrip(" ")


def is_link(insn) -> bool:
    return insn.mnemonic.startswith("link") and "a6" in insn.op_str


def is_prologue(insn) -> bool:
    mnemonic = insn.mnemonic
    operands = insn.op_str
    if mnemonic.startswith("link") and "a6" in operands:
        return True
    return mnemonic.startswith("movem") and (
        "-(a7)" in operands or "-(sp)" in operands)


def decode_one(decoder, data: bytes, offset: int):
    return next(decoder.disasm(data[offset:], offset), None)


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


def rejected_note(raw: bytes, overlap: bool) -> str:
    if b"\x4e\x75" in raw or b"\x4e\x56" in raw:
        return "instruction coincidence: field holds decoded RTS/LINK bytes"
    if overlap:
        return "slot overlaps a function entry"
    if all(0x20 <= byte <= 0x7E for byte in raw):
        return "not a name slot: printable string or branch bytes"
    return "not a name slot: field is not printable"


def scan_segment(data: bytes, base: int, known_offsets: dict[int, str]):
    """Return starts, slot rows and rejected candidates for one CODE segment."""
    starts: dict[int, tuple[str, str | None]] = {
        offset: ("index", name) for offset, name in known_offsets.items()
    }
    slots = []
    rejected = []
    epilogues = []
    offset = 4
    previous = None
    decoder = make_decoder()
    while offset < len(data):
        restart = None
        for insn in decoder.disasm(data[offset:], offset):
            if insn.id == 0:
                previous = None
                continue
            current = insn.address
            if is_prologue(insn):
                # A movem directly after link a6 is the same prologue sequence.
                same = (insn.mnemonic.startswith("movem") and previous is not None
                        and is_link(previous)
                        and previous.address + previous.size == current)
                if not same:
                    starts.setdefault(current, ("inferred", None))
            epilogue = None
            if insn.mnemonic == "unlk":
                nxt = decode_one(decoder, data, current + insn.size)
                if (nxt is not None and nxt.id != 0 and nxt.mnemonic == "rts"
                        and nxt.address == current + insn.size):
                    epilogue = ("unlk_rts", current,
                                current + insn.size + nxt.size)
            elif insn.mnemonic == "rts":
                epilogue = ("rts", current, current + insn.size)
            if epilogue is not None:
                kind, ep_start, ep_end = epilogue
                slot_offset = ep_start + SLOT_BIAS
                raw = data[slot_offset:slot_offset + SLOT_BYTES]
                text = slot_text(raw)
                overlap = any(slot_offset < address < slot_offset + SLOT_BYTES
                              for address in known_offsets)
                epilogues.append(ep_start)
                if text is not None and not overlap:
                    slots.append({"slot_offset": slot_offset, "kind": kind,
                                  "text": text, "ep_start": ep_start,
                                  "ep_end": ep_end})
                    restart = slot_offset + SLOT_BYTES
                    break
                prefix = printable_prefix(raw)
                if len(prefix) >= MIN_TEXT:
                    rejected.append({
                        "slot_offset": slot_offset,
                        "kind": kind,
                        "text": prefix,
                        "ep_start": ep_start,
                        "ep_end": ep_end,
                        "note": rejected_note(raw, overlap),
                    })
                    restart = slot_offset + SLOT_BYTES
                else:
                    restart = ep_end
                break
            previous = insn
        if restart is None:
            break
        offset = restart
        previous = None
    return starts, slots, rejected, epilogues


def scan(code_dir: Path, index_paths) -> list[dict]:
    known = dict(load_function_entries(index_paths))
    segments = []
    for path in sorted(code_dir.glob("CODE_*.bin"),
                       key=lambda p: int(CODE_NAME.search(p.name).group(1))):
        match = CODE_NAME.search(path.name)
        if match is None:
            continue
        segment = int(match.group(1))
        if segment == 0:
            continue
        data = path.read_bytes()
        base = CODE_BASE + segment * CODE_SPACING
        known_offsets = {address - base: name for address, name in known.items()
                         if base <= address < base + len(data)}
        starts, slots, rejected, epilogues = scan_segment(data, base, known_offsets)
        segments.append((segment, base, data, starts, slots, rejected, epilogues))

    rows = []
    for segment, base, data, starts, slots, rejected, epilogues in segments:
        start_addresses = sorted(starts)
        for slot in slots:
            next_start = next((address for address in start_addresses
                               if address > slot["ep_start"]), len(data))
            slot["mid_body"] = any(
                slot["ep_start"] < address < next_start for address in epilogues)
        events = [(address, 0, "start", source, name)
                  for address, (source, name) in starts.items()]
        events += [(slot["ep_start"], 1, "slot", slot, None) for slot in slots]
        events.sort(key=lambda event: (event[0], event[1]))
        current = None
        current_source = None
        mapped = {}
        for event in events:
            if event[2] == "start":
                current, current_source = event[0], event[3]
            else:
                slot = event[3]
                mapped[slot["slot_offset"]] = (current, current_source)
                if not slot["mid_body"]:
                    current = None
                    current_source = None
        for slot in slots:
            owner, source = mapped.get(slot["slot_offset"], (None, None))
            mid_body = slot["mid_body"]
            if owner is None:
                rows.append({
                    "slot_addr": f"{base + slot['slot_offset']:08x}",
                    "function_entry": "-",
                    "slot_text": slot["text"],
                    "segment": str(segment),
                    "epilogue": slot["kind"],
                    "mapped": "no",
                    "entry_source": "-",
                    "confidence": "low",
                    "note": "no decoded function start before epilogue",
                })
            elif mid_body:
                rows.append({
                    "slot_addr": f"{base + slot['slot_offset']:08x}",
                    "function_entry": "-",
                    "slot_text": slot["text"],
                    "segment": str(segment),
                    "epilogue": slot["kind"],
                    "mapped": "no",
                    "entry_source": "-",
                    "confidence": "low",
                    "note": "mid-body false epilogue: another epilogue follows",
                })
            else:
                rows.append({
                    "slot_addr": f"{base + slot['slot_offset']:08x}",
                    "function_entry": f"{base + owner:08x}",
                    "slot_text": slot["text"],
                    "segment": str(segment),
                    "epilogue": slot["kind"],
                    "mapped": "yes",
                    "entry_source": source,
                    "confidence": "high" if source == "index" else "medium",
                    "note": ("entry inferred from decoded prologue"
                             if source == "inferred" else ""),
                })
        for item in rejected:
            rows.append({
                "slot_addr": f"{base + item['slot_offset']:08x}",
                "function_entry": "-",
                "slot_text": item["text"],
                "segment": str(segment),
                "epilogue": item["kind"],
                "mapped": "no",
                "entry_source": "-",
                "confidence": "low",
                "note": item["note"],
            })

    counts = collections.Counter(row["slot_text"] for row in rows
                                 if row["mapped"] == "yes")
    for row in rows:
        if row["mapped"] != "yes":
            continue
        if counts[row["slot_text"]] > 1:
            row["confidence"] = "low"
            row["note"] = "; ".join(filter(None, [
                row["note"], "duplicate slot text"]))
    rows.sort(key=lambda row: int(row["slot_addr"], 16))
    return [{key: row[key] for key in COLUMNS} for row in rows]


def write_tsv(path: Path, rows: list[dict]) -> None:
    lines = [HEADER]
    for row in rows:
        lines.append("\t".join(row[key] for key in COLUMNS))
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
    tiers = collections.Counter(row["confidence"] for row in rows)
    print(f"wrote {len(rows)} name-slot candidates to {args.output} "
          f"({mapped} mapped; high={tiers['high']}, medium={tiers['medium']}, "
          f"low={tiers['low']})")
    return 0


if __name__ == "__main__":
    sys.exit(main())
