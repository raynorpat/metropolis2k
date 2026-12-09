import json

import xref


def test_classify_relations():
    assert xref.classify(b"A B", b"A B") == "identical"
    assert xref.classify(b"A  B\r\n", b"A B") == "whitespace-equal"
    assert xref.classify(b"A B", b"A C") == "differs"


def test_printable_runs_respects_minimum():
    assert xref.printable_runs(b"\x00hello!\x00world!\x00") == [(1, "hello!"), (8, "world!")]
    assert xref.printable_runs(b"\x00abc\x00") == []


def test_text_mapping_classifies_and_marks_dos_only():
    texts = [
        (3, "TXT3", 0x300, 3, b"xyz"),
        (1, "TXT1", 0x100, 3, b"abc"),
        (2, "TXT2", 0x200, 5, b"d e  f"),
    ]
    mac_texts = {1: {"name": "One", "size": 3, "data": b"abc"},
                 2: {"name": "Two", "size": 4, "data": b"d e f"}}
    rows = xref.text_mapping_rows(texts, mac_texts)
    assert [row["relation"] for row in rows] == ["identical", "whitespace-equal", "dos-only"]
    assert [row["mac_id"] for row in rows] == ["1", "2", "-"]
    assert rows[2]["dos_name"] == "TXT3"
    assert rows[2]["note"] == "no Mac TEXT with this id"


def test_load_mac_texts_reads_declared_name_and_size(tmp_path):
    (tmp_path / "TEXT_1_One.bin").write_bytes(b"abc")
    resources = tmp_path / "resources.json"
    resources.write_text(json.dumps([{
        "type": "APPL",
        "resources": [{"type": "TEXT", "id": 1, "name": "One", "size": 3}],
    }]), encoding="utf-8")
    mac_texts = xref.load_mac_texts(resources, tmp_path)
    assert mac_texts == {1: {"name": "One", "size": 3, "data": b"abc"}}


def test_shared_strings_is_exact_not_substring_or_whitespace(tmp_path):
    rsrc = tmp_path / "rsrc"
    rsrc.mkdir()
    (rsrc / "DATA_0.bin").write_bytes(b"\x00Reticulating Splin\x00")
    (rsrc / "STRS_0.bin").write_bytes(
        b"\x00Reticulating Splines\x00Unable To Load.  Old File Version\x00")
    exe = (b"\x00Reticulating Splines\x00Unable To Load. Old File Version\x00")
    rows = xref.shared_string_rows(exe, rsrc)
    assert [row["dos_text"] for row in rows] == ["Reticulating Splines"]
    assert rows[0]["mac_resource"] == "STRS_0.bin"
    assert rows[0]["in_strs0"] == "yes"
    assert rows[0]["match_kind"] == "exact"
