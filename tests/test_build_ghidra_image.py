import json
import struct

import pytest

import build_ghidra_image as image


def code0(*entries, above=0x100, below=0x200, table_off=0x20):
    """CODE 0: header, then (routine_off, segment) entries."""
    body = b"".join(struct.pack(">HHHH", off, image.PUSH_IMM, seg, image.LOAD_SEG) for off, seg in entries)
    return struct.pack(">IIII", above, below, len(body), table_off) + body


def code1():
    """CODE 1: 4-byte segment header, 16 bytes, then LINK A6,#0 at offset 0x14."""
    return b"\x00\x04\x00\x01" + b"\x00" * 16 + b"\x4E\x56\x00\x00"


def build(tmp_path, *entries, code0_bytes=None, code1_bytes=None, **kwargs):
    (tmp_path / "CODE_0.bin").write_bytes(code0(*entries) if code0_bytes is None else code0_bytes)
    (tmp_path / "CODE_1.bin").write_bytes(code1() if code1_bytes is None else code1_bytes)
    return image.build(tmp_path, tmp_path / "flat.bin", tmp_path / "segments.json",
                       tmp_path / "strings.json", tmp_path / "segments.tsv",
                       tmp_path / "tokens.json", **kwargs)


def code_calls(*instructions):
    """CODE 1: 4-byte header, the given instructions, then padding."""
    return b"\x00\x00\x00\x00" + b"".join(instructions) + b"\x00" * 12


def test_parse_code0_entries():
    parsed = image.parse_code0(code0((0x10, 1), (0x20, 2)))
    assert parsed["jump_table_off"] == 0x20
    assert parsed["jump_table_len"] == 16
    assert parsed["entries"] == [
        {"index": 0, "a5_offset": 0x20, "segment": 1, "routine_off": 0x10},
        {"index": 1, "a5_offset": 0x28, "segment": 2, "routine_off": 0x20},
    ]


def test_build_places_segment_routine_and_loaded_slot(tmp_path):
    plan = build(tmp_path, (0x10, 1))
    entry = plan["entries"][0]
    assert plan["segments"][1]["base"] == image.CODE_BASE + image.CODE_SPACING
    assert entry["slot_addr"] == image.A5 + 0x20
    assert entry["jmp_addr"] == entry["slot_addr"] + 2
    assert entry["target"] == image.CODE_BASE + image.CODE_SPACING + 0x10 + image.ROUTINE_BIAS
    flat = (tmp_path / "flat.bin").read_bytes()
    # 4-byte segment header, then the routine at offset 0x10 + 4: LINK A6,#0.
    assert flat[entry["target"]:entry["target"] + 4] == b"\x4E\x56\x00\x00"
    # The loaded slot is [segment][JMP.L][target], so callers can enter at slot+2.
    loaded = struct.pack(">H", 1) + b"\x4E\xF9" + struct.pack(">I", entry["target"])
    assert flat[entry["slot_addr"]:entry["slot_addr"] + 8] == loaded
    assert entry["loaded"] == loaded.hex()
    assert flat[entry["jmp_addr"]:entry["jmp_addr"] + 2] == b"\x4E\xF9"
    tsv = (tmp_path / "segments.tsv").read_text(encoding="utf-8").splitlines()
    assert tsv[0] == f"a5\t0x{image.A5:x}"
    assert f"entry\t0x{entry['slot_addr']:x}\t0x{entry['jmp_addr']:x}\t0x{entry['target']:x}" in tsv


def test_current_a5_points_at_the_a5_world(tmp_path):
    plan = build(tmp_path, (0x10, 1))
    flat = (tmp_path / "flat.bin").read_bytes()
    assert plan["current_a5_addr"] == 0x904
    assert flat[0x904:0x908] == struct.pack(">I", image.A5)
    assert '"current_a5_addr": 2308' in (tmp_path / "segments.json").read_text(encoding="utf-8")


def test_plan_records_layout_metadata(tmp_path):
    plan = build(tmp_path, (0x10, 1))
    assert plan["routine_bias"] == image.ROUTINE_BIAS
    assert plan["code_base"] == image.CODE_BASE
    assert plan["code_spacing"] == image.CODE_SPACING
    assert plan["min_string"] == image.MIN_STRING
    assert plan["loaded_format"] == image.LOADED_FORMAT


