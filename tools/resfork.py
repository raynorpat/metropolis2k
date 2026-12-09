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
AD_VERSION = 0x00020000
AD_RESOURCE_FORK = 2
AD_FINDER_INFO = 9


def _unpack(fmt: str, size: int, data: bytes, offset: int, what: str) -> int:
    """Unpack one big-endian field, converting truncation into a ValueError."""
    if offset < 0 or offset + size > len(data):
        raise ValueError(f"truncated {what}: need {size} bytes at {offset:#x}, "
                         f"file is {len(data):#x} bytes")
    return struct.unpack_from(fmt, data, offset)[0]


def _u16(data: bytes, offset: int, what: str = "16-bit value") -> int:
    return _unpack(">H", 2, data, offset, what)


def _u32(data: bytes, offset: int, what: str = "32-bit value") -> int:
    return _unpack(">I", 4, data, offset, what)


def _s16(data: bytes, offset: int, what: str = "signed 16-bit value") -> int:
    return _unpack(">h", 2, data, offset, what)


def is_appledouble(data: bytes) -> bool:
    return len(data) >= 26 and _u32(data, 0, "AppleDouble magic") == APPLEDOUBLE_MAGIC


def read_appledouble(data: bytes) -> dict[int, bytes]:
    """Return ``{entryID: bytes}`` for an AppleDouble file."""
    if not is_appledouble(data):
        raise ValueError("not an AppleDouble file")
    version = _u32(data, 4, "AppleDouble version")
    if version != AD_VERSION:
        raise ValueError(f"unsupported AppleDouble version {version:#010x}; "
                         f"expected {AD_VERSION:#010x}")
    count = _u16(data, 24, "AppleDouble entry count")
    table_end = 26 + 12 * count
    if table_end > len(data):
        raise ValueError(f"truncated AppleDouble entry table: {count} entries need "
                         f"{table_end} bytes, file is {len(data)}")
    entries: dict[int, bytes] = {}
    for i in range(count):
        descriptor = 26 + 12 * i
        entry_id = _u32(data, descriptor, f"AppleDouble entry {i} ID")
        offset = _u32(data, descriptor + 4, f"AppleDouble entry {entry_id} offset")
        length = _u32(data, descriptor + 8, f"AppleDouble entry {entry_id} length")
        if offset + length > len(data):
            raise ValueError(f"truncated AppleDouble entry {entry_id}: bytes "
                             f"{offset:#x}..{offset + length:#x}, file is {len(data):#x}")
        entries[entry_id] = data[offset:offset + length]
    return entries


def finder_info(entries: dict[int, bytes]) -> dict:
    """Decode the 16-byte FinderInfo record (entry 9): type, creator, flags.

    Records without FinderInfo, and records whose type and creator are all NUL,
    report ``None`` for those fields.  ``flags`` is always present.
    """
    info = entries.get(AD_FINDER_INFO, b"")
    if len(info) < 16:
        return {"type": None, "creator": None, "flags": None}
    flags = _u16(info, 8, "Finder flags")
    if not any(info[:8]):
        return {"type": None, "creator": None, "flags": flags}
    return {"type": info[0:4].decode("latin-1"),
            "creator": info[4:8].decode("latin-1"), "flags": flags}


