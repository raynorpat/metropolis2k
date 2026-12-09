"""Inventory and dump classic Mac OS resource forks from an extracted StuffIt tree.

unar writes each resource fork as an AppleDouble side-car (``._Name`` or
``Name.rsrc``) next to the data-fork file ``Name``.  This module pairs them,
parses the resource map, and dumps every resource to a raw file.

Formats: Inside Macintosh I-123 (resource fork); Apple Single / Apple Double
Programmer's Guide (AppleDouble).
"""
from __future__ import annotations

import argparse
import json
import re
import struct
import sys
from pathlib import Path

APPLEDOUBLE_MAGIC = 0x00051607
AD_RESOURCE_FORK = 2
AD_FINDER_INFO = 9


def _u16(data: bytes, offset: int) -> int:
    return struct.unpack_from(">H", data, offset)[0]


def _u32(data: bytes, offset: int) -> int:
    return struct.unpack_from(">I", data, offset)[0]


def _s16(data: bytes, offset: int) -> int:
    return struct.unpack_from(">h", data, offset)[0]


def is_appledouble(data: bytes) -> bool:
    return len(data) >= 26 and _u32(data, 0) == APPLEDOUBLE_MAGIC


def read_appledouble(data: bytes) -> dict[int, bytes]:
    """Return ``{entryID: bytes}`` for an AppleDouble file."""
    if not is_appledouble(data):
        raise ValueError("not an AppleDouble file")
    entries: dict[int, bytes] = {}
    count = _u16(data, 24)
    for i in range(count):
        entry_id, offset, length = struct.unpack_from(">III", data, 26 + 12 * i)
        entries[entry_id] = data[offset:offset + length]
    return entries


def finder_info(entries: dict[int, bytes]) -> dict:
    """Decode the 16-byte FinderInfo record (entry 9): type, creator, flags."""
    info = entries.get(AD_FINDER_INFO, b"")
    if len(info) < 16:
        return {}
    return {"type": info[0:4].decode("latin-1"), "creator": info[4:8].decode("latin-1"), "flags": _u16(info, 8)}


def parse_resource_fork(data: bytes) -> list[dict]:
    """Return one dict per resource: type, id, name, attrs, size, data."""
    if len(data) < 16:
        return []
    data_off, map_off = _u32(data, 0), _u32(data, 4)
    if map_off + 28 > len(data):
        raise ValueError(f"truncated resource map at {map_off:#x}")
    type_list = map_off + _u16(data, map_off + 24)
    name_list = map_off + _u16(data, map_off + 26)
    resources = []
    for t in range(_u16(data, type_list) + 1):
        entry = type_list + 2 + 8 * t
        rtype = data[entry:entry + 4].decode("latin-1")
        refs = type_list + _u16(data, entry + 6)
        for r in range(_u16(data, entry + 4) + 1):
            ref = refs + 12 * r
            name_off = _u16(data, ref + 2)
            attrs_off = _u32(data, ref + 4)
            start = data_off + (attrs_off & 0xFFFFFF)
            size = _u32(data, start)
            name = None
            if name_off != 0xFFFF:
                length = data[name_list + name_off]
                name = data[name_list + name_off + 1:name_list + name_off + 1 + length].decode("mac-roman")
            resources.append({"type": rtype, "id": _s16(data, ref), "name": name, "attrs": attrs_off >> 24,
                              "size": size, "data": data[start + 4:start + 4 + size]})
    return resources


def pair_files(root: Path) -> list[dict]:
    """Return one record per Mac file with its data-fork and AppleDouble paths."""
    records: dict[str, dict] = {}

    def record(key: str, name: str) -> dict:
        return records.setdefault(key, {"name": name, "data_fork": None, "appledouble": None})

    for path in sorted(root.rglob("*")):
        if not path.is_file():
            continue
        with path.open("rb") as handle:
            head = handle.read(26)
        if is_appledouble(head):
            if path.name.startswith("._"):
                base = path.with_name(path.name[2:])
            elif path.suffix.lower() == ".rsrc":
                base = path.with_name(path.name[:-5])
            else:
                base = None
            rec = record(str(base or path), (base or path).name)
            rec["appledouble"] = path
            if base is not None and base.exists():
                rec["data_fork"] = base
        elif not path.name.startswith("._"):
            record(str(path), path.name)["data_fork"] = path
    return list(records.values())


