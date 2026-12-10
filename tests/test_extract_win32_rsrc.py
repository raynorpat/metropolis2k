"""Tests for the build-time Win32 .rsrc extractor.

The synthetic fixture is a tiny but structurally valid PE32 image with one
.rsrc section.  It exercises every template parser without needing the
copyrighted demo binary; one integration test runs against work/win95 only
when the caller has extracted the demo.
"""
from __future__ import annotations

import struct
from pathlib import Path

import extract_win32_rsrc as x

ROOT = Path(__file__).resolve().parents[1]
REAL_DEMO = ROOT / "work" / "win95" / "simdemo.exe"


# ---------------------------------------------------------------------------
# Fixture builders
# ---------------------------------------------------------------------------


def _utf16z(text: str) -> bytes:
    return text.encode("utf-16-le") + b"\x00\x00"


def _menu_template() -> bytes:
    """File -> Exit; Help -> About, with MF_END closing both submenus."""
    out = bytearray(struct.pack("<HH", 0, 0))  # MENUHEADER
    out += struct.pack("<H", 0x0010) + _utf16z("&File")  # popup, no id
    out += struct.pack("<HH", 0x0080, 101) + _utf16z("E&xit\tCtrl+X")
    out += struct.pack("<H", 0x0090) + _utf16z("&Help")  # popup | MF_END
    out += struct.pack("<HH", 0x0080, 102) + _utf16z("&About")
    return bytes(out)


def _var_ordinal(value: int) -> bytes:
    return struct.pack("<HH", 0xFFFF, value)


def _var_string(value: str) -> bytes:
    return _utf16z(value)


def _dialog_template() -> bytes:
    style = 0x80C800C0  # WS_POPUP|WS_CAPTION|WS_SYSMENU|DS_MODALFRAME|DS_SETFONT
    out = bytearray()
    out += struct.pack("<IIHhhhh", style, 0, 2, 10, 10, 100, 50)
    out += struct.pack("<H", 0)            # no menu
    out += struct.pack("<H", 0)            # no window class
    out += _var_string("Synthetic Dialog")
    out += struct.pack("<H", 8) + _utf16z("MS Sans Serif")  # DS_SETFONT
    out += b"\x00" * ((-len(out)) % 4)
    # Visible default button.
    out += struct.pack("<IIhhhhH", 0x50010000, 0, 10, 10, 40, 14, 1)
    out += _var_ordinal(0x80) + _var_string("OK")
    out += struct.pack("<H", 0)
    out += b"\x00" * ((-len(out)) % 4)
    # Hidden static with the legacy IDC_STATIC id (0xFFFF).
    out += struct.pack("<IIhhhhH", 0x40000000, 0, 10, 30, 40, 8, 0xFFFF)
    out += _var_ordinal(0x82) + struct.pack("<H", 0)
    out += struct.pack("<H", 0)
    out += b"\x00" * ((-len(out)) % 4)
    return bytes(out)


def _string_table() -> bytes:
    out = bytearray()
    for index in range(16):
        text = {0: "Hello", 1: "World"}.get(index, "")
        out += struct.pack("<H", len(text))
        out += text.encode("utf-16-le")
    return bytes(out)


def _accelerators() -> bytes:
    return (struct.pack("<HHHH", 0x0B, 0x70, 0x8001, 0) +
            struct.pack("<HHHH", 0x01, 0x70, 0x0100, 0))


