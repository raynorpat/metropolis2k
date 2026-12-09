import struct

import pytest

import dosdat


def records(order):
    return (struct.pack(order + "12sI", b"TEXT_USA   ", 0x40)
            + struct.pack(order + "12sI", b"LARGE      ", 0x200) + b"\x00" * 16)


def test_index_reads_names_and_offsets():
    assert dosdat.index(records("<"), "<") == [("TEXT_USA", 0x40), ("LARGE", 0x200)]


def test_pick_uses_rising_offsets_to_choose_byte_order():
    assert dosdat.pick(records("<")) == "<"
    assert dosdat.pick(records(">")) == ">"


def test_validate_rejects_empty_index():
    with pytest.raises(SystemExit, match="empty index"):
        dosdat.validate(dosdat.index(b"", "<"), 0)


def test_validate_rejects_short_file():
    with pytest.raises(SystemExit, match="empty index"):
        dosdat.validate(dosdat.index(b"\x00" * 8, "<"), 8)


def test_validate_rejects_unterminated_name_stream():
    data = struct.pack("<12sI", b"AAAAAAAAAAAA", 0x10) * 3
    with pytest.raises(SystemExit, match="lies inside the"):
        dosdat.validate(dosdat.index(data, "<"), len(data))


def test_validate_rejects_non_monotonic_offsets():
    entries = [("A", 0x100), ("B", 0x300), ("C", 0x200)]
    with pytest.raises(SystemExit, match="not strictly increasing"):
        dosdat.validate(entries, 0x400)


def test_validate_rejects_offset_past_eof():
    entries = [("A", 0x40), ("B", 0x200)]
    with pytest.raises(SystemExit, match="past the end"):
        dosdat.validate(entries, 0x100)


def container(entries, order="<"):
    """Build a valid container: index records followed by the payloads."""
    offset = 16 * len(entries)
    head = b""
    body = b""
    for name, payload in entries:
        head += struct.pack(order + "12sI", name, offset)
        body += payload
        offset += len(payload)
    return head + body


def test_extract_writes_exact_payloads(tmp_path):
    data = container([(b"A.TXT", b"hello\n"), (b"B.BIN", b"\x00\x01\x02")])
    source = tmp_path / "SC2000.DAT"
    source.write_bytes(data)
    out = tmp_path / "dos_files"
    dosdat.main(["extract", str(source), "-o", str(out)])
    assert sorted(p.name for p in out.iterdir()) == ["A.TXT", "B.BIN"]
    assert (out / "A.TXT").read_bytes() == b"hello\n"
    assert (out / "B.BIN").read_bytes() == b"\x00\x01\x02"


def test_extract_rejects_duplicate_names_without_output(tmp_path):
    data = container([(b"A.TXT", b"one"), (b"A.TXT", b"two")])
    source = tmp_path / "SC2000.DAT"
    source.write_bytes(data)
    out = tmp_path / "dos_files"
    with pytest.raises(SystemExit, match="duplicate entry name"):
        dosdat.main(["extract", str(source), "-o", str(out)])
    assert not out.exists()


def test_extract_writes_nothing_when_validation_fails(tmp_path):
    data = struct.pack("<12sI", b"A", 0x10) * 2 + b"payload"
    source = tmp_path / "SC2000.DAT"
    source.write_bytes(data)
    out = tmp_path / "dos_files"
    with pytest.raises(SystemExit, match="lies inside the"):
        dosdat.main(["extract", str(source), "-o", str(out)])
    assert not out.exists()

