#!/usr/bin/env python3
"""Map a Systemless trap trace onto static CODE segments and write a TSV.

Runtime segment bases are not recorded in the trace; they are recovered by
matching each `(trap word, PC-2)` pair against the static `(word, offset)` sites
of a segment.  The flat Ghidra image is synthetic (0x100000 + id*0x10000) and
must not be used as a memory map.

Usage:
    python tools/systemless_segments.py
    python tools/systemless_segments.py --report reports/systemless_run.txt
"""
from __future__ import annotations

import argparse
import collections
import glob
import json
import re
import sys
from pathlib import Path

from capstone import Cs, CS_ARCH_M68K, CS_MODE_M68K_000

ROOT = Path(__file__).resolve().parent.parent
DEFAULT_REPORT = ROOT / "reports" / "systemless_run.txt"
DEFAULT_CENSUS = ROOT / "reports" / "trap_census.tsv"
DEFAULT_CODE_DIR = ROOT / "work" / "rsrc" / "app"
DEFAULT_OUTPUT = ROOT / "reports" / "runtime_segments.tsv"
DEFAULT_SEGMENTS = (2, 6, 9, 15, 1, 7, 12)

PRIORITY = {
    2: "Start here: event loop (TickCount/SystemTask/GetNextEvent); menu, TextEdit and control traps stay cold until input paths exist.",
    6: "Next: title-screen/window drawing (TickCount/RGBForeColor/MoveTo/LineTo); high dynamic coverage.",
    9: "Allocator: SetZone/GetZone dominate; file I/O and most OS calls are cold.",
    15: "Startup/drawing utility: QDExtensions/MoveTo/NewPtr/HLock live; use after CODE 2 and CODE 6.",
    1: "Resource loading: GetResource/ReleaseResource live; small segment.",
    7: "Utility: Random dominates; FP68K and most QuickDraw sites cold; deprioritise.",
    12: "Window/menu bookkeeping: small dynamic coverage; FP68K and most text/drawing sites cold; deprioritise.",
}


def parse_all_traps(text: str) -> list[tuple[int, int]]:
    """Return every (PC, trap word) in the order it was dispatched."""
    pairs = []
    for match in re.finditer(
        r"^\[ALL-TRAP\] PC=\$([0-9A-Fa-f]+) trap=\$([0-9A-Fa-f]+)",
        text,
        flags=re.MULTILINE,
    ):
        pairs.append((int(match.group(1), 16), int(match.group(2), 16)))
    return pairs


def scan_segment(path: Path) -> set[tuple[int, int]]:
    """Return (offset, trap word) for A-line instructions, offsets include the header."""
    data = path.read_bytes()
    md = Cs(CS_ARCH_M68K, CS_MODE_M68K_000)
    md.skipdata = True
    sites = set()
    for insn in md.disasm(data[4:], 4):
        raw = insn.bytes
        if insn.id == 0 and len(raw) == 2 and 0xA0 <= raw[0] <= 0xAF:
            sites.add((insn.address, (raw[0] << 8) | raw[1]))
    return sites


def load_segments(code_dir: Path) -> dict[int, set[tuple[int, int]]]:
    segments = {}
    for path in glob.glob(str(code_dir / "CODE_*.bin")):
        match = re.search(r"CODE_(\d+)\.bin$", Path(path).name)
        if match:
            segments[int(match.group(1))] = scan_segment(Path(path))
    if not segments:
        sys.exit(f"systemless_segments: no CODE_*.bin in {code_dir}")
    return segments


def recover_base(
    sites: set[tuple[int, int]], runtime: list[tuple[int, int]]
) -> tuple[int, int]:
    """Recover a segment's runtime base; return (base, distinct matches)."""
    by_word = collections.defaultdict(list)
    for offset, word in sites:
        by_word[word].append(offset)
    distinct = set(runtime)
    votes: collections.Counter[int] = collections.Counter()
    for pc, word in distinct:
        for offset in by_word.get(word, ()):
            votes[(pc - 2) - offset] += 1
    if not votes:
        raise SystemExit("systemless_segments: no candidate base for a segment")
    # Ties are possible for small segments; prefer the base that explains more
    # dispatches overall, then the lower address for determinism.
    def score(item: tuple[int, int]) -> tuple[int, int, int]:
        base, distinct_matches = item
        total = sum(1 for pc, word in runtime if (pc - 2 - base, word) in sites)
        return distinct_matches, total, -base

    return max(votes.items(), key=score)


