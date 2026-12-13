"""Drive the non-demo picker with a private SCDH scenario, leaving the city intact."""
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile


def chunk(name, payload):
    return name + struct.pack(">I", len(payload)) + payload


exe, source = map(Path, sys.argv[1:])
conditions = struct.pack(">IHBBH9iBBHH", 0x80000000, 0, 64, 64, 37,
                         12345, 123, 234, 456, -100, 75, 19, 29, 91, 0, 215, 0, 16)
base = source.read_bytes()[8:]
body = base
body += chunk(b"TEXT", b"\x80\0\0\0Test scenario")
body += chunk(b"TEXT", b"\x81\0\0\0Build a stadium.")
body += chunk(b"SCEN", conditions)
body += chunk(b"PICT", struct.pack(">IHH", 0x80000000, 65, 65) +
              b"".join(bytes([18 + row]) * 65 + b"\xff" for row in range(65)))
with tempfile.TemporaryDirectory() as folder:
    path = Path(folder) / "Test scenario.SCN"
    path.write_bytes(chunk(b"FORM", body))
    originals = {path: path.read_bytes()}
    for name, months, population in (("Victory", 2, 0), ("Deadline", 2, 0xffffffff), ("Invalid", 0, 0)):
        goals = struct.pack(">IHBBHI", 0x80000000, 0, 64, 64, months, population) + bytes(42)
        scenario = path.parent / (name + ".SCN")
        originals[scenario] = chunk(b"FORM", base + chunk(b"SCEN", goals) +
                                    chunk(b"TEXT", b"\x80\0\0\0" + name.encode()) +
                                    chunk(b"PICT", struct.pack(">IHH", 0x80000000, 1, 1) + b"\x12\xff"))
        scenario.write_bytes(originals[scenario])
    subprocess.run([exe, "--scenario-test"], check=True, timeout=25,
                   env=dict(os.environ, SC2K_SCENARIO_FIXTURE=str(path)))
    assert all(p.read_bytes() == original for p, original in originals.items())
    assert (path.parent / "Won.sc2").is_file()
