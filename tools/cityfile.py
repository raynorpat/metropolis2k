"""Parse and describe SimCity 2000 `.sc2` city files.

The file is an IFF `FORM` of type `SCDH`, followed by top-level chunks.  Chunks
are RLE-compressed except `ALTM` and `CNAM` (and the scenario-only `TEXT`,
`SCEN`, `PICT` and `TMPL` chunks), using the OpenCity2k/SC2k-docs rules: a first
byte in 1..127 is a literal count, 129..255 repeats the next byte
`value - 127` times.  Known chunks are checked against the specification's
uncompressed lengths.

`python tools/cityfile.py work/dos/DEMOCITY.SC2` prints the chunk table that the
survey's `city` subcommand used to print itself.
"""
from __future__ import annotations

import argparse
import sys
from pathlib import Path

# Uncompressed top-level chunk lengths from the SC2k-docs specification.
CITY_CHUNK_LENGTHS = {
    "CNAM": 32, "MISC": 4800, "ALTM": 32768, "XTER": 16384, "XBLD": 16384,
    "XZON": 16384, "XUND": 16384, "XTXT": 16384, "XLAB": 6400, "XMIC": 1200,
    "XTHG": 480, "XBIT": 16384, "XTRF": 4096, "XPLT": 4096, "XVAL": 4096,
    "XCRM": 4096, "XPLC": 1024, "XFIR": 1024, "XPOP": 1024, "XROG": 1024,
    "XGRP": 3328,
}
# ALTM/CNAM are stored raw in city files; scenario files store their extra
# chunks raw as well.
CITY_UNCOMPRESSED = frozenset({"ALTM", "CNAM", "TEXT", "SCEN", "PICT", "TMPL"})


def rle_decode(data: bytes) -> bytes:
    """Decode the SC2 RLE variant: 1..127 literal bytes, 129..255 repeats."""
    out = bytearray()
    position = 0
    while position < len(data):
        code = data[position]
        position += 1
        if code == 0:
            raise SystemExit(f"zero RLE literal count at compressed offset {position - 1}")
        if code < 128:
            if position + code > len(data):
                raise SystemExit(
                    f"truncated RLE literal at compressed offset {position - 1}")
            out += data[position:position + code]
            position += code
        else:
            if position >= len(data):
                raise SystemExit("truncated RLE repeat at the end of the chunk")
            out += bytes([data[position]]) * (code - 127)
            position += 1
    return bytes(out)


def parse_city(path: Path) -> tuple[int, list[dict]]:
    data = path.read_bytes()
    if len(data) < 12 or data[:4] != b"FORM":
        raise SystemExit(f"{path} does not start with FORM")
    declared = int.from_bytes(data[4:8], "big")
    if declared != len(data) - 8:
        raise SystemExit(
            f"FORM size {declared:#x} does not match {len(data) - 8:#x} data bytes")
    if data[8:12] != b"SCDH":
        raise SystemExit(f"{path} FORM type is {data[8:12]!r}, not SCDH")

    chunks = []
    offset = 12
    while offset < len(data):
        if offset + 8 > len(data):
            raise SystemExit(f"truncated chunk header at {offset:#x}")
        chunk_id = data[offset:offset + 4].decode("latin-1")
        size = int.from_bytes(data[offset + 4:offset + 8], "big")
        end = offset + 8 + size
        if end > len(data):
            raise SystemExit(f"chunk {chunk_id!r} at {offset:#x} runs past EOF")
        payload = data[offset + 8:end]
        raw = payload if chunk_id in CITY_UNCOMPRESSED else rle_decode(payload)
        expected = CITY_CHUNK_LENGTHS.get(chunk_id)
        if expected is not None and len(raw) != expected:
            raise SystemExit(
                f"chunk {chunk_id!r} at {offset:#x} expands to {len(raw)} bytes, "
                f"specification says {expected}")
        chunks.append({"id": chunk_id, "offset": offset, "size": size,
                       "uncompressed": len(raw),
                       "stored": "raw" if chunk_id in CITY_UNCOMPRESSED else "rle"})
        offset = end
    return len(data), chunks


def describe(path: Path) -> int:
    """Print the chunk table and validate the city's accepted shape."""
    total, chunks = parse_city(path)
    if len(chunks) < 12:
        raise SystemExit(f"only {len(chunks)} chunks found in {path}")
    by_id = {chunk["id"]: chunk for chunk in chunks}
    if by_id.get("MISC", {}).get("offset") != 0xC:
        raise SystemExit("MISC does not start at 0xc")
    if "XGRP" not in by_id:
        raise SystemExit("XGRP chunk is missing")
    print(f"FORM {total} bytes, SCDH, {len(chunks)} chunks")
    print("id\toffset\tstored_size\tuncompressed\tstored")
    for chunk in chunks:
        print(f"{chunk['id']}\t{chunk['offset']:#x}\t{chunk['size']}\t"
              f"{chunk['uncompressed']}\t{chunk['stored']}")
    print(f"XGRP at {by_id['XGRP']['offset']:#x}")
    return 0


def main(argv=None) -> int:
    parser = argparse.ArgumentParser(prog="cityfile", description=__doc__.splitlines()[0])
    parser.add_argument("city", type=Path, nargs="?",
                        default=Path("work/dos/DEMOCITY.SC2"))
    args = parser.parse_args(sys.argv[1:] if argv is None else argv)
    return describe(args.city)


if __name__ == "__main__":
    sys.exit(main())
