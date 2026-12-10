"""Bounded black-box startup check; no UI automation or game assets in source."""

import argparse
from pathlib import Path
import shutil
import subprocess
import tempfile


def run(exe: Path, case: str) -> None:
    # A different working directory proves assets are executable-relative.
    with tempfile.TemporaryDirectory(prefix="sc2k_launch_") as scratch:
        root = Path(scratch).resolve()
        assert root.parent == Path(tempfile.gettempdir()).resolve()
        target = exe
        if case != "success":
            target = root / exe.name
            shutil.copy2(exe, target)
            assets = root / "data_files"
            shutil.copytree(exe.parent / "data_files", assets)
            city = assets / "DEMOCITY.SC2"
            if case == "missing-city":
                city.unlink()
            else:
                payload = bytearray(city.read_bytes())
                pos = 12
                while pos + 8 <= len(payload):
                    size = int.from_bytes(payload[pos + 4:pos + 8], "big")
                    if payload[pos:pos + 4] == b"MISC":
                        payload[pos + 8] = 0  # invalid RLE control
                        break
                    pos += 8 + size
                else:
                    raise RuntimeError("fixture city has no MISC chunk")
                city.write_bytes(payload)
        startup = subprocess.STARTUPINFO()
        startup.dwFlags = subprocess.STARTF_USESHOWWINDOW
        startup.wShowWindow = 0
        try:
            result = subprocess.run(
                [str(target), "--smoke-test"], cwd=root,
                capture_output=True, text=True, errors="replace",
                timeout=10, startupinfo=startup,
            )
        except subprocess.TimeoutExpired as error:
            raise RuntimeError("startup did not finish within 10 seconds") from error
        output = result.stdout + result.stderr
        if case == "success":
            if result.returncode != 0 or "SC2K startup/render OK" not in output:
                raise RuntimeError(f"startup failed ({result.returncode}): {output}")
        else:
            expected = "could not open" if case == "missing-city" else "chunk 'MISC'"
            if (result.returncode != 1 or "DEMOCITY.SC2" not in output or
                    expected not in output or "SC2K startup/render OK" in output):
                raise RuntimeError(f"wrong failure result ({result.returncode}): {output}")
        print(f"{case}: exit {result.returncode}; {output.strip()}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--exe", type=Path, required=True)
    parser.add_argument("--case", choices=("success", "missing-city", "corrupt-city"), default="success")
    args = parser.parse_args()
    run(args.exe.resolve(strict=True), args.case)
