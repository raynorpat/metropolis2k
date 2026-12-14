"""Independent build fingerprint oracle; no original game data or compiler needed."""
import hashlib
from pathlib import Path
import subprocess
import sys
import tempfile

cmake, generator = sys.argv[1:]
metadata = dict(COMPILER="MSVC-test", CONFIG="Debug", SDK="test-sdk", ARCH="x86",
                COMPILE_FLAGS_SHA="a" * 64, LINK_FLAGS_SHA="b" * 64)


def prepare(root):
    root.mkdir()
    paths = {}
    for key in ("CORE", "RUNNER", "FRONT0", "FRONT1", "IDENTITY_SOURCE", "IDENTITY_API", "BUILD_RULES"):
        path = root / (key + " input file")
        path.write_bytes((key + " content").encode())
        paths[key] = path
    return paths


def invoke(paths, output, values=None):
    values = dict(metadata if values is None else values)
    values.update({key: str(value) for key, value in paths.items() if not key.startswith("FRONT")})
    values["FRONTEND"] = ";".join(str(paths[key]) for key in ("FRONT0", "FRONT1"))
    values["OUTPUT_DIR"] = str(output)
    return subprocess.run([cmake, *[f"-D{key}={value}" for key, value in values.items()], "-P", generator], capture_output=True)


def expected(paths):
    text = "sc2k-build-inputs-v1\n"
    for key, value in metadata.items():
        text += key + "=" + value.encode().hex() + "\n"
    for role, key in (("core", "CORE"), ("runner", "RUNNER"), ("frontend-0", "FRONT0"),
                      ("frontend-1", "FRONT1"), ("identity-source", "IDENTITY_SOURCE"),
                      ("identity-api", "IDENTITY_API"), ("build-rules", "BUILD_RULES")):
        text += role + "=" + hashlib.sha256(paths[key].read_bytes()).hexdigest() + "\n"
    text += "generator=" + hashlib.sha256(Path(generator).read_bytes()).hexdigest() + "\n"
    return text.encode()


with tempfile.TemporaryDirectory(prefix="sc2k build identity ") as temporary:
    root = Path(temporary)
    paths = prepare(root / "source one")
    output = root / "out"
    result = invoke(paths, output)
    assert result.returncode == 0, result.stdout + result.stderr
    manifest = (output / "RunnerBuildIdentity.manifest").read_bytes()
    assert manifest == expected(paths), (manifest.decode(), expected(paths).decode())
    identity = "sc2k-build-v1:" + hashlib.sha256(manifest).hexdigest()
    header = output / "RunnerBuildIdentity.generated.h"
    assert identity in header.read_text()
    timestamp = header.stat().st_mtime_ns
    assert invoke(paths, output).returncode == 0
    assert header.stat().st_mtime_ns == timestamp, "unchanged identity should not force recompilation"
    relocated = prepare(root / "relocated source")
    assert invoke(relocated, root / "relocated output").returncode == 0
    assert (root / "relocated output" / header.name).read_bytes() == header.read_bytes()
    for key in ("CORE", "RUNNER", "FRONT0", "IDENTITY_SOURCE", "IDENTITY_API", "BUILD_RULES"):
        original = paths[key].read_bytes()
        paths[key].write_bytes(original + b"changed")
        assert invoke(paths, output).returncode == 0
        assert identity not in header.read_text(), key
        paths[key].write_bytes(original)
    for key in metadata:
        altered = dict(metadata)
        altered[key] += "changed"
        assert invoke(paths, output, altered).returncode == 0
        assert identity not in header.read_text(), key
    keep = header.read_bytes()
    paths["CORE"].unlink()
    result = invoke(paths, output)
    assert result.returncode != 0
    assert header.read_bytes() == keep, "input failure must preserve existing generated header"
print("runner build identity: independent hashes, changes, relocation and failure preservation passed")