def test_strings_get_absolute_addresses_and_lengths(tmp_path):
    (tmp_path / "CODE_0.bin").write_bytes(code0())
    # "SimCity 2000" starts at offset 92 of the segment: 4 header + 60 zeros + 8 + 20.
    (tmp_path / "CODE_1.bin").write_bytes(b"\x00\x00\x00\x00" + b"\x00" * 60 + b"SCDH" + b"FORM" + b"\x00" * 20 + b"SimCity 2000")
    plan = image.build(tmp_path, tmp_path / "flat.bin", tmp_path / "segments.json",
                       tmp_path / "strings.json", tmp_path / "segments.tsv",
                       tmp_path / "tokens.json")
    assert plan["strings"] == 2
    strings = json.loads((tmp_path / "strings.json").read_text(encoding="utf-8"))
    base = image.CODE_BASE + image.CODE_SPACING
    assert {"addr": base + 92, "text": "SimCity 2000", "length": 12, "segment": 1} in strings
    assert {"addr": base + 64, "text": "SCDHFORM", "length": 8, "segment": 1} in strings


def test_tokens_record_context_for_pointers_and_immediates(tmp_path):
    (tmp_path / "CODE_0.bin").write_bytes(code0())
    (tmp_path / "CODE_1.bin").write_bytes(b"\x00\x00\x00\x00" + b"\x00" * 60 + b"SCDH" + b"FORM" + b"\x00" * 20)
    plan = image.build(tmp_path, tmp_path / "flat.bin", tmp_path / "segments.json",
                       tmp_path / "strings.json", tmp_path / "segments.tsv",
                       tmp_path / "tokens.json")
    assert plan["tokens"] == 2
    tokens = json.loads((tmp_path / "tokens.json").read_text(encoding="utf-8"))
    base = image.CODE_BASE + image.CODE_SPACING
    assert {"token": "SCDH", "addr": base + 64, "segment": 1, "offset": 64,
            "context": "00 00 00 00"} in tokens
    assert {"token": "FORM", "addr": base + 68, "segment": 1, "offset": 68,
            "context": "53 43 44 48"} in tokens


def test_rejects_short_code0(tmp_path):
    with pytest.raises(SystemExit, match="at least 16"):
        build(tmp_path, code0_bytes=b"\x00" * 15)


def test_rejects_unaligned_jump_table_length(tmp_path):
    raw = struct.pack(">IIII", 0x100, 0x200, 15, 0x20) + b"\x00" * 15
    with pytest.raises(SystemExit, match="multiple of 8"):
        build(tmp_path, code0_bytes=raw)


def test_rejects_jump_table_with_malformed_entry(tmp_path):
    body = (struct.pack(">HHHH", 0x10, image.PUSH_IMM, 1, image.LOAD_SEG)
            + struct.pack(">HHHH", 0x10, 0, 1, image.LOAD_SEG))
    raw = struct.pack(">IIII", 0x100, 0x200, 16, 0x20) + body
    with pytest.raises(SystemExit, match="well-formed"):
        build(tmp_path, code0_bytes=raw)


def test_rejects_jump_table_past_above_a5(tmp_path):
    with pytest.raises(SystemExit, match="above_a5"):
        build(tmp_path, code0_bytes=code0((0x10, 1), above=0x20))


def test_rejects_entry_naming_absent_segment(tmp_path):
    with pytest.raises(SystemExit, match="CODE 2"):
        build(tmp_path, (0x10, 2))


def test_rejects_routine_offset_past_segment_end(tmp_path):
    with pytest.raises(SystemExit, match="past the end of CODE 1"):
        build(tmp_path, (0x20, 1))


def test_rejects_segment_larger_than_spacing(tmp_path):
    with pytest.raises(SystemExit, match="larger than CODE_SPACING"):
        build(tmp_path, (0x10, 1), code1_bytes=b"\x00" * (image.CODE_SPACING + 1))


def test_rejects_duplicate_numeric_ids(tmp_path):
    (tmp_path / "CODE_0.bin").write_bytes(code0())
    (tmp_path / "CODE_1.bin").write_bytes(code1())
    (tmp_path / "CODE_01.bin").write_bytes(code1())
    with pytest.raises(SystemExit, match="duplicate CODE id 1"):
        build(tmp_path)


def test_rejects_far_model_code(tmp_path):
    far = b"\xFF\xFF" + b"\x00" * 22
    with pytest.raises(SystemExit, match="far-model CODE is not supported"):
        build(tmp_path, (0x10, 1), code1_bytes=far)


def test_rejects_routine_with_one_byte_left(tmp_path):
    # CODE 1 is 24 bytes: offset 19 + 4 targets byte 23, the last one.
    with pytest.raises(SystemExit, match="leaves fewer than 2 bytes"):
        build(tmp_path, (19, 1))


