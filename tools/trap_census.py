#!/usr/bin/env python3
"""Self-describing trap census built on the vendored macrecomp scanner.

Loads tools/vendor/scan_traps.py as a module (the vendored file is never
edited) and reuses its parse_jt() and scan_segment(). Writes a deterministic
JSON artifact and a matching text report.

The metadata names the macrecomp commit the vendored scanner comes from; this
wrapper is project code, not a vendored file.

Usage: python tools/trap_census.py work/rsrc/app
"""
import argparse
import glob
import importlib.util
import json
import os
import pathlib
import sys
from collections import Counter

import capstone

ROOT = pathlib.Path(__file__).resolve().parent.parent
SCANNER_PATH = ROOT / "tools" / "vendor" / "scan_traps.py"

# tools/vendor/README.md records the upstream commit and per-file hashes.
TOOL_COMMIT = "3776a714aa99402038a169a05ed6cad6021c55ed"
# reports/provenance.md: SimCity 2000 Demo.sit
ARCHIVE_SHA256 = "499E54B44655BBCDA54967F75DE83CCA86453B3D9533C7D0E5D5D7F26EE4339B"
SCHEMA_VERSION = 1


def load_scanner():
    spec = importlib.util.spec_from_file_location("macrecomp_scan_traps", SCANNER_PATH)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def collect(scanner, code_dir):
    files = sorted(
        glob.glob(os.path.join(code_dir, "CODE_*.bin")), key=scanner.seg_id
    )
    if not files:
        sys.exit(f"no CODE_*.bin in {code_dir}")

    jump_table = None
    per_segment = {}
    total = Counter()
    for path in files:
        sid = scanner.seg_id(path)
        data = open(path, "rb").read()
        if sid == 0:
            jump_table, _ = scanner.parse_jt(data)
            continue
        traps, insns = scanner.scan_segment(data)
        per_segment[sid] = {
            "bytes": len(data),
            "insns": insns,
            "trap_sites": sum(traps.values()),
            "distinct": len(traps),
            "traps": {f"0x{w:04X}": traps[w] for w in sorted(traps)},
        }
        total.update(traps)

    ordered_segments = {sid: per_segment[sid] for sid in sorted(per_segment)}
    return jump_table, ordered_segments, total


def payload(scanner, code_dir, jump_table, per_segment, total):
    named = [
        (w, scanner.trap_name(w), c)
        for w, c in sorted(total.items(), key=lambda item: (-item[1], item[0]))
    ]
    return {
        "meta": {
            "tool": "tools/trap_census.py (vendored macrecomp scan_traps.py)",
            "tool_commit": TOOL_COMMIT,
            "capstone_version": capstone.__version__,
            "input": code_dir.replace("\\", "/"),
            "archive_sha256": ARCHIVE_SHA256,
            "schema_version": SCHEMA_VERSION,
        },
        "jump_table": jump_table,
        "per_segment": per_segment,
        "traps": [
            {"word": f"0x{w:04X}", "name": name, "count": count}
            for w, name, count in named
        ],
    }


def text_report(doc, warning_ratio):
    meta = doc["meta"]
    jt = doc["jump_table"] or {}
    per_segment = doc["per_segment"]
    total_sites = sum(t["count"] for t in doc["traps"])
    out = [
        "=== TRAP CENSUS (Capstone) ===",
        f"  tool:              {meta['tool']}",
        f"  tool_commit:       {meta['tool_commit']}",
        f"  capstone:          {meta['capstone_version']}",
        f"  input:             {meta['input']}",
        f"  archive_sha256:    {meta['archive_sha256']}",
        f"  schema_version:    {meta['schema_version']}",
        f"  jump-table entries: {jt.get('n_entries', 0)}",
        f"  distinct traps:    {len(doc['traps'])}",
        f"  trap sites:        {total_sites}",
        "",
        "=== A5 jump table (CODE 0) ===",
        json.dumps(jt, indent=2),
        "",
        "=== per-segment ===",
    ]
    for sid, seg in per_segment.items():
        out.append(
            f"  CODE {sid}: {seg['bytes']:6d}B  ~{seg['insns']:5d} insns  "
            f"{seg['trap_sites']:4d} trap sites  {seg['distinct']:3d} distinct"
        )
    out += ["", "=== per-segment trap words ==="]
    for sid, seg in per_segment.items():
        words = ", ".join(f"{w}={c}" for w, c in seg["traps"].items())
        out.append(f"  CODE {sid}: {words}")
    out += ["", "=== traps ==="]
    for trap in doc["traps"]:
        name = trap["name"] if trap["name"] is not None else "(null name)"
        out.append(f"  {trap['count']:4d}x  {trap['word']}  {name}")
    if warning_ratio is not None:
        out += [
            "",
            f"  !! {len(doc['traps'])} distinct traps over {total_sites} sites "
            f"({warning_ratio:.0%} unique) -- this does not look like 68k code.",
        ]
    return "\n".join(out) + "\n"


def write_text(path, text):
    pathlib.Path(path).write_text(text, encoding="utf-8", newline="\n")


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("code_dir", nargs="?", default="work/rsrc/app",
                    help="directory of CODE_*.bin from extract_resources.py")
    ap.add_argument("--json", default=str(ROOT / "reports" / "trap_census_capstone.json"))
    ap.add_argument("--txt", default=str(ROOT / "reports" / "trap_census_capstone.txt"))
    args = ap.parse_args()

    scanner = load_scanner()
    jump_table, per_segment, total = collect(scanner, args.code_dir)
    doc = payload(scanner, args.code_dir, jump_table, per_segment, total)

    write_text(args.json, json.dumps(doc, indent=2, ensure_ascii=False) + "\n")
    write_text(args.txt, text_report(doc, scanner.looks_like_data(total)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
