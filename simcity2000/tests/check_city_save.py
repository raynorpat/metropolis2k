"""Drive the non-demo MDI save dialogs and restart against private city files."""
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

if not __debug__:
    raise RuntimeError("Save verification requires enabled Python assertions")

source, runner = (Path(arg).resolve() for arg in sys.argv[1:])
with tempfile.TemporaryDirectory(prefix="sc2k-save-") as folder:
    root = Path(folder).resolve()
    exe = root / source.name
    shutil.copy2(source, exe)
    shutil.copytree(source.parent / "data_files", root / "data_files")
    fixture = root / "data_files" / "DEMOCITY.SC2"
    before = fixture.read_bytes()
    saves = root / "saves"
    saves.mkdir()
    for mode in ("--save-lifecycle", "--save-reopen"):
        try:
            result = subprocess.run([exe, mode], cwd=root, timeout=20, capture_output=True,
                                    env=dict(os.environ, SC2K_SAVE_FIXTURE=str(saves)))
        except subprocess.TimeoutExpired as exc:
            raise RuntimeError(exc.stderr) from exc
        if result.returncode:
            raise RuntimeError((result.returncode, result.stderr))
        assert fixture.read_bytes() == before
        assert {p.name for p in saves.iterdir()} == {"First city.sc2", "Second city.sc2", "New city.sc2", "Terrain.sc2"}

    # Run the actual desktop saves in a fresh process, including the map
    # converted to a Hard city in the editor.
    cases = [
        ("New city.sc2", 0, 1900, 20000),
        ("Terrain.sc2", 0, 2050, 8500),
        ("Second city.sc2", 9610, 1982, None),
    ]
    for name, start, year, cash in cases:
        city = saves / name
        original = city.read_bytes()
        report = root / (name + ".json")
        subprocess.run([runner, "--city", city, "--assets", root / "data_files",
                        "--ticks", "1500", "--seed-game", "1", "--seed-crt", "1",
                        "--seed-feedback", "1", "--growth-root-cost", "0",
                        "--trace-limit", "0", "--report", report], cwd=root,
                       check=True, timeout=30)
        data = json.loads(report.read_bytes())
        state = data["summary"]
        assert city.read_bytes() == original, name
        assert data["outcome"] == "requested-complete" and data["completed"] == 1500, name
        assert data["start"]["steps"] == start, (name, data["start"])
        assert state["calendar"]["steps"] == start + 1500, (name, state["calendar"])
        assert state["calendar"]["year"] == year + 5, (name, state["calendar"])
        if cash is None:
            assert state["population"] > 0 and state["utilities"]["powerCapacity"] > 0, name
        else:
            assert state["treasury"] == cash, (name, state["treasury"])
        print(name, state["calendar"]["year"], state["treasury"], state["population"])
    assert fixture.read_bytes() == before
