"""Bounded black-box startup check; no UI automation or game assets in source."""

import argparse
import json
from pathlib import Path
import shutil
import subprocess
import tempfile


def run(exe: Path, case: str, demo: bool = True) -> None:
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
                        if case == "corrupt-city":
                            payload[pos + 8] = 0  # invalid RLE control
                        else:
                            compressed = payload[pos + 8:pos + 8 + size]
                            misc = bytearray()
                            cursor = 0
                            while cursor < len(compressed):
                                control = compressed[cursor]
                                cursor += 1
                                if 1 <= control <= 127:
                                    misc.extend(compressed[cursor:cursor + control])
                                    cursor += control
                                elif control >= 129:
                                    misc.extend([compressed[cursor]] * (control - 127))
                                    cursor += 1
                                else:
                                    raise RuntimeError("invalid source MISC RLE")
                            if len(misc) != 4800:
                                raise RuntimeError("unexpected source MISC size")
                            if case == "clock-limit":
                                misc[16:20] = (0x7fffffff).to_bytes(4, "big")
                                speed = 5
                            elif case in ("tick-failure", "routing"):
                                misc[16:20] = (9623).to_bytes(4, "big")
                                misc[28:32] = bytes(4)
                                misc[112:116] = bytes(4)  # No pending event.
                                misc[4096:4100] = bytes(4)  # Enable event selection.
                                speed = 5
                            else:
                                speed = 0
                            misc[4076:4080] = speed.to_bytes(4, "big")
                            encoded = bytearray()
                            for start in range(0, len(misc), 127):
                                block = misc[start:start + 127]
                                encoded.append(len(block))
                                encoded.extend(block)
                            payload[pos + 4:pos + 8 + size] = (
                                len(encoded).to_bytes(4, "big") + encoded)
                            payload[4:8] = (len(payload) - 8).to_bytes(4, "big")
                        break
                    pos += 8 + size
                else:
                    raise RuntimeError("fixture city has no MISC chunk")
                city.write_bytes(payload)
        if case == "routing":
            before = city.read_bytes()
        startup = subprocess.STARTUPINFO()
        startup.dwFlags = subprocess.STARTF_USESHOWWINDOW
        startup.wShowWindow = 0
        try:
            result = subprocess.run(
                [str(target), "--command-routing" if case == "routing" else "--smoke-test"], cwd=root,
                capture_output=True, text=True, errors="replace",
                timeout=60 if case == "success" else 10, startupinfo=startup,
            )
        except subprocess.TimeoutExpired as error:
            raise RuntimeError("startup exceeded its time limit") from error
        output = result.stdout + result.stderr
        if case == "routing":
            notices = ["SC2K demo notice 83"] * 3 if demo else []
            expected = notices + ["SC2K stopped"] + notices + ["SC2K empty", "SC2K command routing OK"]
            if (result.returncode != 1 or result.stderr.splitlines() != ["Event selection reached a zero native divisor"]
                    or result.stdout.splitlines() != expected
                    or city.read_bytes() != before or list(root.rglob("*.SC2")) != [city]):
                raise RuntimeError(f"Unexpected command routing: {output}")
        elif case == "tick-failure":
            if (result.returncode != 1 or output.count("Event selection reached a zero native divisor") != 1
                    or "SC2K failed tick remained stopped" not in output):
                raise RuntimeError(f"Wrong failed tick handling: {output}")
        elif case in ("success", "clock-limit"):
            marker = "SC2K live clock OK" if case == "success" else "SC2K clock limit OK"
            if (result.returncode != 0 or "SC2K startup/render OK" not in output or
                    marker not in output or(case=="success"and"SC2K removal wait OK"not in output)):
                raise RuntimeError(f"startup failed ({result.returncode}): {output}")
            if case == "success":
                if "SC2K shared map updates OK" not in output:
                    raise RuntimeError("Missing committed map publication check")
                report = root / "reference.json"
                subprocess.run([exe.with_name("simcity2000_simulate.exe"), "--city",
                                exe.parent / "data_files" / "DEMOCITY.SC2", "--ticks", "300",
                                "--seed-game", "1", "--seed-crt", "1", "--seed-feedback", "1",
                                "--growth-root-cost", "0", "--report", report], check=True, timeout=60)
                expected = json.loads(report.read_bytes())["gameplay_sha256"]
                if "SC2K live year " + expected not in output:
                    raise RuntimeError(f"Live and headless year differ: {output}")
        else:
            expected = "could not open" if case == "missing-city" else "chunk 'MISC'"
            if case == "clock-invalid":
                expected = "MISC: simulation speed must be 1..5"
            if (result.returncode != 1 or "DEMOCITY.SC2" not in output or
                    expected not in output or "SC2K startup/render OK" in output):
                raise RuntimeError(f"wrong failure result ({result.returncode}): {output}")
        print(f"{case}: exit {result.returncode}; {output.strip()}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--exe", type=Path, required=True)
    parser.add_argument("--case", choices=("success", "missing-city", "corrupt-city",
                                          "clock-invalid", "clock-limit", "tick-failure", "routing"), default="success")
    parser.add_argument("--demo", default="ON")
    args = parser.parse_args()
    run(args.exe.resolve(strict=True), args.case, args.demo.upper() in ("ON", "TRUE", "YES", "1"))
