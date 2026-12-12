"""List static MFC command bindings in the supplied Win95 demo."""

import argparse
import hashlib
from pathlib import Path
import struct

import pefile

from probe_win32_dispatch import HASH, resolve


def bindings(pe, root):
    base = pe.OPTIONAL_HEADER.ImageBase
    seen = set()
    while root:
        if root in seen:
            raise ValueError("message map cycle")
        seen.add(root)
        parent, entry = struct.unpack("<II", pe.get_data(root - base, 8))
        while True:
            msg, code, first, last, sig, target = struct.unpack("<6I", pe.get_data(entry - base, 24))
            if not sig:
                break
            if msg == 0x111 and code in (0, 0xffffffff):
                yield root, "update" if code else "command", first, last, resolve(pe, target)
            entry += 24
        root = parent


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--exe", type=Path, required=True)
    args = parser.parse_args()
    data = args.exe.read_bytes()
    if hashlib.sha256(data).hexdigest() != HASH:
        parser.error("unexpected Win95 demo SHA-256")
    main_ids = {*range(32768, 32790), 32791, 32792, *range(32801, 32807),
                32917, 32934, 32919, 32920, 32893, *range(57664, 57668)}
    observed = set()
    print("chain\tmap\tkind\tfirst\tlast\ttarget")
    with pefile.PE(data=data) as pe:
        for name, root in (("frame", 0x4bb000), ("view", 0x4bc210), ("app", 0x4c6590)):
            for owner, kind, first, last, target in bindings(pe, root):
                print(name, f"{owner:08X}", kind, first, last, f"{target:08X}", sep="\t")
                if kind == "command":
                    observed.update(i for i in main_ids if first <= i <= last)
    print(f"# Menu 3 matched {len(observed)}/{len(main_ids)}, missing {sorted(main_ids - observed)}")


if __name__ == "__main__":
    main()