def test_accepts_two_byte_routine_at_segment_end(tmp_path):
    plan = build(tmp_path, (18, 1))
    target = plan["entries"][0]["target"]
    assert target == image.CODE_BASE + image.CODE_SPACING + 22
    flat = (tmp_path / "flat.bin").read_bytes()
    assert flat[target:target + 2] == b"\x00\x00"


def test_rejects_a5_world_overlapping_code(tmp_path):
    # Self-consistent but absurd: the table would sit at A5+0x1FF0000.
    with pytest.raises(SystemExit, match="overlaps CODE_BASE"):
        build(tmp_path, (0x10, 1), code0_bytes=code0((0x10, 1), above=0x1FF0800, table_off=0x1FF0000))


def test_slot_write_refuses_to_grow_the_image():
    flat = bytearray(0x10)
    with pytest.raises(SystemExit, match="runs past"):
        image.write_slot(flat, 0x10, b"\x00" * 8)
    assert len(flat) == 0x10
    image.write_slot(flat, 0x08, b"\x00" * 8)
    assert len(flat) == 0x10


def test_relocates_jsr_absolute_jump_table_offset(tmp_path):
    plan = build(tmp_path, (0x04, 1), (0x08, 1),
                 code1_bytes=code_calls(bytes.fromhex("4eb900000022")))
    assert plan["entries"][0]["jmp_addr"] == image.A5 + 0x22
    flat = (tmp_path / "flat.bin").read_bytes()
    base = plan["segments"][1]["base"]
    assert flat[base + 4:base + 10] == b"\x4E\xB9" + struct.pack(">I", image.A5 + 0x22)
    assert plan["relocated_calls"] == {"total": 1, "per_segment": {1: 1}}
    assert plan["a5_relocation"] == image.A5_RELOCATION


def test_relocates_jmp_absolute_jump_table_offset(tmp_path):
    plan = build(tmp_path, (0x04, 1), (0x08, 1),
                 code1_bytes=code_calls(bytes.fromhex("4ef90000002a")))
    flat = (tmp_path / "flat.bin").read_bytes()
    base = plan["segments"][1]["base"]
    assert flat[base + 4:base + 10] == b"\x4E\xF9" + struct.pack(">I", image.A5 + 0x2A)
    assert plan["relocated_calls"]["total"] == 1


def test_leaves_move_immediate_that_equals_a_slot_offset(tmp_path):
    plan = build(tmp_path, (0x04, 1), (0x08, 1),
                 code1_bytes=code_calls(bytes.fromhex("203c00000022")))
    flat = (tmp_path / "flat.bin").read_bytes()
    base = plan["segments"][1]["base"]
    assert flat[base + 4:base + 10] == bytes.fromhex("203c00000022")
    assert plan["relocated_calls"]["total"] == 0


def test_leaves_low_memory_jsr_that_is_not_a_slot(tmp_path):
    plan = build(tmp_path, (0x04, 1), (0x08, 1),
                 code1_bytes=code_calls(bytes.fromhex("4eb900000904")))
    flat = (tmp_path / "flat.bin").read_bytes()
    base = plan["segments"][1]["base"]
    assert flat[base + 4:base + 10] == bytes.fromhex("4eb900000904")
    assert plan["relocated_calls"]["total"] == 0


def test_resyncs_call_swallowed_by_a_data_island(tmp_path):
    # Capstone decodes one 8-byte subi.l that swallows the jsr at offset 8; the
    # six bytes at the call still decode standalone as jsr $22.l.
    plan = build(tmp_path, (0x04, 1), (0x08, 1),
                 code1_bytes=code_calls(bytes.fromhex("04b02f004eb900000022588f")))
    flat = (tmp_path / "flat.bin").read_bytes()
    base = plan["segments"][1]["base"]
    assert flat[base + 8:base + 14] == b"\x4E\xB9" + struct.pack(">I", image.A5 + 0x22)
    assert plan["relocated_calls"]["total"] == 1


def test_rejects_image_without_any_relocations(tmp_path):
    with pytest.raises(SystemExit, match="no A5 jump-table calls relocated"):
        build(tmp_path, (0x04, 1), (0x08, 1),
              code1_bytes=code_calls(bytes.fromhex("203c00000022")),
              require_relocations=True)


def test_reports_are_lf_only_and_reproducible(tmp_path):
    build(tmp_path, (0x10, 1))
    names = ("flat.bin", "segments.json", "strings.json", "tokens.json", "segments.tsv")
    first = {name: (tmp_path / name).read_bytes() for name in names}
    build(tmp_path, (0x10, 1))
    for name in names:
        assert (tmp_path / name).read_bytes() == first[name]
    for name in names[1:]:
        assert b"\r" not in first[name]
        assert first[name].endswith(b"\n")
