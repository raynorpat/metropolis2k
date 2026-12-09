import struct

import build_ghidra_image as image


def code0(*entries):
    """CODE 0: header, then (routine_off, segment) entries."""
    body = b"".join(struct.pack(">HHHH", off, image.PUSH_IMM, seg, image.LOAD_SEG) for off, seg in entries)
    return struct.pack(">IIII", 0x100, 0x200, len(body), 0x20) + body


def test_parse_code0_entries():
    parsed = image.parse_code0(code0((0x10, 1), (0x20, 2)))
    assert parsed["jump_table_off"] == 0x20
    assert parsed["jump_table_len"] == 16
    assert parsed["entries"] == [
        {"index": 0, "a5_offset": 0x20, "segment": 1, "routine_off": 0x10},
        {"index": 1, "a5_offset": 0x28, "segment": 2, "routine_off": 0x20},
    ]


def build(tmp_path, *entries):
    (tmp_path / "CODE_0.bin").write_bytes(code0(*entries))
    (tmp_path / "CODE_1.bin").write_bytes(b"\x00\x04\x00\x01" + b"\x00" * 16 + b"\x4E\x56\x00\x00")
    return image.build(tmp_path, tmp_path / "flat.bin", tmp_path / "segments.json",
                       tmp_path / "strings.json", tmp_path / "segments.tsv")


def test_build_places_segment_routine_and_stub(tmp_path):
    plan = build(tmp_path, (0x10, 1))
    entry = plan["entries"][0]
    assert plan["segments"][1]["base"] == image.CODE_BASE + image.CODE_SPACING
    flat = (tmp_path / "flat.bin").read_bytes()
    # 4-byte segment header, then the routine at offset 0x10 + 4: LINK A6,#0.
    assert flat[entry["target"]:entry["target"] + 4] == b"\x4E\x56\x00\x00"
    assert flat[entry["stub_addr"]:entry["stub_addr"] + 8] == b"\x4E\xF9" + struct.pack(">I", entry["target"]) + b"\x00\x00"
    tsv = (tmp_path / "segments.tsv").read_text(encoding="utf-8").splitlines()
    assert tsv[0] == f"a5\t0x{image.A5:x}"
    assert f"entry\t0x{entry['stub_addr']:x}\t0x{entry['target']:x}" in tsv


def test_strings_get_absolute_addresses(tmp_path):
    (tmp_path / "CODE_0.bin").write_bytes(code0())
    # "SimCity 2000" starts at offset 92 of the segment: 4 header + 60 zeros + 8 + 20.
    (tmp_path / "CODE_1.bin").write_bytes(b"\x00\x00\x00\x00" + b"\x00" * 60 + b"SCDH" + b"FORM" + b"\x00" * 20 + b"SimCity 2000")
    plan = image.build(tmp_path, tmp_path / "flat.bin", tmp_path / "segments.json",
                       tmp_path / "strings.json", tmp_path / "segments.tsv")
    assert plan["strings"] == 2
    strings = (tmp_path / "strings.json").read_text(encoding="utf-8")
    base = image.CODE_BASE + image.CODE_SPACING
    assert f'"addr": {base + 92}' in strings and "SimCity 2000" in strings