def parse_resource_fork(data: bytes) -> list[dict]:
    """Return one dict per resource: type, id, name, attrs, size, data."""
    if len(data) < 16:
        raise ValueError(f"truncated resource fork header: need 16 bytes, file is {len(data)}")
    data_off = _u32(data, 0, "resource fork data offset")
    map_off = _u32(data, 4, "resource fork map offset")
    data_len = _u32(data, 8, "resource fork data length")
    map_len = _u32(data, 12, "resource fork map length")
    if data_off < 16:
        raise ValueError(f"invalid resource fork: data offset {data_off:#x} overlaps the header")
    if map_off < 16:
        raise ValueError(f"invalid resource fork: map offset {map_off:#x} overlaps the header")
    map_end = map_off + map_len
    if map_len < 28 or map_off + 28 > len(data):
        raise ValueError(f"truncated resource map at {map_off:#x}: map header needs 28 bytes, "
                         f"map length is {map_len:#x}, file is {len(data):#x} bytes")
    if map_end > len(data):
        raise ValueError(f"truncated resource map at {map_off:#x}: map length {map_len:#x} "
                         f"extends past the end of the file at {len(data):#x}")
    data_end = data_off + data_len
    if data_end > len(data):
        raise ValueError(f"truncated resource data at {data_off:#x}: data length {data_len:#x} "
                         f"extends past the end of the file at {len(data):#x}")

    type_list = map_off + _u16(data, map_off + 24, "resource map type-list offset")
    name_list = map_off + _u16(data, map_off + 26, "resource map name-list offset")
    if not (map_off <= type_list and type_list + 2 <= map_end):
        raise ValueError(f"invalid resource fork: type list at {type_list:#x} is outside "
                         f"the map {map_off:#x}..{map_end:#x}")
    # A fork with no names points the name list one past the end of the map.
    if not (map_off <= name_list <= map_end):
        raise ValueError(f"invalid resource fork: name list at {name_list:#x} is outside "
                         f"the map {map_off:#x}..{map_end:#x}")

    type_count = _u16(data, type_list, "resource type count")
    if type_count == 0xFFFF:
        return []
    resources = []
    for t in range(type_count + 1):
        entry = type_list + 2 + 8 * t
        if entry + 8 > map_end:
            raise ValueError(f"truncated type entry {t} at {entry:#x}: needs 8 bytes, "
                             f"map ends at {map_end:#x}")
        rtype = data[entry:entry + 4].decode("latin-1")
        ref_count = _u16(data, entry + 4, f"reference count for type {rtype!r}")
        refs = type_list + _u16(data, entry + 6, f"reference-list offset for type {rtype!r}")
        for r in range(ref_count + 1):
            ref = refs + 12 * r
            if ref + 12 > map_end:
                raise ValueError(f"truncated reference {r} for type {rtype!r} at {ref:#x}: "
                                 f"needs 12 bytes, map ends at {map_end:#x}")
            rid = _s16(data, ref, f"resource ID for type {rtype!r} reference {r}")
            name_off = _u16(data, ref + 2, f"name offset for resource {rtype} {rid}")
            attrs_off = _u32(data, ref + 4, f"attributes and data offset for {rtype} {rid}")
            start = data_off + (attrs_off & 0xFFFFFF)
            if start + 4 > data_end:
                raise ValueError(f"truncated data length for resource {rtype} {rid} at "
                                 f"{start:#x}: data area ends at {data_end:#x}")
            size = _u32(data, start, f"data length for resource {rtype} {rid}")
            payload_end = start + 4 + size
            if payload_end > data_end:
                raise ValueError(f"truncated data for resource {rtype} {rid}: payload ends "
                                 f"at {payload_end:#x}, data area ends at {data_end:#x}")
            name = None
            if name_off != 0xFFFF:
                name_start = name_list + name_off
                if name_start + 1 > map_end:
                    raise ValueError(f"truncated name for resource {rtype} {rid} at "
                                     f"{name_start:#x}: name list ends at {map_end:#x}")
                length = data[name_start]
                if name_start + 1 + length > map_end:
                    raise ValueError(f"truncated name for resource {rtype} {rid} at "
                                     f"{name_start:#x}: {length} bytes run past the name "
                                     f"list at {map_end:#x}")
                name = data[name_start + 1:name_start + 1 + length].decode("mac-roman")
            resources.append({"type": rtype, "id": rid, "name": name, "attrs": attrs_off >> 24,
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
                "type": None, "creator": None, "flags": None, "resources": []}
        if rec["data_fork"] is not None:
            item["data_fork_size"] = rec["data_fork"].stat().st_size
        if rec["appledouble"] is not None:
            entries = read_appledouble(rec["appledouble"].read_bytes())
            item.update(finder_info(entries))
            fork = entries.get(AD_RESOURCE_FORK, b"")
            item["resource_fork_size"] = len(fork)
            if fork:
                item["resources"] = [{k: r[k] for k in ("type", "id", "name", "attrs", "size")}
                                     for r in parse_resource_fork(fork)]
        items.append(item)
    items.sort(key=lambda item: item["name"])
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
    exactly one selector must be given.  ``out_dir`` should be a fresh
    directory; ``dump`` does not remove stale files from an earlier run.
    """
    if (file_name is None) == (type_code is None):
        sys.exit("give exactly one selector: file_name= (CLI --file) or type_code= (CLI --type)")
    rec = _select(root, file_name, type_code)
    entries = read_appledouble(rec["appledouble"].read_bytes())
    planned: list[tuple[str, dict]] = []
    seen: set[str] = set()
    for r in parse_resource_fork(entries.get(AD_RESOURCE_FORK, b"")):
        if r["type"] == "CODE":
            stem = f"CODE_{r['id']}"
        else:
            stem = f"{re.sub(r'[^A-Za-z0-9]', '_', r['type'])}_{r['id']}"
            if r["name"]:
                stem += "_" + re.sub(r"[^A-Za-z0-9 .-]", "_", r["name"])
        if stem in seen:
            raise ValueError(f"dump output collision: {stem!r} is produced by more than "
                             f"one resource; refusing to overwrite")
        seen.add(stem)
        planned.append((stem, r))
    out_dir.mkdir(parents=True, exist_ok=True)
    written = []
    for stem, r in planned:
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
            args.output.write_text(text + "\n", encoding="utf-8", newline="\n")
            print(f"wrote {args.output}")
    else:
        print(f"wrote {len(dump(args.extracted, args.output, file_name=args.file, type_code=args.type_code))} "
              f"resources to {args.output}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
