from pathlib import Path

import name_slots as ns

HEADER = ("slot_addr\tfunction_entry\tslot_text\tsegment\tepilogue\tmapped\t"
          "entry_source\tconfidence\tnote")

LINK = bytes.fromhex("4e560000")
UNLK_RTS = bytes.fromhex("4e5e4e75")
RTS_PAD = bytes.fromhex("4e754e71")
NOP = bytes.fromhex("4e71")


def code(*parts: bytes) -> bytes:
    """A CODE resource: 4-byte header followed by the given code bytes."""
    return b"\x00\x00\x00\x00" + b"".join(parts)


def make_index(tmp_path, entries):
    path = tmp_path / "index.tsv"
    lines = ["address\tname\tfile"]
    for address, name in entries:
        lines.append(f"{address:08x}\t{name}\t{address:08x}.c")
    path.write_text("\n".join(lines) + "\n", encoding="utf-8")
    return path


def scan_one(tmp_path, segment, data, entries=()):
    code_dir = tmp_path / "rsrc"
    code_dir.mkdir()
    (code_dir / f"CODE_{segment}.bin").write_bytes(data)
    return ns.scan(code_dir, [make_index(tmp_path, entries)])


def test_slot_text_is_an_eight_byte_prefix():
    assert ns.slot_text(b"MouseEve") == "MouseEve"
    assert ns.slot_text(b"main    ") == "main"
    assert ns.slot_text(b"LongName1234") == "LongName"


def test_slot_text_rejects_non_name_fields():
    assert ns.slot_text(b"\x60\x6cSSound") is None
    assert ns.slot_text(b"....data") is None
    assert ns.slot_text(b"ab") is None
    assert ns.slot_text(b"NuNz\x00\x02\x08\xc0") is None


def test_scan_maps_unlk_rts_slot_to_index_entry(tmp_path):
    data = code(LINK, UNLK_RTS, b"DoLoad  ", LINK)
    rows = scan_one(tmp_path, 4, data, [(0x140004, "File_LoadCity")])
    assert rows == [{
        "slot_addr": "0014000c",
        "function_entry": "00140004",
        "slot_text": "DoLoad",
        "segment": "4",
        "epilogue": "unlk_rts",
        "mapped": "yes",
        "entry_source": "index",
        "confidence": "high",
        "note": "",
    }]


def test_scan_maps_bare_rts_slot(tmp_path):
    data = code(LINK, RTS_PAD, b"KeyEvent", LINK)
    rows = scan_one(tmp_path, 2, data, [(0x120004, "UI_RunMainLoop")])
    assert rows[0]["epilogue"] == "rts"
    assert rows[0]["slot_text"] == "KeyEvent"
    assert rows[0]["mapped"] == "yes"
    assert rows[0]["entry_source"] == "index"


def test_slot_text_containing_4e75_is_one_slot_not_an_epilogue(tmp_path):
    # "DrawNumb" contains 4E75 at byte 4; the scanner must skip the field.
    data = code(LINK, UNLK_RTS, b"DrawNumb", LINK)
    rows = scan_one(tmp_path, 3, data, [(0x130004, "DrawNumbFn")])
    assert len(rows) == 1
    assert rows[0]["slot_text"] == "DrawNumb"
    assert rows[0]["function_entry"] == "00130004"
    assert rows[0]["mapped"] == "yes"


def test_unlisted_function_between_index_entries_gets_its_own_start(tmp_path):
    data = code(
        LINK, UNLK_RTS, b"First   ",
        LINK, UNLK_RTS, b"Middle  ",
        LINK, UNLK_RTS, b"Third   ", LINK)
    rows = scan_one(tmp_path, 4, data, [
        (0x140004, "FirstFn"),
        (0x140024, "ThirdFn"),
    ])
    by_name = {row["slot_text"]: row for row in rows}
    assert by_name["First"]["function_entry"] == "00140004"
    assert by_name["First"]["entry_source"] == "index"
    assert by_name["Middle"]["function_entry"] == "00140014"
    assert by_name["Middle"]["entry_source"] == "inferred"
    assert by_name["Middle"]["confidence"] == "medium"
    assert "inferred" in by_name["Middle"]["note"]
    assert by_name["Third"]["function_entry"] == "00140024"
    assert by_name["Third"]["entry_source"] == "index"


