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
body = source.read_bytes()[8:]
body += chunk(b"TEXT", b"\x80\0\0\0Test scenario")
body += chunk(b"TEXT", b"\x81\0\0\0Build a stadium.")
body += chunk(b"SCEN", conditions)
with tempfile.TemporaryDirectory() as folder:
    path = Path(folder) / "Test scenario.SCN"
    path.write_bytes(chunk(b"FORM", body))
    subprocess.run([exe, "--scenario-test"], check=True, timeout=25,
                   env=dict(os.environ, SC2K_SCENARIO_FIXTURE=str(path)))
