import json
import struct

import pytest

import resfork


def build_fork(payload=b"ABCD", *, type_code=b"CODE", resource_id=1, name="Main",
               attrs=0, data_offset=0):
    """One resource, optionally preceded by padding inside the data area."""
    rdata = b"\x00" * data_offset + struct.pack(">I", len(payload)) + payload
    data_off, map_off = 16, 16 + len(rdata)            # 16-byte header, then data, then map
    type_list_off = 28                      # header copy 16 + handle 4 + ref 2 + attrs 2 + two offsets
    type_list = b"\x00\x00" + type_code + b"\x00\x00" + struct.pack(">H", 10)   # refs follow the count and this entry
    name_offset = 0xFFFF if name is None else 0
    ref_list = struct.pack(">hHII", resource_id, name_offset,
                           (attrs << 24) | data_offset, 0)
    if name is None:
        name_list = b"\x00"
    else:
        encoded = name.encode("mac-roman")
        name_list = bytes([len(encoded)]) + encoded
    name_list_off = type_list_off + len(type_list) + len(ref_list)

    def header(map_len):
        return struct.pack(">IIII", data_off, map_off, len(rdata), map_len)

    rmap = (header(0) + b"\x00" * 4 + b"\x00\x00" + b"\x00\x00"
            + struct.pack(">HH", type_list_off, name_list_off) + type_list + ref_list + name_list)
    rmap = rmap[:12] + struct.pack(">I", len(rmap)) + rmap[16:]
    return header(len(rmap)) + rdata + rmap


def build_empty_type_fork():
    """A valid fork whose type count is 0xFFFF, meaning no types."""
    data_off = map_off = 16
    type_list_off = 28
    name_list_off = 30

    def header(map_len):
        return struct.pack(">IIII", data_off, map_off, 0, map_len)

    rmap = (header(0) + b"\x00" * 4 + b"\x00\x00" + b"\x00\x00"
            + struct.pack(">HH", type_list_off, name_list_off) + b"\xFF\xFF" + b"\x00")
    rmap = rmap[:12] + struct.pack(">I", len(rmap)) + rmap[16:]
    return header(len(rmap)) + rmap


def build_duplicate_fork():
    """One CODE type with two references sharing id 1, so dump stems collide."""
    first, second = b"AAAA", b"BBBB"
    rdata = (struct.pack(">I", len(first)) + first
             + struct.pack(">I", len(second)) + second)
    data_off, map_off = 16, 16 + len(rdata)
    type_list_off = 28
    type_list = b"\x00\x00" + b"CODE" + struct.pack(">H", 1) + struct.pack(">H", 10)
    ref_list = (struct.pack(">hHII", 1, 0xFFFF, 0, 0)
                + struct.pack(">hHII", 1, 0xFFFF, len(first) + 4, 0))
    name_list = b"\x00"
    name_list_off = type_list_off + len(type_list) + len(ref_list)

    def header(map_len):
        return struct.pack(">IIII", data_off, map_off, len(rdata), map_len)

    rmap = (header(0) + b"\x00" * 4 + b"\x00\x00" + b"\x00\x00"
            + struct.pack(">HH", type_list_off, name_list_off) + type_list + ref_list + name_list)
    rmap = rmap[:12] + struct.pack(">I", len(rmap)) + rmap[16:]
    return header(len(rmap)) + rdata + rmap


def build_appledouble(type_code=b"APPL", creator=b"SCDH", payload=b"ABCD", *, fork=None):
    rsrc = build_fork(payload) if fork is None else fork
    finder = type_code + creator + b"\x00" * 8              # 16 bytes: type, creator, flags, location, folder
    # Magic, version, 16 filler bytes, entry count (26 bytes), then 12 bytes per entry.
    header = struct.pack(">II", 0x00051607, 0x00020000) + b"\x00" * 16 + struct.pack(">H", 2)
    return header + struct.pack(">III", 9, 50, len(finder)) + struct.pack(">III", 2, 66, len(rsrc)) + finder + rsrc