def _dib(width: int = 1, height: int = 1, bit_count: int = 1) -> bytes:
    """A small bottom-up DIB; validity matters only to the file wrappers."""
    row = ((width * bit_count + 31) // 32) * 4
    if bit_count <= 8:
        colors = 1 << bit_count
        palette = colors * 4
    else:
        palette = 0
    image = row * height
    header = struct.pack("<IiiHHIIiiII", 40, width, height * 2, 1, bit_count,
                         0, image * 2, 0, 0, colors, 0)
    return header + b"\x00" * (palette + image * 2)


def _group_icon(icon_id: int, payload: bytes) -> bytes:
    entry = struct.pack("<BBBBHHIH", 1, 1, 2, 0, 1, 1, len(payload), icon_id)
    return struct.pack("<HHH", 0, 1, 1) + entry


def _group_cursor(cursor_id: int, payload: bytes) -> bytes:
    entry = struct.pack("<HHHHIH", 1, 2, 1, 1, len(payload), cursor_id)
    return struct.pack("<HHH", 0, 2, 1) + entry


def _resource_section(resources: list[tuple[int | str, int | str, int, bytes]]) -> bytes:
    """Build a three-level resource directory with names, entries and blobs."""
    by_type: dict[int | str, dict[int | str, list[tuple[int, bytes]]]] = {}
    for rtype, name, language, payload in resources:
        by_type.setdefault(rtype, {}).setdefault(name, []).append((language, payload))

    def order(value):
        return (0, value) if isinstance(value, int) else (1, value)

    types = sorted(by_type, key=order)
    position = 16 + 8 * len(types)
    type_offsets: dict[int | str, int] = {}
    name_offsets: dict[tuple[int | str, int | str], int] = {}
    data_offsets: dict[tuple[int | str, int | str, int], int] = {}
    for rtype in types:
        type_offsets[rtype] = position
        position += 16 + 8 * len(by_type[rtype])
        for name in sorted(by_type[rtype], key=order):
            name_offsets[(rtype, name)] = position
            position += 16 + 8 * len(by_type[rtype][name])
            for language, _payload in by_type[rtype][name]:
                data_offsets[(rtype, name, language)] = position
                position += 16

    string_offsets: dict[int | str, int] = {}
    for value in (*types, *(n for _t, n in name_offsets)):
        if isinstance(value, str):
            string_offsets[value] = position
            position += 2 + len(value) * 2

    blob_offsets: dict[tuple[int | str, int | str, int], int] = {}
    blobs = bytearray()
    for rtype in types:
        for name in sorted(by_type[rtype], key=order):
            for language, payload in by_type[rtype][name]:
                while (position + len(blobs)) % 4:
                    blobs += b"\x00"
                blob_offsets[(rtype, name, language)] = position + len(blobs)
                blobs += payload

    section = bytearray(position + len(blobs))

    def name_field(value: int | str) -> int:
        if isinstance(value, int):
            return value
        return 0x80000000 | string_offsets[value]

    root = 0
    struct.pack_into("<IIHHHH", section, root, 0, 0, 0, 0, 0, len(types))
    for index, rtype in enumerate(types):
        entry = root + 16 + index * 8
        struct.pack_into("<II", section, entry,
                         name_field(rtype), 0x80000000 | type_offsets[rtype])

    for rtype in types:
        directory = type_offsets[rtype]
        names = sorted(by_type[rtype], key=order)
        struct.pack_into("<IIHHHH", section, directory, 0, 0, 0, 0, 0, len(names))
        for index, name in enumerate(names):
            entry = directory + 16 + index * 8
            struct.pack_into("<II", section, entry,
                             name_field(name),
                             0x80000000 | name_offsets[(rtype, name)])

    for rtype in types:
        for name in sorted(by_type[rtype], key=order):
            directory = name_offsets[(rtype, name)]
            languages = by_type[rtype][name]
            struct.pack_into("<IIHHHH", section, directory, 0, 0, 0, 0, 0,
                             len(languages))
            for index, (language, _payload) in enumerate(languages):
                entry = directory + 16 + index * 8
                struct.pack_into("<II", section, entry, language,
                                 data_offsets[(rtype, name, language)])

    for rtype in types:
        for name in sorted(by_type[rtype], key=order):
            for language, payload in by_type[rtype][name]:
                entry = data_offsets[(rtype, name, language)]
                struct.pack_into("<IIII", section, entry,
                                 0x2000 + blob_offsets[(rtype, name, language)],
                                 len(payload), 0, 0)  # CodePage deliberately 0

    for value, offset in string_offsets.items():
        struct.pack_into("<H", section, offset, len(value))
        section[offset + 2:offset + 2 + len(value) * 2] = value.encode("utf-16-le")

    section[position:] = blobs
    return bytes(section)


def _synthetic_pe() -> bytes:
    icon = _dib()
    cursor = struct.pack("<HH", 7, 9) + _dib()
    resources = [
        (x.RT_MENU, 1, 0x409, _menu_template()),
        (x.RT_DIALOG, 100, 0x409, _dialog_template()),
        (x.RT_STRING, 1, 0x409, _string_table()),
        (x.RT_ACCELERATOR, 2, 0x409, _accelerators()),
        (x.RT_ICON, 10, 0x409, icon),
        (x.RT_GROUP_ICON, 2, 0x409, _group_icon(10, icon)),
        (x.RT_CURSOR, 20, 0x409, cursor),
        (x.RT_GROUP_CURSOR, 1000, 0x409, _group_cursor(20, cursor)),
        (x.RT_BITMAP, 30, 0x409, _dib(bit_count=8)),
        (x.RT_VERSION, 1, 0x409, b"VERSION-BYTES"),
        (240, 190, 0x409, b"\x47\x01\x03\x04Custom"),
    ]
    section = _resource_section(resources)
    raw_size = (len(section) + 0x1FF) & ~0x1FF

    e_lfanew = 0x40
    optional_size = 0xE0
    section_table = e_lfanew + 4 + 20 + optional_size
    raw_pointer = 0x200

    data = bytearray(raw_pointer + raw_size)
    data[0:2] = b"MZ"
    struct.pack_into("<I", data, 0x3C, e_lfanew)
    data[e_lfanew:e_lfanew + 4] = b"PE\0\0"
    struct.pack_into("<HHIIIHH", data, e_lfanew + 4,
                     0x014C, 1, 0, 0, 0, optional_size, 0x0102)
    optional = e_lfanew + 24
    struct.pack_into("<H", data, optional, 0x10B)
    struct.pack_into("<I", data, optional + 16, 0x1000)   # entry point
    struct.pack_into("<I", data, optional + 20, 0x1000)   # base of code
    struct.pack_into("<I", data, optional + 28, 0x400000)  # image base
    struct.pack_into("<I", data, optional + 32, 0x1000)   # section align
    struct.pack_into("<I", data, optional + 36, 0x200)    # file align
    struct.pack_into("<I", data, optional + 56, 0x3000)   # size of image
    struct.pack_into("<I", data, optional + 60, 0x200)    # size of headers
    struct.pack_into("<H", data, optional + 68, 3)        # GUI subsystem
    struct.pack_into("<I", data, optional + 92, 16)       # data directory count
    struct.pack_into("<II", data, optional + 96 + 16,
                     0x2000, len(section))                # resource directory

    header = section_table
    data[header:header + 8] = b".rsrc\0\0\0"
    struct.pack_into("<IIIIIIHHI", data, header + 8,
                     len(section), 0x2000, raw_size, raw_pointer,
                     0, 0, 0, 0, 0x40000040)
    data[raw_pointer:raw_pointer + len(section)] = section
    return bytes(data)


# ---------------------------------------------------------------------------
# Parser tests
# ---------------------------------------------------------------------------


def test_parse_menu_preserves_popups_ids_and_text():
    items = x.parse_menu(_menu_template())
    assert [item.text for item in items] == ["&File", "&Help"]
    assert items[0].children[0].item_id == 101
    assert items[0].children[0].text == "E&xit\tCtrl+X"
    assert items[1].children[0].item_id == 102
    assert items[1].children[0].flags & 0x80


def test_parse_legacy_dialog_keeps_hidden_control_and_static_id():
    dialog = x.parse_dialog(_dialog_template())
    assert not dialog.extended
    assert dialog.style == 0x80C800C0
    assert dialog.title == "Synthetic Dialog"
    assert dialog.font == (8, 400, 0, 0, "MS Sans Serif")
    assert [item.item_id for item in dialog.items] == [1, -1]
    assert dialog.items[0].class_value == 0x80
    assert dialog.items[1].style == 0x40000000  # no WS_VISIBLE


def test_parse_string_table_maps_sixteen_slots():
    entries = x.parse_string_table(_string_table())
    assert len(entries) == 16
    assert entries[0] == (0, "Hello")
    assert entries[1] == (1, "World")
    assert all(text == "" for _index, text in entries[2:])


def test_parse_accelerators_preserves_f1_virtual_key():
    accelerators = x.parse_accelerators(_accelerators())
    assert [(a.flags, a.key, a.command) for a in accelerators] == [
        (0x0B, 0x70, 0x8001), (0x01, 0x70, 0x0100)]
    rendered = x.render_accelerators(2, accelerators, lambda _m: None)
    assert "0x70, 32769" in rendered  # numeric, so RC cannot fold the key
    assert "// VK_F1" in rendered      # 0x70 with VIRTKEY is F1, not 'p'


def test_resource_id_uses_bare_identifier_for_string_names():
    assert x.resource_id(3) == "3"
    assert x.resource_id("SYNTH_DLG") == "SYNTH_DLG"


def test_language_comes_from_directory_not_data_entry_codepage(tmp_path):
    exe = tmp_path / "synth.exe"
    exe.write_bytes(_synthetic_pe())
    pe = x.PEImage(exe.read_bytes())
    resources = pe.resources()
    assert resources
    assert {resource.language for resource in resources} == {0x409}
    result = x.extract(exe, tmp_path / "out")
    assert "LANGUAGE 9, 1" in result.rc_path.read_text(encoding="ascii")


# ---------------------------------------------------------------------------
# Extraction tests
# ---------------------------------------------------------------------------


def test_extract_synthetic_pe_emits_compilable_shapes(tmp_path):
    exe = tmp_path / "synth.exe"
    exe.write_bytes(_synthetic_pe())
    out = tmp_path / "generated"
    result = x.extract(exe, out)
    rc = result.rc_path.read_text(encoding="ascii")

    assert "#pragma code_page(1252)" in rc
    assert "WS_VISIBLE" in rc
    assert "RT_VERSION" in rc
    assert "1 MENU" in rc
    assert "100 DIALOGEX" in rc
    assert "CONTROL \"OK\", 1, \"BUTTON\", 0x50010000" in rc
    assert "0x40000000 & ~0x10000000" in rc
    assert "STRINGTABLE" in rc
    assert '0 "Hello"' in rc and '1 "World"' in rc
    assert "2 ACCELERATORS" in rc
    assert '2 ICON "icon_2.ico"' in rc
    assert '1000 CURSOR "cursor_1000.cur"' in rc
    assert '30 BITMAP "bitmap_30.bmp"' in rc
    assert '190 240 "raw_240_190.bin"' in rc
    assert "VERSION-BYTES" not in rc  # raw VERSION cannot be spelled in RC

    assert (out / "raw_240_190.bin").read_bytes() == b"\x47\x01\x03\x04Custom"
    icon = (out / "icon_2.ico").read_bytes()
    cursor = (out / "cursor_1000.cur").read_bytes()
    bitmap = (out / "bitmap_30.bmp").read_bytes()
    assert struct.unpack_from("<HHH", icon, 0) == (0, 1, 1)
    assert struct.unpack_from("<HHH", cursor, 0) == (0, 2, 1)
    assert struct.unpack_from("<HH", cursor, 10) == (7, 9)  # hotspot x/y
    assert bitmap.startswith(b"BM")
    assert struct.unpack_from("<I", bitmap, 10)[0] == 14 + 40 + 256 * 4

    counts = result.counts
    assert counts["RT_MENU"] == 1
    assert counts["RT_DIALOG"] == 1
    assert counts["RT_STRING"] == 1
    assert counts["RT_GROUP_ICON"] == 1
    assert counts["RT_GROUP_CURSOR"] == 1
    assert counts["RT_BITMAP"] == 1
    assert counts["240"] == 1
    assert any("RT_VERSION" in warning for warning in result.warnings)


def test_extract_is_repeatable_and_removes_stale_assets(tmp_path):
    exe = tmp_path / "synth.exe"
    exe.write_bytes(_synthetic_pe())
    out = tmp_path / "generated"
    out.mkdir()
    (out / "stale.bmp").write_bytes(b"stale")
    first = x.extract(exe, out)
    second = x.extract(exe, out)
    assert not (out / "stale.bmp").exists()
    assert first.rc_path.read_bytes() == second.rc_path.read_bytes()


def test_real_demo_extraction_when_available(tmp_path):
    if not REAL_DEMO.is_file():
        import pytest
        pytest.skip("work/win95/simdemo.exe is not present")
    result = x.extract(REAL_DEMO, tmp_path / "generated")
    rc = result.rc_path.read_text(encoding="ascii")
    assert result.counts["RT_MENU"] == 7
    assert result.counts["RT_DIALOG"] == 35
    assert result.counts["RT_STRING"] == 84
    assert result.counts["RT_GROUP_ICON"] == 5
    assert result.counts["RT_GROUP_CURSOR"] == 101
    assert result.counts["RT_BITMAP"] == 35
    assert result.counts["240"] == 1
    assert "3 MENU" in rc
    assert '190 240 "raw_240_190.bin"' in rc
    raw_custom = (tmp_path / "generated" / "raw_240_190.bin").read_bytes()
    assert len(raw_custom) == 81
    assert raw_custom[:4] == b"G\x01\x03\x04"
    assert (tmp_path / "generated" / "icon_3.ico").is_file()
