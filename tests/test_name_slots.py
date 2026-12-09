import struct

import name_slots as ns


def make_code(prefix: bytes, epilogue: bytes, name: bytes, tail: bytes = b"") -> bytes:
    """CODE resource: 4-byte header, function body, epilogue, 8-byte slot, tail."""
    return b"\x00\x00\x00\x00" + prefix + epilogue + name.ljust(8)[:8] + tail


def make_index(tmp_path, entries):
    path = tmp_path / "index.tsv"
    lines = ["address\tname\tfile"]
    for address, name in entries:
        lines.append(f"{address:08x}\t{name}\t{address:08x}.c")
    path.write_text("\n".join(lines) + "\n", encoding="utf-8")
    return path


def test_slot_text_reads_eight_bytes_and_strips_spaces():
    data = b"MouseEve\xff\xf0"
    assert ns.slot_text(data, 0) == "MouseEve"


def test_slot_text_rejects_non_name_bytes():
    assert ns.slot_text(b"\x60\x6cSSoundM", 0) is None
    assert ns.slot_text(b"ab", 0) is None
    assert ns.slot_text(b"....data", 0) is None


def test_slot_text_allows_nul_termination():
    assert ns.slot_text(b"main\x00\x00\x00\x00", 0) == "main"


def test_find_epilogues_does_not_split_unlk_rts():
    data = bytes.fromhex("4e5e4e75" "4e75" "4e71")
    assert list(ns.find_epilogues(data)) == [(0, "unlk_rts"), (4, "rts")]


def test_scan_maps_unlk_rts_slot_to_covering_function(tmp_path):
    code = tmp_path / "rsrc"
    code.mkdir()
    # Function entry at base+4 (the 4-byte CODE header); epilogue at +0xc.
    data = make_code(b"\x4e\x56\x00\x00" + b"\x4e\x71" * 4,
                     b"\x4e\x5e\x4e\x75", b"DoLoad  ", b"\x00\x00")
    (code / "CODE_4.bin").write_bytes(data)
    index = make_index(tmp_path, [(0x140004, "File_LoadCity")])
    rows = ns.scan(code, [index])
    assert len(rows) == 1
    assert rows[0] == {
        "slot_addr": "00140014",
        "function_entry": "00140004",
        "slot_text": "DoLoad",
        "segment": "4",
        "epilogue": "unlk_rts",
        "mapped": "yes",
        "note": "",
    }


def test_scan_maps_bare_rts_slot(tmp_path):
    code = tmp_path / "rsrc"
    code.mkdir()
    # A bare RTS is followed by two alignment bytes, so the slot is at +4.
    data = make_code(b"\x4e\x56\x00\x00", b"\x4e\x75\x4e\x71", b"KeyEvent", b"\x4e\x71")
    (code / "CODE_2.bin").write_bytes(data)
    index = make_index(tmp_path, [(0x120004, "UI_RunMainLoop")])
    rows = ns.scan(code, [index])
    assert rows[0]["epilogue"] == "rts"
    assert rows[0]["slot_text"] == "KeyEvent"
    assert rows[0]["mapped"] == "yes"


def test_scan_leaves_slot_unmapped_without_a_function(tmp_path):
    code = tmp_path / "rsrc"
    code.mkdir()
    data = make_code(b"\x4e\x56\x00\x00", b"\x4e\x5e\x4e\x75", b"NuNz    ")
    (code / "CODE_1.bin").write_bytes(data)
    index = make_index(tmp_path, [(0x120004, "Elsewhere")])
    rows = ns.scan(code, [index])
    assert rows[0]["mapped"] == "no"
    assert rows[0]["function_entry"] == "-"
    assert "no function entry" in rows[0]["note"]


def test_scan_infers_stub_entry_after_previous_slot(tmp_path):
    code = tmp_path / "rsrc"
    code.mkdir()
    # fn1: LINK at +4, epilogue at +0x10, slot at +0x14, then an unlisted stub
    # starts at +0x1c (LINK A6 after the slot) and ends with its own slot.
    data = (b"\x00\x00\x00\x00" + b"\x4e\x56\x00\x00" + b"\x4e\x71" * 4
            + b"\x4e\x5e\x4e\x75" + b"DoLoad  "
            + b"\x4e\x56\x00\x00\x4e\x5e\x4e\x75" + b"LoadScen" + b"\x4e\x56")
    (code / "CODE_4.bin").write_bytes(data)
    index = make_index(tmp_path, [(0x140004, "File_LoadCity"), (0x14002c, "Listed")])
    rows = ns.scan(code, [index])
    by_name = {row["slot_text"]: row for row in rows}
    assert by_name["DoLoad"]["function_entry"] == "00140004"
    assert by_name["DoLoad"]["mapped"] == "yes"
    assert by_name["LoadScen"]["function_entry"] == "0014001c"
    assert by_name["LoadScen"]["mapped"] == "yes"
    assert "inferred" in by_name["LoadScen"]["note"]


def test_scan_rejects_epilogue_inside_a_function_body(tmp_path):
    code = tmp_path / "rsrc"
    code.mkdir()
    # A false epilogue+name at +0x10 is followed by the real epilogue at +0x1c;
    # the candidate ends only at the real one.
    data = (b"\x00\x00\x00\x00" + b"\x4e\x56\x00\x00" + b"\x4e\x71" * 4
            + b"\x4e\x5e\x4e\x75" + b"MidBody " + b"\x4e\x5e\x4e\x75"
            + b"RealEnd " + b"\x4e\x56")
    (code / "CODE_4.bin").write_bytes(data)
    index = make_index(tmp_path, [(0x140004, "Listed"), (0x140028, "Next")])
    rows = ns.scan(code, [index])
    by_name = {row["slot_text"]: row for row in rows}
    assert by_name["MidBody"]["mapped"] == "no"
    assert "another epilogue" in by_name["MidBody"]["note"]
    assert by_name["RealEnd"]["mapped"] == "yes"


def test_scan_skips_code_zero(tmp_path):
    code = tmp_path / "rsrc"
    code.mkdir()
    (code / "CODE_0.bin").write_bytes(
        make_code(b"\x4e\x56\x00\x00", b"\x4e\x5e\x4e\x75", b"TableNam"))
    assert ns.scan(code, [make_index(tmp_path, [])]) == []


def test_write_tsv_sorted_and_lf_only(tmp_path):
    path = tmp_path / "name_slots.tsv"
    rows = [
        {"slot_addr": "120628", "function_entry": "12046a", "slot_text": "MouseEve",
         "segment": "2", "epilogue": "unlk_rts", "mapped": "yes", "note": ""},
        {"slot_addr": "110260", "function_entry": "-", "slot_text": "NuNz",
         "segment": "1", "epilogue": "rts", "mapped": "no", "note": "no function"},
    ]
    ns.write_tsv(path, sorted(rows, key=lambda row: int(row["slot_addr"], 16)))
    raw = path.read_bytes()
    assert b"\r" not in raw
    lines = raw.decode("utf-8").splitlines()
    assert lines[0] == ns.HEADER
    assert lines[1].startswith("110260\t-\tNuNz\t1\trts\tno")
    assert lines[2].startswith("120628\t12046a\tMouseEve\t2\tunlk_rts\tyes")
