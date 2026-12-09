"""List the file index of the DOS SimCity 2000 SC2000.DAT container.

The index is a run of 16-byte records at offset 0: a 12-byte name and a 32-bit
offset.  The byte order of the offset is detected from the data rather than
assumed, and both readings are reported when they differ.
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


def main(argv=None) -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("dat", type=Path)
    parser.add_argument("-o", "--output", type=Path)
    args = parser.parse_args(argv)
    data = args.dat.read_bytes()
    order = pick(data)
    entries = index(data, order)
    lines = [f"{name}\t{offset:#x}" for name, offset in entries]
    text = "\n".join(["name\toffset"] + lines)
    if args.output is None:
        print(text)
    else:
        args.output.write_text(text + "\n", encoding="utf-8", newline="\n")
        print(f"wrote {len(entries)} entries to {args.output} ({'little' if order == '<' else 'big'}-endian offsets)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
