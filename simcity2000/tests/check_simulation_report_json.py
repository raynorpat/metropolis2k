"""Independently parse the C++ fixture as JSON and verify its canonical records."""
import hashlib
import json
import struct
import subprocess
import sys

raw = subprocess.run([sys.argv[1], "--emit-fixture"], check=True, capture_output=True).stdout
report = json.loads(raw.decode("utf-8"))
assert report["schema"] == "sc2k-report-v1"
assert report["metadata"]["city-path"] == "city folder/城市.sc2"
assert report["metadata"]["escaping"] == chr(34) + chr(92) + chr(10) + chr(0)
assert report["summary"]["population"] == 12345
assert report["summary"]["treasury"] == -123
assert report["summary"]["layers"]["XPOP"]["size"] == 1024
assert report["summary"]["layers"]["XPOP"]["sum"] == 91
record = bytes.fromhex(report["record_hex"])
assert hashlib.sha256(record).hexdigest() == report["record_sha256"]
position = 0

def take(size):
    global position
    chunk = record[position:position + size]
    assert len(chunk) == size
    position += size
    return chunk

def number(fmt):
    return struct.unpack(fmt, take(struct.calcsize(fmt)))[0]

def blob():
    return take(number("<I"))

def text():
    return blob().decode("utf-8")

def fields():
    pairs = [(text(), text()) for _ in range(number("<I"))]
    assert pairs == sorted(pairs) and len(dict(pairs)) == len(pairs)
    return dict(pairs)

assert text() == "sc2k-report-record-v1"
assert text() == report["engine_contract"]
assert text() == report["build_identity"]
assert text() == report["policy"]
assert fields() == report["artifacts"]
assert fields() == report["configuration"]
assert [number("<I") for _ in range(5)] == [report["start"][key] for key in ("steps", "year", "month", "phase", "season")]
seeds = [number(fmt) for fmt in ("<I", "<I", "<H")]
assert seeds == [report["initial_random"][key] for key in ("game", "crt", "feedback")]
assert number("<I") == report["requested"]
assert number("<I") == report["completed"]
assert number("<B") == 0 and report["outcome"] == "requested-complete"
assert text() == report["stop_reason"]
assert number("<B") == 0 and report["attempt"] is None
payload = blob()
assert hashlib.sha256(payload).hexdigest() == report["gameplay_sha256"]
assert fields() == report["metadata"]
assert number("<I") == report["trace"]["limit"]
assert number("<Q") == report["trace"]["total"]
assert number("<I") == 0 and report["trace"]["entries"] == []
assert position == len(record)

def encoded(value):
    value = value.encode("utf-8")
    return struct.pack("<I", len(value)) + value

configuration = encoded("sc2k-report-configuration-v1") + encoded(report["policy"])
configuration += struct.pack("<I", len(report["configuration"]))
for key, value in sorted(report["configuration"].items()):
    configuration += encoded(key) + encoded(value)
configuration += struct.pack("<IIH", *seeds)
assert hashlib.sha256(configuration).hexdigest() == report["configuration_sha256"]
layer = bytes(1023) + bytes([91])
assert hashlib.sha256(struct.pack("<I", len(layer)) + layer).hexdigest() == report["summary"]["layers"]["XPOP"]["sha256"]
print("JSON, record, gameplay, configuration and independent XPOP hash verified")