def census_rows(path: Path) -> dict[int, tuple[str, int]]:
    rows = {}
    lines = path.read_text(encoding="utf-8").splitlines()
    if not lines or lines[0] != "word\tname\tsites":
        sys.exit(f"systemless_segments: unexpected census header in {path}")
    for line in lines[1:]:
        word, name, sites = line.split("\t")
        rows[int(word, 16)] = (name, int(sites))
    return rows


def trap_name(word: int, census: dict[int, tuple[str, int]], names: dict[int, str]) -> str:
    if word in census:
        return census[word][0]
    return names.get(word, f"0x{word:04X}")


def map_dispatches(
    runtime: list[tuple[int, int]],
    segments: dict[int, set[tuple[int, int]]],
    bases: dict[int, int],
) -> tuple[dict[int, collections.Counter[int]], int, int]:
    fired: dict[int, collections.Counter[int]] = {
        sid: collections.Counter() for sid in bases
    }
    unmatched = 0
    ambiguous = 0
    for pc, word in runtime:
        hits = [
            sid
            for sid, base in bases.items()
            if (pc - 2 - base, word) in segments[sid]
        ]
        if not hits:
            unmatched += 1
            continue
        if len(hits) > 1:
            ambiguous += 1
        fired[hits[0]][word] += 1
    return fired, unmatched, ambiguous


def format_traps(
    words: collections.Counter[int] | list[int],
    census: dict[int, tuple[str, int]],
    names: dict[int, str],
    limit: int | None = None,
) -> str:
    if isinstance(words, collections.Counter):
        items = words.most_common(limit)
        return "; ".join(
            f"0x{word:04X} {trap_name(word, census, names)} ({count})"
            for word, count in items
        )
    return "; ".join(f"0x{word:04X} {trap_name(word, census, names)}" for word in words)


def write_tsv(
    path: Path,
    segments: dict[int, set[tuple[int, int]]],
    bases: dict[int, int],
    fired: dict[int, collections.Counter[int]],
    census: dict[int, tuple[str, int]],
    names: dict[int, str],
    order: list[int],
) -> None:
    lines = [
        "segment\tbase\tdispatches\ttop_traps\tcold_traps\tpriority"
    ]
    for sid in order:
        words = {word for _, word in segments[sid] if word in census}
        cold = sorted(words - set(fired[sid]))
        lines.append(
            "\t".join(
                [
                    f"CODE {sid}",
                    f"0x{bases[sid]:X}",
                    str(sum(fired[sid].values())),
                    format_traps(fired[sid], census, names, limit=3),
                    format_traps(cold, census, names),
                    PRIORITY.get(sid, "No priority assigned."),
                ]
            )
        )
    path.write_text("\n".join(lines) + "\n", encoding="utf-8", newline="\n")


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--report", type=Path, default=DEFAULT_REPORT)
    parser.add_argument("--census", type=Path, default=DEFAULT_CENSUS)
    parser.add_argument("--code-dir", type=Path, default=DEFAULT_CODE_DIR)
    parser.add_argument("--output", type=Path, default=DEFAULT_OUTPUT)
    parser.add_argument(
        "--segments",
        default=",".join(str(sid) for sid in DEFAULT_SEGMENTS),
        help="comma-separated CODE ids to map",
    )
    args = parser.parse_args(argv)

    order = [int(part) for part in args.segments.split(",") if part.strip()]
    runtime = parse_all_traps(args.report.read_text(encoding="utf-8"))
    if not runtime:
        sys.exit(f"systemless_segments: no [ALL-TRAP] lines in {args.report}")

    all_segments = load_segments(args.code_dir)
    missing = [sid for sid in order if sid not in all_segments]
    if missing:
        sys.exit(f"systemless_segments: missing CODE segments: {missing}")
    segments = {sid: all_segments[sid] for sid in order}

    bases = {}
    for sid in order:
        bases[sid], matches = recover_base(segments[sid], runtime)
        if matches < 2:
            sys.exit(
                f"systemless_segments: CODE {sid} base {bases[sid]:#x} has only "
                f"{matches} distinct matches"
            )

    fired, unmatched, ambiguous = map_dispatches(runtime, segments, bases)
    census = census_rows(args.census)
    names = {
        int(key, 16): value
        for key, value in json.loads(
            (ROOT / "tools" / "vendor" / "traps.json").read_text(encoding="utf-8")
        )["traps"].items()
    }
    write_tsv(args.output, segments, bases, fired, census, names, order)
    mapped = sum(sum(counter.values()) for counter in fired.values())
    print(
        f"wrote {len(order)} segments to {args.output} "
        f"({mapped} of {len(runtime)} dispatches mapped, "
        f"{unmatched} unmatched, {ambiguous} ambiguous)"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
