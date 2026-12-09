"""Build the machine-readable Mac/DOS text cross-reference reports.

`text-mapping` matches each DOS `TXT####` entry (SC2000.DAT) by id to the Mac
`TEXT` resources (APPL fork) and classifies the pair.

`shared-strings` compares printable runs in the DOS executable with the
extracted Mac resources.  Matching is exact run equality, not substring
containment; whitespace-normalised containment is only counted in the header.
"""
from __future__ import annotations

import argparse
import json
import re
import sys
from pathlib import Path

import dosdat

MIN_STRING = 6
RELATIONS = {
    "identical": "bytes equal",
    "whitespace-equal": "equal after collapsing whitespace",
    "differs": "wording differs",
    "dos-only": "no Mac TEXT with this id",
}
TEXT_COLUMNS = ("mac_type", "mac_id", "mac_name", "mac_size", "dos_name",
                "dos_offset", "dos_size", "relation", "note")
STRING_COLUMNS = ("dos_text", "dos_offset", "mac_resource", "mac_offset",
                  "in_strs0", "match_kind")


def normalise(data: bytes) -> bytes:
    """Collapse runs of ASCII whitespace and strip the ends."""
    return re.sub(rb"\s+", b" ", data).strip()


def classify(dos: bytes, mac: bytes) -> str:
    if dos == mac:
        return "identical"
    if normalise(dos) == normalise(mac):
        return "whitespace-equal"
    return "differs"


def printable_runs(data: bytes, minimum: int = MIN_STRING) -> list[tuple[int, str]]:
    """(offset, text) for every ASCII run of `minimum` or more bytes."""
    return [(m.start(), m.group().decode("ascii"))
            for m in re.finditer(rb"[\x20-\x7E]{%d,}" % minimum, data)]


def load_mac_texts(resources: Path, rsrc_dir: Path) -> dict[int, dict]:
    """Map TEXT id to name, declared size and bytes from the extracted fork."""
    forks = json.loads(resources.read_text(encoding="utf-8"))
    app = next(fork for fork in forks if fork["type"] == "APPL")
    out = {}
    for resource in app["resources"]:
        if resource["type"] != "TEXT":
            continue
        rid = resource["id"]
        candidates = (sorted(rsrc_dir.glob(f"TEXT_{rid}.bin"))
                      + sorted(rsrc_dir.glob(f"TEXT_{rid}_*.bin")))
        if not candidates:
            raise SystemExit(f"missing TEXT_{rid}.bin under {rsrc_dir}")
        out[rid] = {"name": resource.get("name") or "-",
                    "size": resource["size"],
                    "data": candidates[0].read_bytes()}
    return out


def dos_texts(entries, data: bytes, extracted: Path | None = None) -> list[tuple]:
    """(id, name, offset, size, bytes) for each DOS TXT#### entry."""
    out = []
    for name, offset, size in dosdat.spans(entries, len(data)):
        match = re.fullmatch(r"TXT(\d+)", name)
        if not match:
            continue
        if extracted is None:
            payload = data[offset:offset + size]
        else:
            path = extracted / name
            payload = path.read_bytes()
            if len(payload) != size:
                raise SystemExit(
                    f"{path} is {len(payload)} bytes but the index says {size}")
        out.append((int(match.group(1)), name, offset, size, payload))
    return out


def text_mapping_rows(texts, mac_texts: dict[int, dict]) -> list[dict]:
    rows = []
    for rid, name, offset, size, payload in texts:
        mac = mac_texts.get(rid)
        if mac is None:
            rows.append({
                "mac_type": "-", "mac_id": "-", "mac_name": "-", "mac_size": "-",
                "dos_name": name, "dos_offset": f"{offset:#x}", "dos_size": str(size),
                "relation": "dos-only", "note": RELATIONS["dos-only"],
            })
            continue
        relation = classify(payload, mac["data"])
        rows.append({
            "mac_type": "TEXT", "mac_id": str(rid), "mac_name": mac["name"],
            "mac_size": str(mac["size"]), "dos_name": name,
            "dos_offset": f"{offset:#x}", "dos_size": str(size),
            "relation": relation, "note": RELATIONS[relation],
        })
    rows.sort(key=lambda row: (int(row["mac_id"]) if row["mac_id"] != "-" else sys.maxsize,
                               row["dos_name"]))
    return rows


def mac_resource_runs(rsrc_dir: Path) -> tuple[dict[str, tuple[str, int]], dict[str, set[str]]]:
    """First (resource, offset) per text plus the set of resources holding it."""
    first: dict[str, tuple[str, int]] = {}
    holders: dict[str, set[str]] = {}
    for path in sorted(rsrc_dir.glob("*.bin")):
        for offset, text in printable_runs(path.read_bytes()):
            first.setdefault(text, (path.name, offset))
            holders.setdefault(text, set()).add(path.name)
    return first, holders


