"""Summarise the APPL resource fork by type and cross-check the Demo City file.

`survey` reads `reports/resources.json` plus the extracted payloads under
`work/rsrc/app` (git-ignored) and writes one row per resource type to
`reports/resource_types.tsv`.  The fork has 448 resources in 35 types; the
columns are:

    type           four-character resource type
    count          number of resources of that type
    total_size     sum of the declared data sizes, in bytes
    min_id/max_id  smallest/largest signed resource ID
    sample_ids     all IDs when there are at most 16, otherwise the first and
                   last eight, comma separated
    largest_id     ID of the largest resource (ties break to the smaller ID)
    largest_size   its declared data size
    first_bytes    the first up-to-8 data bytes, lowercase hex, space separated
    classification `standard` for documented Mac resource types, else `custom`

Rows sort by total_size descending, then by type; the file is LF-terminated
with a trailing newline, so a re-run reproduces it byte for byte.

`city` delegates to `tools/cityfile.py`, which parses a `.sc2` city file, checks
the FORM/SCDH header, walks the top-level chunks, and decompresses the RLE
chunks using the OpenCity2k/SC2k-docs rules.  The byte-identical DOS and Mac
copies of the demo city make this the reference layout for the Mac parser.
"""
from __future__ import annotations

import argparse
import json
import re
import sys
from collections import defaultdict
from pathlib import Path

import cityfile

# Documented Mac resource types present in this fork.  "Documented" includes
# the Toolbox types, the segment-loader types (CREL/DREL), the QuickTime music
# types (MIDI/SONG/INST), the MIDI driver type (MDRV), ResEdit templates
# (TMPL), and the icon/colour-table families.
STANDARD_TYPES = frozenset({
    "BNDL", "CODE", "CREL", "CURS", "DREL", "FREF", "ICN#", "INST", "MBAR",
    "MDEF", "MDRV", "MENU", "MIDI", "PICT", "SIZE", "SONG", "STR#", "TEXT",
    "TMPL", "WDEF", "WIND", "clut", "icl4", "icl8", "ics#", "ics4", "ics8",
    "pltt", "snd ", "vers",
})

PREAMBLE = (
    "# Resource inventory of the single APPL fork (448 resources, 35 types).\n"
    "# classification: standard = documented Mac resource type; custom = other "
    "four-character type.\n"
    "# sample_ids: all IDs when a type has at most 16 resources, otherwise the "
    "first and last eight, comma separated.\n"
    "# Rows sort by total_size descending, then type; sizes are declared data "
    "sizes from the resource map.\n"
    "# first_bytes: first 8 bytes (or all bytes when shorter; space-separated "
    "lowercase hex) of the largest resource of that type.\n"
)
COLUMNS = ("type", "count", "total_size", "min_id", "max_id", "sample_ids",
           "largest_id", "largest_size", "first_bytes", "classification")


def resource_stem(rtype: str, rid: int, name: str | None) -> str:
    """Reproduce tools/resfork.py's dump file stem, minus the ``.bin``."""
    stem = f"{re.sub(r'[^A-Za-z0-9]', '_', rtype)}_{rid}"
    if name:
        stem += "_" + re.sub(r"[^A-Za-z0-9 .-]", "_", name)
    return stem


def load_app(resources: Path) -> dict:
    forks = json.loads(resources.read_text(encoding="utf-8"))
    apps = [fork for fork in forks if fork["type"] == "APPL"]
    if len(apps) != 1:
        raise SystemExit(f"expected one APPL fork in {resources}, found {len(apps)}")
    return apps[0]


def all_payloads(rsrc_dir: Path) -> list[Path]:
    payloads = sorted(rsrc_dir.glob("*.bin"))
    if not payloads:
        raise SystemExit(f"no *.bin payloads under {rsrc_dir}")
    return payloads


def payload_for(payloads: list[Path], rtype: str, rid: int, name: str | None) -> Path:
    """Return the one extracted payload for a resource.

    The dump name is derived from the resource name, which can differ from the
    JSON name after sanitising, so fall back to the type/ID prefix.
    """
    stem = resource_stem(rtype, rid, name)
    exact = [path for path in payloads if path.stem == stem]
    if len(exact) == 1:
        return exact[0]
    prefix = f"{re.sub(r'[^A-Za-z0-9]', '_', rtype)}_{rid}"
    matches = [path for path in payloads
               if path.stem == prefix or path.stem.startswith(prefix + "_")]
    if len(matches) != 1:
        raise SystemExit(
            f"{rtype} {rid}: expected one payload named {stem}.bin or "
            f"{prefix}_*.bin under {rsrc_dir.parent}, found {len(matches)}")
    return matches[0]


