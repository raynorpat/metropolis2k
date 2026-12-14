"""Run the supplied demo through fresh processes and verify committed evolution."""
import hashlib
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import time

if not __debug__:
    raise RuntimeError("Replay verification requires enabled Python assertions")

exe, directory, manifest, *counts = sys.argv[1:]
root = Path(directory)
sources = {"city": "DEMOCITY.SC2", "sprites-special": "SPECIAL.DAT",
           "sprites-large": "LARGE.DAT", "sprites-smallmed": "SMALLMED.DAT"}


def hashes():
    return {role: hashlib.sha256((root / name).read_bytes()).hexdigest()
            for role, name in sources.items()}


def run(ticks, report):
    start = time.monotonic()
    subprocess.run([exe, "--city", root / sources["city"], "--ticks", str(ticks),
                    "--seed-game", "1", "--seed-crt", "1", "--seed-feedback", "1",
                    "--growth-root-cost", "0", "--trace-limit", "0", "--report", report],
                   check=True)
    data = json.loads(report.read_bytes())
    summary = data["summary"]
    print(ticks, round(time.monotonic()-start, 3), summary["population"],
          summary["treasury"], summary["utilities"], data["gameplay_sha256"], flush=True)
    assert data["requested"] == data["completed"] == ticks
    assert data["outcome"] == "requested-complete" and data["attempt"] is None
    assert data["start"]["steps"] == 9610
    steps = 9610 + ticks
    calendar = summary["calendar"]
    assert (calendar["steps"], calendar["phase"], calendar["month"], calendar["year"]) == (
        steps, steps % 25, steps // 25 % 12, 1950 + steps // 300)
    assert data["initial_random"] == dict(game=1, crt=1, feedback=1)
    assert data["build_identity"] == identity
    assert all(data["artifacts"][role] == digest for role, digest in before.items())
    assert data["metadata"]["host.outstanding-bindings"] == "0"
    return data


before = hashes()
identity = "sc2k-build-v1:" + hashlib.sha256(Path(manifest).read_bytes()).hexdigest()
with tempfile.TemporaryDirectory(prefix="demo evolution ") as temp:
    first, second = Path(temp) / "first.json", Path(temp) / "second.json"
    initial = run(0, first)
    for count in map(int, counts):
        current = run(count, first)
        run(count, second)
        subprocess.run([exe, "--compare", first, second], check=True)
        for field in ("engine_contract", "policy", "configuration", "artifacts"):
            assert current[field] == initial[field], field
        state = current["summary"]
        assert state["random"] != initial["summary"]["random"]
        assert state["population"] > 0
        assert state["utilities"]["powerCapacity"] > 0
        assert state["utilities"]["waterSupply"] > 0
        for layer in ("XBLD", "XTRF", "XPLT", "XVAL", "XCRM", "XPOP"):
            assert state["layers"][layer]["sha256"] != initial["summary"]["layers"][layer]["sha256"], layer
        for key, layer in (("landValue", "XVAL"), ("crime", "XCRM"), ("pollution", "XPLT")):
            assert state["statistics"][key] == state["layers"][layer]["sum"], key
        if count >= 300:
            assert state["layers"]["XZON"] != initial["summary"]["layers"]["XZON"]
            assert state["treasury"] != initial["summary"]["treasury"]
assert hashes() == before