def test_parse_single_named_resource():
    resources = resfork.parse_resource_fork(build_fork())
    assert resources == [{"type": "CODE", "id": 1, "name": "Main", "attrs": 0, "size": 4, "data": b"ABCD"}]


def test_attributes_and_nonzero_data_offset():
    resources = resfork.parse_resource_fork(build_fork(attrs=0x80, data_offset=8))
    assert resources[0]["attrs"] == 0x80
    assert resources[0]["size"] == 4
    assert resources[0]["data"] == b"ABCD"


def test_negative_resource_id_round_trips():
    resources = resfork.parse_resource_fork(build_fork(resource_id=-16402))
    assert resources[0]["id"] == -16402


def test_unnamed_resource_has_none_name():
    resources = resfork.parse_resource_fork(build_fork(name=None))
    assert resources[0]["name"] is None


def test_truncated_data_area_raises_value_error():
    fork = build_fork(payload=b"ABCDEFGH")
    cutoff = 16 + 4 + 4                                # inside the payload, before the map
    truncated = fork[:cutoff] + fork[cutoff + 2:]
    with pytest.raises(ValueError):
        resfork.parse_resource_fork(truncated)


def test_resource_length_past_data_area_raises_value_error():
    fork = bytearray(build_fork())
    struct.pack_into(">I", fork, 16, 999)              # length field at the start of the data area
    with pytest.raises(ValueError, match="CODE 1"):
        resfork.parse_resource_fork(bytes(fork))


def test_data_offset_inside_header_raises_value_error():
    fork = bytearray(build_fork())
    struct.pack_into(">I", fork, 0, 8)
    with pytest.raises(ValueError, match="data offset"):
        resfork.parse_resource_fork(bytes(fork))


def test_name_length_past_name_list_raises_value_error():
    fork = bytearray(build_fork())
    map_off = struct.unpack_from(">I", fork, 4)[0]
    name_list = map_off + struct.unpack_from(">H", fork, map_off + 26)[0]
    fork[name_list] = 0xFF
    with pytest.raises(ValueError, match="name list"):
        resfork.parse_resource_fork(bytes(fork))


def test_list_offset_past_map_raises_value_error():
    type_fork = bytearray(build_fork())
    map_off = struct.unpack_from(">I", type_fork, 4)[0]
    struct.pack_into(">H", type_fork, map_off + 24, 0xFFFF)
    with pytest.raises(ValueError, match="type list"):
        resfork.parse_resource_fork(bytes(type_fork))

    ref_fork = bytearray(build_fork())
    map_off = struct.unpack_from(">I", ref_fork, 4)[0]
    type_list = map_off + struct.unpack_from(">H", ref_fork, map_off + 24)[0]
    struct.pack_into(">H", ref_fork, type_list + 8, 0xFFFF)
    with pytest.raises(ValueError, match="reference"):
        resfork.parse_resource_fork(bytes(ref_fork))


def test_type_count_ffff_means_no_types():
    assert resfork.parse_resource_fork(build_empty_type_fork()) == []


def test_appledouble_finder_info_and_resource_fork():
    entries = resfork.read_appledouble(build_appledouble())
    assert resfork.finder_info(entries) == {"type": "APPL", "creator": "SCDH", "flags": 0}
    assert entries[resfork.AD_RESOURCE_FORK] == build_fork()


def test_appledouble_wrong_version_raises_value_error():
    data = bytearray(build_appledouble())
    struct.pack_into(">I", data, 4, 0x00010000)
    with pytest.raises(ValueError, match="version"):
        resfork.read_appledouble(bytes(data))


def test_appledouble_entry_past_end_raises_value_error():
    data = bytearray(build_appledouble())
    struct.pack_into(">I", data, 38 + 4, 10_000)       # entry 2's offset field
    with pytest.raises(ValueError, match="entry"):
        resfork.read_appledouble(bytes(data))


def test_finder_info_defaults_and_nulls():
    assert resfork.finder_info({}) == {"type": None, "creator": None, "flags": None}
    nulls = {resfork.AD_FINDER_INFO: b"\x00" * 16}
    assert resfork.finder_info(nulls) == {"type": None, "creator": None, "flags": 0}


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