def first_bytes(path: Path, declared: int) -> str:
    data = path.read_bytes()
    if len(data) != declared:
        raise SystemExit(f"{path} is {len(data)} bytes but the index says {declared}")
    return " ".join(f"{byte:02x}" for byte in data[:8])


def sample_ids(ids: list[int]) -> str:
    if len(ids) <= 16:
        return ",".join(str(rid) for rid in ids)
    return ",".join(str(rid) for rid in ids[:8] + ids[-8:])


def survey(app: dict, rsrc_dir: Path) -> tuple[list[dict], dict[str, int]]:
    payloads = all_payloads(rsrc_dir)
    grouped: dict[str, list[dict]] = defaultdict(list)
    keyed: dict[tuple[str, int], Path] = {}
    for resource in app["resources"]:
        grouped[resource["type"]].append(resource)
        path = payload_for(payloads, resource["type"], resource["id"],
                           resource.get("name"))
        if path.stat().st_size != resource["size"]:
            raise SystemExit(f"{path} is {path.stat().st_size} bytes but the index "
                             f"says {resource['size']}")
        keyed[(resource["type"], resource["id"])] = path

    used = set(keyed.values())
    rows = []
    for rtype, resources in grouped.items():
        ids = sorted(resource["id"] for resource in resources)
        largest = min(resources, key=lambda r: (-r["size"], r["id"]))
        path = keyed[(rtype, largest["id"])]
        rows.append({
            "type": rtype,
            "count": len(resources),
            "total_size": sum(resource["size"] for resource in resources),
            "min_id": ids[0],
            "max_id": ids[-1],
            "sample_ids": sample_ids(ids),
            "largest_id": largest["id"],
            "largest_size": largest["size"],
            "first_bytes": first_bytes(path, largest["size"]),
            "classification": "standard" if rtype in STANDARD_TYPES else "custom",
        })

    if len(used) != len(app["resources"]):
        raise SystemExit(
            f"{len(app['resources'])} resources mapped to {len(used)} payloads; "
            "a payload is shared or missing")
    unused = sorted(set(payloads) - used)
    if unused:
        raise SystemExit("payloads not described by resources.json: "
                         + ", ".join(path.name for path in unused))

    rows.sort(key=lambda row: (-row["total_size"], row["type"]))
    totals = {
        "resources": sum(row["count"] for row in rows),
        "types": len(rows),
        "bytes": sum(row["total_size"] for row in rows),
        "standard": sum(1 for row in rows if row["classification"] == "standard"),
        "custom": sum(1 for row in rows if row["classification"] == "custom"),
    }
    if totals["resources"] != len(app["resources"]):
        raise SystemExit(f"row counts sum to {totals['resources']}, "
                         f"index has {len(app['resources'])}")
    if totals["bytes"] != sum(resource["size"] for resource in app["resources"]):
        raise SystemExit("row sizes do not sum to the index sizes")
    return rows, totals


def render(rows: list[dict]) -> str:
    lines = [PREAMBLE.rstrip("\n"), "\t".join(COLUMNS)]
    lines += ["\t".join(str(row[column]) for column in COLUMNS) for row in rows]
    return "\n".join(lines) + "\n"


def command_survey(args: argparse.Namespace) -> int:
    app = load_app(args.resources)
    rows, totals = survey(app, args.rsrc)
    args.output.write_text(render(rows), encoding="utf-8", newline="\n")
    print(f"wrote {totals['types']} types / {totals['resources']} resources / "
          f"{totals['bytes']} bytes to {args.output} "
          f"(standard {totals['standard']}, custom {totals['custom']})")
    return 0


def command_city(args: argparse.Namespace) -> int:
    return cityfile.describe(args.city)


def main(argv=None) -> int:
    argv = list(sys.argv[1:] if argv is None else argv)
    if not argv or argv[0] not in ("survey", "city", "-h", "--help"):
        argv.insert(0, "survey")
    parser = argparse.ArgumentParser(prog="rsrc_survey", description=__doc__.splitlines()[0])
    sub = parser.add_subparsers(dest="command", required=True)

    survey_parser = sub.add_parser("survey", help="write the per-type resource table")
    survey_parser.add_argument("--resources", type=Path,
                               default=Path("reports/resources.json"))
    survey_parser.add_argument("--rsrc", type=Path, default=Path("work/rsrc/app"))
    survey_parser.add_argument("-o", "--output", type=Path,
                               default=Path("reports/resource_types.tsv"))
    survey_parser.set_defaults(run=command_survey)

    city_parser = sub.add_parser("city", help="list a .sc2 file's top-level chunks")
    city_parser.add_argument("city", type=Path, nargs="?",
                             default=Path("work/dos/DEMOCITY.SC2"))
    city_parser.set_defaults(run=command_city)

    args = parser.parse_args(argv)
    return args.run(args)


if __name__ == "__main__":
    sys.exit(main())
