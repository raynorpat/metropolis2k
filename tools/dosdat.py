"""Read the file index of the DOS SimCity 2000 SC2000.DAT container.

The index is a run of 16-byte records at offset 0: a 12-byte name and a 32-bit
offset.  The byte order of the offset is detected from whether the offsets rise;
little-endian is the documented order and is also the fallback, with a warning
when neither reading rises.

Subcommands:
  index    write the name/offset/size table (the default when none is given)
  extract  write every payload to <output>/<name>
"""
from __future__ import annotations

import argparse
import struct
import sys
from pathlib import Path


def is_name(field: bytes) -> bool:
    """Names are padded with NUL bytes or spaces."""
    name = field.rstrip(b"\x00 ")
    return name != b"" and all(0x20 <= c < 0x7F for c in name)


def index(data: bytes, order: str) -> list[tuple[str, int]]:
    """Return (name, offset) pairs until the first record that is not a name."""
    out = []
    offset = 0
    while offset + 16 <= len(data):
        name, value = struct.unpack_from(order + "12sI", data, offset)
        if not is_name(name):
            break
        out.append((name.decode("ascii").rstrip("\x00 "), value))
        offset += 16
    return out


def rising(entries: list[tuple[str, int]]) -> bool:
    return len(entries) >= 2 and all(a[1] < b[1] for a, b in zip(entries, entries[1:]))


def pick(data: bytes) -> str:
    """Return the byte order whose offsets increase, preferring little-endian."""
    little, big = index(data, "<"), index(data, ">")
    if rising(little) or not rising(big):
        return "<"
    return ">"


def validate(entries: list[tuple[str, int]], size: int) -> None:
    """Reject an index that cannot describe payloads inside a size-byte file."""
    if not entries:
        raise SystemExit("empty index: no 16-byte name/offset records at offset 0")
    first = entries[0][1]
    index_end = 16 * len(entries)
    if first < index_end:
        raise SystemExit(
            f"first offset {first:#x} lies inside the {index_end:#x}-byte index")
    for position, (a, b) in enumerate(zip(entries, entries[1:])):
        if a[1] >= b[1]:
            raise SystemExit(
                f"offsets are not strictly increasing at entry {position}: "
                f"{a[1]:#x} then {b[1]:#x}")
    last = entries[-1][1]
    if last >= size:
        raise SystemExit(
            f"last offset {last:#x} is past the end of the {size:#x}-byte file")


def spans(entries: list[tuple[str, int]], size: int) -> list[tuple[str, int, int]]:
    """Return (name, offset, size) with the last payload running to EOF."""
    out = []
    for position, (name, offset) in enumerate(entries):
        end = entries[position + 1][1] if position + 1 < len(entries) else size
        out.append((name, offset, end - offset))
    return out


def load(dat: Path) -> tuple[bytes, list[tuple[str, int]], str]:
    """Read and validate a container, returning its bytes, entries and order."""
    data = dat.read_bytes()
    size = len(data)
    little, big = index(data, "<"), index(data, ">")
    order = pick(data)
    entries = little if order == "<" else big
    if not rising(little) and not rising(big):
        print(
            "warning: offsets rise in neither byte order "
            f"(little-endian {len(little)} entries, big-endian {len(big)} entries); "
            "assuming little-endian",
            file=sys.stderr,
        )
    validate(entries, size)
    return data, entries, order


def extract(data: bytes, entries: list[tuple[str, int]], out_dir: Path) -> int:
    """Write every payload under out_dir, refusing duplicate or unsafe names."""
    table = spans(entries, len(data))
    seen: set[str] = set()
    for name, _, _ in table:
        if name in seen:
            raise SystemExit(f"duplicate entry name: {name!r}")
        if name in (".", "..") or "/" in name or "\\" in name:
            raise SystemExit(f"unsafe entry name: {name!r}")
        seen.add(name)
    out_dir.mkdir(parents=True, exist_ok=True)
    for name, offset, size in table:
        (out_dir / name).write_bytes(data[offset:offset + size])
    return len(table)


def command_index(args: argparse.Namespace) -> int:
    data, entries, order = load(args.dat)
    lines = [f"{name}\t{offset:#x}\t{size:#x}" for name, offset, size in spans(entries, len(data))]
    text = "\n".join(["name\toffset\tsize"] + lines)
    if args.output is None:
        print(text)
    else:
        args.output.write_text(text + "\n", encoding="utf-8", newline="\n")
        print(
            f"wrote {len(entries)} entries to {args.output} "
            f"({'little' if order == '<' else 'big'}-endian offsets)")
    return 0


def command_extract(args: argparse.Namespace) -> int:
    data, entries, _ = load(args.dat)
    count = extract(data, entries, args.output)
    print(f"wrote {count} files to {args.output}")
    return 0


def main(argv=None) -> int:
    argv = list(sys.argv[1:] if argv is None else argv)
    if not argv or argv[0] not in ("index", "extract", "-h", "--help"):
        argv.insert(0, "index")
    parser = argparse.ArgumentParser(prog="dosdat", description=__doc__.splitlines()[0])
    sub = parser.add_subparsers(dest="command", required=True)

    index_parser = sub.add_parser("index", help="write the name/offset/size table")
    index_parser.add_argument("dat", type=Path)
    index_parser.add_argument("-o", "--output", type=Path)
    index_parser.set_defaults(run=command_index)

    extract_parser = sub.add_parser("extract", help="write every payload to a directory")
    extract_parser.add_argument("dat", type=Path)
    extract_parser.add_argument("-o", "--output", type=Path, required=True)
    extract_parser.set_defaults(run=command_extract)

    args = parser.parse_args(argv)
    return args.run(args)


if __name__ == "__main__":
    sys.exit(main())