def shared_string_rows(exe: bytes, rsrc_dir: Path) -> list[dict]:
    dos_first: dict[str, int] = {}
    for offset, text in printable_runs(exe):
        dos_first.setdefault(text, offset)
    mac_first, holders = mac_resource_runs(rsrc_dir)
    rows = []
    for text in sorted(mac_first):
        if text not in dos_first:
            continue
        resource, mac_offset = mac_first[text]
        rows.append({
            "dos_text": text, "dos_offset": f"{dos_first[text]:#x}",
            "mac_resource": resource, "mac_offset": f"{mac_offset:#x}",
            "in_strs0": "yes" if "STRS_0.bin" in holders[text] else "no",
            "match_kind": "exact",
        })
    return rows


def render(header: list[str], columns: tuple[str, ...], rows: list[dict]) -> str:
    lines = list(header) + ["\t".join(columns)]
    lines += ["\t".join(row[column] for column in columns) for row in rows]
    return "\n".join(lines) + "\n"


def counts(rows: list[dict]) -> dict[str, int]:
    out: dict[str, int] = {}
    for row in rows:
        key = row["relation"]
        out[key] = out.get(key, 0) + 1
    return out


def command_text_mapping(args: argparse.Namespace) -> int:
    if not args.extracted.is_dir():
        raise SystemExit(
            f"{args.extracted} is missing; run "
            f"`python tools/dosdat.py extract {args.dat} -o {args.extracted}`")
    data, entries, _ = dosdat.load(args.dat)
    texts = dos_texts(entries, data, args.extracted)
    mac_texts = load_mac_texts(args.resources, args.rsrc)
    rows = text_mapping_rows(texts, mac_texts)
    tally = counts(rows)
    header = [
        "# One row per DOS TXT#### entry in SC2000.DAT, matched by id to the Mac",
        "# TEXT resources in the APPL fork.",
        "# relation: identical = byte-equal; whitespace-equal = equal after",
        "# collapsing ASCII whitespace; differs = both sides exist but the text",
        "# changed; dos-only = the Mac TEXT id does not exist.",
        "# dos_offset is a hex file offset; mac_size and dos_size are decimal bytes.",
        "# Relation counts: " + " ".join(f"{key}={tally.get(key, 0)}" for key in
                                         ("identical", "whitespace-equal", "differs", "dos-only")),
    ]
    args.output.write_text(render(header, TEXT_COLUMNS, rows), encoding="utf-8", newline="\n")
    print(f"wrote {len(rows)} rows to {args.output} " + str(tally))
    return 0


def command_shared_strings(args: argparse.Namespace) -> int:
    exe = args.exe.read_bytes()
    rows = shared_string_rows(exe, args.rsrc)
    exact = len(rows)
    # Count normalised containment for the header only, not as rows.
    dos_text = "\n".join(normalise(text.encode("ascii")).decode("ascii")
                         for _, text in printable_runs(exe))
    mac_first, _ = mac_resource_runs(args.rsrc)
    normalised = sum(1 for text in mac_first
                     if normalise(text.encode("ascii")).decode("ascii") in dos_text)
    header = [
        "# Exact printable-run equality (not substring containment) between the DOS",
        f"# executable ({args.exe}) and the extracted Mac resources in {args.rsrc}/*.bin.",
        "# Runs are ASCII 0x20-0x7E of 6 or more bytes. One row per distinct text;",
        "# dos_offset is its first occurrence in the DOS executable, mac_resource",
        "# and mac_offset its first occurrence in sorted resource order. in_strs0",
        "# marks a text that also occurs in STRS_0.bin. match_kind is exact.",
        f"# Whitespace-normalised containment covers {normalised} Mac runs but is not",
        "# tabulated: dos_text would then be the containing DOS run, not an equal",
        "# string.",
    ]
    args.output.write_text(render(header, STRING_COLUMNS, rows), encoding="utf-8", newline="\n")
    print(f"wrote {exact} exact rows to {args.output} ({normalised} normalised Mac runs)")
    return 0


def main(argv=None) -> int:
    parser = argparse.ArgumentParser(prog="xref", description=__doc__.splitlines()[0])
    sub = parser.add_subparsers(dest="command", required=True)

    text = sub.add_parser("text-mapping", help="match TXT#### against Mac TEXT")
    text.add_argument("--dat", type=Path, default=Path("work/dos/SC2000.DAT"))
    text.add_argument("--extracted", type=Path, default=Path("work/dos_files"))
    text.add_argument("--rsrc", type=Path, default=Path("work/rsrc/app"))
    text.add_argument("--resources", type=Path, default=Path("reports/resources.json"))
    text.add_argument("-o", "--output", type=Path, default=Path("reports/text_mapping.tsv"))
    text.set_defaults(run=command_text_mapping)

    strings = sub.add_parser("shared-strings", help="exact DOS/Mac string matches")
    strings.add_argument("--exe", type=Path, default=Path("work/dos/SC2000.EXE"))
    strings.add_argument("--rsrc", type=Path, default=Path("work/rsrc/app"))
    strings.add_argument("-o", "--output", type=Path, default=Path("reports/shared_strings.tsv"))
    strings.set_defaults(run=command_shared_strings)

    args = parser.parse_args(argv)
    return args.run(args)


if __name__ == "__main__":
    sys.exit(main())
