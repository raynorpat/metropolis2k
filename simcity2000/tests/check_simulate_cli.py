"""Exercise the actual console entry point, including asset-free help/compare."""
import hashlib
import json
import os
from pathlib import Path
import shutil
import struct
import subprocess
import sys
import tempfile

exe, fixture, manifest, available = sys.argv[1:]
exe = str(Path(exe).resolve())

def rle(data):
    return b"".join(bytes([len(data[i:i+127])]) + data[i:i+127] for i in range(0, len(data), 127))

def city(words=None, buildings=0, altitude=0):
    misc = bytearray(4800)
    values = {0: 0x122, 3: 1950, 5: 1000000, 7: 1, 1019: 4, 1020: 1, 25: 6, 26: 15, 912: 4}
    values.update(words or {})
    for index, value in values.items():
        struct.pack_into(">I", misc, index * 4, value & 0xffffffff)
    chunks = [(b"MISC", rle(misc)), (b"ALTM", struct.pack(">H", altitude) * 16384)]
    for name in ("XTER", "XBLD", "XZON", "XBIT", "XTXT", "XUND"):
        chunks.append((name.encode(), rle(bytes([buildings if name == "XBLD" else 0]) * 16384)))
    for name, size in [("XTRF",4096),("XPLT",4096),("XVAL",4096),("XCRM",4096),
                       ("XPLC",1024),("XFIR",1024),("XPOP",1024),("XROG",1024),("XMIC",1200),("XTHG",480)]:
        chunks.append((name.encode(), rle(bytes(size))))
    body = b"SCDH" + b"".join(name + struct.pack(">I", len(data)) + data for name, data in chunks)
    return b"FORM" + struct.pack(">I", len(body)) + body

def bank(width):
    return (struct.pack(">HHIHH", 1, 7, 12, 1, width) + bytes([0,1,width,4])
            + bytes(range(17,17+width)) + (b"\0" if width % 2 else b"") + b"\0\2")

def invoke(args, code, cwd=None):
    result = subprocess.run([exe, *map(str, args)], cwd=cwd, capture_output=True)
    assert result.returncode == code, (args, result.returncode, result.stdout, result.stderr)
    return result