def test_inventory_records_have_uniform_shape(tmp_path):
    (tmp_path / "Plain").write_bytes(b"x")
    (tmp_path / "._App").write_bytes(build_appledouble())
    records = resfork.inventory(tmp_path)
    assert [r["name"] for r in records] == ["App", "Plain"]
    keys = {"name", "data_fork_size", "resource_fork_size", "type", "creator", "flags", "resources"}
    assert all(set(r) == keys for r in records)
    plain = next(r for r in records if r["name"] == "Plain")
    assert (plain["type"], plain["creator"], plain["flags"]) == (None, None, None)


def test_inventory_sorted_by_name_and_lf_output(tmp_path):
    (tmp_path / "in" / "a").mkdir(parents=True)
    (tmp_path / "in" / "z").mkdir()
    (tmp_path / "in" / "a" / "._Zulu").write_bytes(build_appledouble())
    (tmp_path / "in" / "z" / "._Alpha").write_bytes(build_appledouble())
    output = tmp_path / "resources.json"
    assert resfork.main(["inventory", str(tmp_path / "in"), "-o", str(output)]) == 0
    raw = output.read_bytes()
    assert b"\r" not in raw
    assert raw.endswith(b"\n")
    assert [r["name"] for r in json.loads(raw)] == ["Alpha", "Zulu"]


def test_dump_writes_one_file_per_resource(tmp_path):
    (tmp_path / "in").mkdir()
    (tmp_path / "in" / "._App").write_bytes(build_appledouble())
    written = resfork.dump(tmp_path / "in", tmp_path / "out", file_name="App")
    assert [p.name for p in written] == ["CODE_1.bin"]
    assert written[0].read_bytes() == b"ABCD"


def test_dump_rejects_colliding_output_names(tmp_path):
    (tmp_path / "in").mkdir()
    (tmp_path / "in" / "._App").write_bytes(build_appledouble(fork=build_duplicate_fork()))
    with pytest.raises(ValueError, match="CODE_1"):
        resfork.dump(tmp_path / "in", tmp_path / "out", file_name="App")
    assert not (tmp_path / "out").exists()


def test_dump_other_types_keep_name_suffix(tmp_path):
    (tmp_path / "in").mkdir()
    (tmp_path / "in" / "._App").write_bytes(build_appledouble(fork=build_fork(type_code=b"TEXT")))
    written = resfork.dump(tmp_path / "in", tmp_path / "out", file_name="App")
    assert [p.name for p in written] == ["TEXT_1_Main.bin"]


def test_dump_by_type_ignores_other_types(tmp_path):
    (tmp_path / "in").mkdir()
    (tmp_path / "in" / "._App").write_bytes(build_appledouble(b"APPL", b"SCDD", b"APPLDATA"))
    (tmp_path / "in" / "._Notes").write_bytes(build_appledouble(b"TEXT", b"ttxt", b"TEXTDATA"))
    written = resfork.dump(tmp_path / "in", tmp_path / "out", type_code="APPL")
    assert [p.name for p in written] == ["CODE_1.bin"]
    assert written[0].read_bytes() == b"APPLDATA"


def test_dump_by_unknown_type_exits_nonzero(tmp_path):
    (tmp_path / "in").mkdir()
    (tmp_path / "in" / "._App").write_bytes(build_appledouble())
    with pytest.raises(SystemExit) as excinfo:
        resfork.dump(tmp_path / "in", tmp_path / "out", type_code="ZZZZ")
    assert excinfo.value.code != 0
    assert "ZZZZ" in str(excinfo.value)


def test_dump_available_types_skips_typeless_file(tmp_path):
    (tmp_path / "in").mkdir()
    (tmp_path / "in" / "._Typeless").write_bytes(build_appledouble(b"\x00" * 4, b"\x00" * 4))
    with pytest.raises(SystemExit) as excinfo:
        resfork.dump(tmp_path / "in", tmp_path / "out", type_code="APPL")
    message = str(excinfo.value)
    assert "available types: none" in message
    assert "\x00" not in message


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
