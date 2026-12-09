import struct

import pytest

import resfork


def build_fork(payload=b"ABCD"):
    """One resource: type CODE, id 1, name Main, holding payload."""
    rdata = struct.pack(">I", len(payload)) + payload
    data_off, map_off = 16, 16 + len(rdata)            # 16-byte header, then data, then map
    type_list_off = 28                      # header copy 16 + handle 4 + ref 2 + attrs 2 + two offsets
    type_list = b"\x00\x00" + b"CODE" + b"\x00\x00" + struct.pack(">H", 10)   # refs follow the count and this entry
    ref_list = struct.pack(">hHII", 1, 0, 0, 0)   # id 1, name at 0, attrs 0, data at 0
    name_list = b"\x04Main"
    name_list_off = type_list_off + len(type_list) + len(ref_list)

    def header(map_len):
        return struct.pack(">IIII", data_off, map_off, len(rdata), map_len)

    rmap = (header(0) + b"\x00" * 4 + b"\x00\x00" + b"\x00\x00"
            + struct.pack(">HH", type_list_off, name_list_off) + type_list + ref_list + name_list)
    rmap = rmap[:12] + struct.pack(">I", len(rmap)) + rmap[16:]
    return header(len(rmap)) + rdata + rmap


def build_appledouble(type_code=b"APPL", creator=b"SCDH", payload=b"ABCD"):
    rsrc = build_fork(payload)
    finder = type_code + creator + b"\x00" * 8              # 16 bytes: type, creator, flags, location, folder
    # Magic, version, 16 filler bytes, entry count (26 bytes), then 12 bytes per entry.
    header = struct.pack(">II", 0x00051607, 0x00020000) + b"\x00" * 16 + struct.pack(">H", 2)
    return header + struct.pack(">III", 9, 50, len(finder)) + struct.pack(">III", 2, 66, len(rsrc)) + finder + rsrc


def test_parse_single_named_resource():
    resources = resfork.parse_resource_fork(build_fork())
    assert resources == [{"type": "CODE", "id": 1, "name": "Main", "attrs": 0, "size": 4, "data": b"ABCD"}]


def test_appledouble_finder_info_and_resource_fork():
    entries = resfork.read_appledouble(build_appledouble())
    assert resfork.finder_info(entries) == {"type": "APPL", "creator": "SCDH", "flags": 0}
    assert entries[resfork.AD_RESOURCE_FORK] == build_fork()


def test_inventory_pairs_side_car_with_data_fork(tmp_path):
    (tmp_path / "SimCity 2000 Demo").write_bytes(b"\x00" * 4)          # the data fork
    (tmp_path / "._SimCity 2000 Demo").write_bytes(build_appledouble())  # the resource fork
    records = resfork.inventory(tmp_path)
    assert len(records) == 1
    record = records[0]
    assert (record["type"], record["creator"]) == ("APPL", "SCDH")
    assert record["data_fork_size"] == 4
    assert record["resource_fork_size"] == len(build_fork())
    assert [r["type"] for r in record["resources"]] == ["CODE"]


def test_dump_writes_one_file_per_resource(tmp_path):
    (tmp_path / "in").mkdir()
    (tmp_path / "in" / "._App").write_bytes(build_appledouble())
    written = resfork.dump(tmp_path / "in", tmp_path / "out", file_name="App")
    assert [p.name for p in written] == ["CODE_1_Main.bin"]
    assert written[0].read_bytes() == b"ABCD"


def test_dump_by_type_ignores_other_types(tmp_path):
    (tmp_path / "in").mkdir()
    (tmp_path / "in" / "._App").write_bytes(build_appledouble(b"APPL", b"SCDD", b"APPLDATA"))
    (tmp_path / "in" / "._Notes").write_bytes(build_appledouble(b"TEXT", b"ttxt", b"TEXTDATA"))
    written = resfork.dump(tmp_path / "in", tmp_path / "out", type_code="APPL")
    assert [p.name for p in written] == ["CODE_1_Main.bin"]
    assert written[0].read_bytes() == b"APPLDATA"


def test_dump_by_unknown_type_exits_nonzero(tmp_path):
    (tmp_path / "in").mkdir()
    (tmp_path / "in" / "._App").write_bytes(build_appledouble())
    with pytest.raises(SystemExit) as excinfo:
        resfork.dump(tmp_path / "in", tmp_path / "out", type_code="ZZZZ")
    assert excinfo.value.code != 0
    assert "ZZZZ" in str(excinfo.value)


def test_dump_by_ambiguous_type_names_both_candidates(tmp_path):
    (tmp_path / "in").mkdir()
    (tmp_path / "in" / "._Alpha").write_bytes(build_appledouble(b"APPL", b"SCDD", b"ALPHA"))
    (tmp_path / "in" / "._Beta").write_bytes(build_appledouble(b"APPL", b"SCDD", b"BETA"))
    with pytest.raises(SystemExit) as excinfo:
        resfork.dump(tmp_path / "in", tmp_path / "out", type_code="APPL")
    assert excinfo.value.code != 0
    assert "Alpha" in str(excinfo.value) and "Beta" in str(excinfo.value)


def test_dump_requires_exactly_one_selector(tmp_path):
    (tmp_path / "in").mkdir()
    with pytest.raises(SystemExit) as excinfo:
        resfork.dump(tmp_path / "in", tmp_path / "out")
    assert excinfo.value.code != 0
    with pytest.raises(SystemExit) as excinfo:
        resfork.dump(tmp_path / "in", tmp_path / "out", file_name="App", type_code="APPL")
    assert excinfo.value.code != 0