with tempfile.TemporaryDirectory(prefix="sc2k CLI ") as folder:
    root = Path(folder)
    invoke(["--help"], 0)
    for args in ([], ["--ticks", "-1"], ["--help", "--ticks", "0"], ["--compare", "missing"]):
        invoke(args, 1)
    output = subprocess.check_output([fixture, "--emit-fixture"]).replace(b"\r\n", b"\n")
    left, right = root / "left.json", root / "right.json"
    left.write_bytes(output)
    right.write_bytes(output)
    invoke(["--compare", left, right], 0)
    right.write_bytes(b"invalid")
    invoke(["--compare", left, right], 8)
    invoke(["--compare", left, root / "absent.json"], 8)
    # Preparation failures never publish over a prior report.
    report = root / "old report.json"
    report.write_bytes(b"old report")
    args = ["--city", root / "missing.SC2", "--ticks", "0", "--seed-game", "0",
            "--seed-crt", "4294967295", "--seed-feedback", "65535", "--report", report]
    invoke(args, 2)
    assert report.read_bytes() == b"old report"
    for flag, invalid in [("--seed-game","4294967296"),("--seed-crt","4294967296"),
                          ("--seed-feedback","65536")]:
        bad = args.copy()
        bad[bad.index(flag)+1] = invalid
        invoke(bad,1)
        assert report.read_bytes() == b"old report"
    identity = "sc2k-build-v1:" + hashlib.sha256(Path(manifest).read_bytes()).hexdigest()
    assert identity.encode() in Path(exe).read_bytes()
    if available == "1":
        city_path = root / "城 市.SC2"
        city_path.write_bytes(city())
        for name, width in [("SPECIAL",1),("LARGE",2),("SMALLMED",3)]:
            (root / (name + ".DAT")).write_bytes(bank(width))
        malformed = root / "malformed.SC2"
        malformed.write_bytes(b"FORM\0\0\0\4SCDH")
        bad = args.copy()
        bad[bad.index("--city")+1] = malformed
        invoke(bad,2)
        assert report.read_bytes() == b"old report"
        def run(count=0, code=0, destination=report, extra=(), path=city_path, program=None):
            args = ["--city", path, "--ticks", count, "--seed-game", 7, "--seed-crt", 11,
                    "--seed-feedback", 9, "--report", destination, "--growth-root-cost", 0, *extra]
            if program:
                result = subprocess.run([str(program), *map(str,args)], capture_output=True)
                assert result.returncode == code, (result.returncode, result.stderr)
            else:
                invoke(args, code, root)
            return json.loads(destination.read_bytes()) if code in (0,3,4,5,9) else None
        baseline = run()
        assert baseline["build_identity"] == identity
        assert baseline["initial_random"] == dict(game=7, crt=11, feedback=9)
        bare = run(path=city_path.name)
        assert bare["artifacts"] == baseline["artifacts"]
        zero_args = ["--city",city_path,"--ticks",0,"--seed-game",0,"--seed-crt",4294967295,
                     "--seed-feedback",65535,"--report",report,"--assets",root]
        invoke(zero_args,0)
        assert json.loads(report.read_bytes())["initial_random"] == dict(game=0,crt=4294967295,feedback=65535)
        for role, path in [("city",city_path),("sprites-special",root/"SPECIAL.DAT"),
                           ("sprites-large",root/"LARGE.DAT"),("sprites-smallmed",root/"SMALLMED.DAT")]:
            assert baseline["artifacts"][role] == hashlib.sha256(path.read_bytes()).hexdigest()
        for count in (1,25):
            actual = run(count)
            assert actual["completed"] == actual["requested"] == count
            assert actual["summary"]["calendar"]["steps"] == count
        reference = root / "reference.json"
        shutil.copyfile(report, reference)
        run(25, extra=["--trace-limit",0])
        invoke(["--compare", reference, report], 0)
        assert json.loads(report.read_bytes())["trace"]["entries"] == []
        run(1)
        invoke(["--compare", reference, report], 7)
        # Every protected source remains byte-identical after publication refusal.
        script = root / "decisions é.txt"
        script.write_bytes(b"sc2k-decisions-v1\n")
        alias = root / "city hardlink.json"
        os.link(city_path, alias)
        protected = [city_path,root/"SPECIAL.DAT",root/"LARGE.DAT",root/"SMALLMED.DAT",script,alias]
        for target in protected:
            before = {p:p.read_bytes() for p in protected}
            run(code=6,destination=target,extra=["--decision-script",script])
            assert all(p.read_bytes() == data for p,data in before.items())
        symlink = root / "city symlink.json"
        try:
            symlink.symlink_to(city_path)
        except OSError as error:
            print("SKIP symlink alias: creation unavailable", getattr(error, "winerror", error.errno))
        else:
            before = city_path.read_bytes()
            run(code=6,destination=symlink)
            assert symlink.is_symlink() and city_path.read_bytes() == before
        for target in (root, root/"absent"/"output.json"):
            run(code=6,destination=target)
        # Relocation changes path metadata only, including the executable's location.
        relocated = root / "移 動"
        relocated.mkdir()
        copied = relocated / "renamed.exe"
        shutil.copy(exe,copied)
        for source in [city_path,root/"SPECIAL.DAT",root/"LARGE.DAT",root/"SMALLMED.DAT"]:
            shutil.copyfile(source,relocated/source.name)
        run(25,destination=relocated/"report.json",path=relocated/city_path.name,program=copied)
        invoke(["--compare", reference, relocated/"report.json"],0)
        (relocated/"SMALLMED.DAT").write_bytes(bank(4))
        alternate = run(25,destination=relocated/"report.json",path=relocated/city_path.name,program=copied)
        assert alternate["build_identity"] == identity
        assert alternate["artifacts"]["table-manifest"] == baseline["artifacts"]["table-manifest"]
        invoke(["--compare", reference, relocated/"report.json"],7)
        # Native failures and stopping ticks are still published, with distinct exit codes.
        city_path.write_bytes(city({4:23,7:0}))
        failed = run(1,5)
        assert failed["completed"] == 0 and failed["outcome"] == "failed"
        city_path.write_bytes(city({4:21,5:-100001}))
        terminal = run(1,4)
        assert terminal["completed"] == 1 and terminal["outcome"] == "terminal"
        run(1,6,destination=root/"absent"/"terminal.json")
        city_path.write_bytes(city({4:2147483647}))
        limit = run(1,9)
        assert limit["completed"] == 0 and limit["outcome"] == "clock-limit"
        run(0)
        city_path.write_bytes(city({4:21,8:3,1035:0xffffffff},buildings=6,altitude=10))
        pending = run(1,3)
        assert pending["completed"] == 0 and pending["outcome"] == "needs-decision"
        script.write_bytes(b"sc2k-decisions-v1\n22\t7\n")
        matched = run(1,extra=["--decision-script",script])
        assert matched["configuration"]["decisions.consumed"] == "22:7"
    else:
        assert b"compiled original table manifest" in invoke(args,2).stderr
        print("SKIP table-backed CLI trajectories: compiled original tables unavailable")
print("CLI help, usage, compare, preparation preservation and embedded build identity passed")
