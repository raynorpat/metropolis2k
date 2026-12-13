"""Drive the non-demo MDI save dialogs and restart against private city files."""
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

source = Path(sys.argv[1]).resolve()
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
