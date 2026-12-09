"""List the file index of the DOS SimCity 2000 SC2000.DAT container.

The index is a run of 16-byte records at offset 0: a 12-byte name and a 32-bit
offset.  The byte order of the offset is detected from whether the offsets rise;
little-endian is the documented order and is also the fallback, with a warning
when neither reading rises.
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


def main(argv=None) -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("dat", type=Path)
    parser.add_argument("-o", "--output", type=Path)
    args = parser.parse_args(argv)
    data = args.dat.read_bytes()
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
    lines = []
    for position, (name, offset) in enumerate(entries):
        end = entries[position + 1][1] if position + 1 < len(entries) else size
        lines.append(f"{name}\t{offset:#x}\t{end - offset:#x}")
    text = "\n".join(["name\toffset\tsize"] + lines)
    if args.output is None:
        print(text)
    else:
        args.output.write_text(text + "\n", encoding="utf-8", newline="\n")
        print(f"wrote {len(entries)} entries to {args.output} ({'little' if order == '<' else 'big'}-endian offsets)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