def inventory(root: Path) -> list[dict]:
    """Describe every Mac file under root: Finder type, sizes, resources."""
    items = []
    for rec in pair_files(root):
        item = {"name": rec["name"], "data_fork_size": 0, "resource_fork_size": 0,
                "type": None, "creator": None, "resources": []}
        if rec["data_fork"] is not None:
            item["data_fork_size"] = rec["data_fork"].stat().st_size
        if rec["appledouble"] is not None:
            entries = read_appledouble(rec["appledouble"].read_bytes())
            item.update(finder_info(entries))
            fork = entries.get(AD_RESOURCE_FORK, b"")
            item["resource_fork_size"] = len(fork)
            item["resources"] = [{k: r[k] for k in ("type", "id", "name", "attrs", "size")}
                                 for r in parse_resource_fork(fork)]
        items.append(item)
    return items


def _select(root: Path, file_name: str | None, type_code: str | None) -> dict:
    """Return the one paired record chosen by name or by Finder type."""
    records = pair_files(root)
    if file_name is not None:
        rec = next((r for r in records if r["name"] == file_name), None)
        if rec is None or rec["appledouble"] is None:
            sys.exit(f"no resource fork found for {file_name!r} under {root}")
        return rec
    if len(type_code) != 4:
        sys.exit(f"Finder type must be four characters, not {type_code!r}")
    matches = []
    available = set()
    for rec in records:
        if rec["appledouble"] is None:
            continue
        found = finder_info(read_appledouble(rec["appledouble"].read_bytes())).get("type")
        if found is not None:
            available.add(found)
        if found == type_code:
            matches.append(rec)
    if len(matches) != 1:
        names = ", ".join(repr(r["name"]) for r in matches) or "none"
        catalog = ", ".join(sorted(available)) or "none"
        sys.exit(f"Finder type {type_code!r}: expected exactly one file, found {len(matches)} "
                 f"({names}); available types: {catalog}")
    return matches[0]


def dump(root: Path, out_dir: Path, *, file_name: str | None = None,
         type_code: str | None = None) -> list[Path]:
    """Write every resource of one Mac file to out_dir.

    Select the file by name (``file_name``) or by Finder type (``type_code``);
    exactly one selector must be given.
    """
    if (file_name is None) == (type_code is None):
        sys.exit("give exactly one selector: file_name= (CLI --file) or type_code= (CLI --type)")
    rec = _select(root, file_name, type_code)
    entries = read_appledouble(rec["appledouble"].read_bytes())
    out_dir.mkdir(parents=True, exist_ok=True)
    written = []
    for r in parse_resource_fork(entries.get(AD_RESOURCE_FORK, b"")):
        stem = f"{re.sub(r'[^A-Za-z0-9]', '_', r['type'])}_{r['id']}"
        if r["name"]:
            stem += "_" + re.sub(r"[^A-Za-z0-9 .-]", "_", r["name"])
        path = out_dir / f"{stem}.bin"
        path.write_bytes(r["data"])
        written.append(path)
    return written


def main(argv=None) -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    commands = parser.add_subparsers(dest="command", required=True)
    inv = commands.add_parser("inventory", help="list every file and its resources as JSON")
    inv.add_argument("extracted", type=Path)
    inv.add_argument("-o", "--output", type=Path)
    dump_parser = commands.add_parser("dump", help="write one file per resource")
    dump_parser.add_argument("extracted", type=Path)
    selector = dump_parser.add_mutually_exclusive_group(required=True)
    selector.add_argument("--file", help="Mac file name whose resources to dump")
    selector.add_argument("--type", dest="type_code", metavar="CODE",
                          help="Finder type of the single file to dump")
    dump_parser.add_argument("-o", "--output", type=Path, required=True)
    args = parser.parse_args(argv)
    if args.command == "inventory":
        text = json.dumps(inventory(args.extracted), indent=2)
        if args.output is None:
            print(text)
        else:
            args.output.parent.mkdir(parents=True, exist_ok=True)
            args.output.write_text(text, encoding="utf-8")
            print(f"wrote {args.output}")
    else:
        print(f"wrote {len(dump(args.extracted, args.output, file_name=args.file, type_code=args.type_code))} "
              f"resources to {args.output}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