def test_prologue_bytes_inside_an_immediate_do_not_make_a_start(tmp_path):
    # move.l #$4e560000,-(a7): the 4E56 is an immediate operand, not a LINK.
    immediate = bytes.fromhex("2f3c4e560000")
    data = code(LINK, immediate, UNLK_RTS, b"Immed   ", LINK)
    rows = scan_one(tmp_path, 4, data)
    assert rows[0]["slot_text"] == "Immed"
    assert rows[0]["function_entry"] == "00140004"
    assert rows[0]["entry_source"] == "inferred"


def test_duplicate_slot_texts_are_low_confidence(tmp_path):
    data = code(
        LINK, UNLK_RTS, b"DupName ",
        LINK, UNLK_RTS, b"DupName ", LINK)
    rows = scan_one(tmp_path, 4, data, [
        (0x140004, "FirstFn"),
        (0x140014, "SecondFn"),
    ])
    assert len(rows) == 2
    assert all(row["mapped"] == "yes" for row in rows)
    assert all(row["confidence"] == "low" for row in rows)
    assert all("duplicate slot text" in row["note"] for row in rows)


def test_long_slot_is_read_as_an_eight_byte_prefix(tmp_path):
    data = code(LINK, UNLK_RTS, b"LongName", b"1234", LINK)
    rows = scan_one(tmp_path, 4, data, [(0x140004, "Listed")])
    assert rows[0]["slot_text"] == "LongName"


def test_instruction_coincidence_is_rejected(tmp_path):
    # Bare RTS at +8; the four bytes after the slot offset are 4E75 4E7A.
    data = code(LINK, RTS_PAD, bytes.fromhex("4e754e7a000208c0"), LINK)
    rows = scan_one(tmp_path, 1, data, [(0x110004, "Listed")])
    assert len(rows) == 1
    assert rows[0]["slot_addr"] == "0011000c"
    assert rows[0]["mapped"] == "no"
    assert rows[0]["confidence"] == "low"
    assert "instruction coincidence" in rows[0]["note"]


def test_mid_body_epilogue_is_rejected_but_the_real_end_still_maps(tmp_path):
    data = code(
        LINK, RTS_PAD, b"MidBody ", NOP, UNLK_RTS, b"RealEnd ", LINK)
    rows = scan_one(tmp_path, 4, data, [(0x140004, "Listed")])
    by_name = {row["slot_text"]: row for row in rows}
    assert by_name["MidBody"]["mapped"] == "no"
    assert "mid-body" in by_name["MidBody"]["note"]
    assert by_name["RealEnd"]["mapped"] == "yes"
    assert by_name["RealEnd"]["function_entry"] == "00140004"


def test_scan_skips_code_zero(tmp_path):
    data = code(LINK, UNLK_RTS, b"TableNam")
    code_dir = tmp_path / "rsrc"
    code_dir.mkdir()
    (code_dir / "CODE_0.bin").write_bytes(data)
    assert ns.scan(code_dir, [make_index(tmp_path, [])]) == []


def test_write_tsv_sorted_and_lf_only(tmp_path):
    path = tmp_path / "name_slots.tsv"
    rows = [
        {"slot_addr": "00120628", "function_entry": "0012046a",
         "slot_text": "MouseEve", "segment": "2", "epilogue": "unlk_rts",
         "mapped": "yes", "entry_source": "index", "confidence": "high",
         "note": ""},
        {"slot_addr": "00110260", "function_entry": "-", "slot_text": "NuNz",
         "segment": "1", "epilogue": "rts", "mapped": "no",
         "entry_source": "-", "confidence": "low",
         "note": "instruction coincidence"},
    ]
    ns.write_tsv(path, sorted(rows, key=lambda row: int(row["slot_addr"], 16)))
    raw = path.read_bytes()
    assert b"\r" not in raw
    lines = raw.decode("utf-8").splitlines()
    assert lines[0] == HEADER
    assert lines[1] == ("00110260\t-\tNuNz\t1\trts\tno\t-\tlow\t"
                        "instruction coincidence")
    assert lines[2].startswith("00120628\t0012046a\tMouseEve\t2\tunlk_rts\tyes\tindex\thigh")
