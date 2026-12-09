import collections
from pathlib import Path

import systemless_segments as seg


def test_parse_all_traps_reads_pc_and_word():
    text = (
        "[ALL-TRAP] PC=$0045602A trap=$A9F0 base=$A9F0 tool=true num=0x1F0\n"
        "[TRAP] GetPicture(131) -> handle=$002058E4 ptr=$002E1398\n"
        "[ALL-TRAP] PC=$0049E436 trap=$A346 base=$A046 tool=false num=0x046\n"
    )
    assert seg.parse_all_traps(text) == [(0x0045602A, 0xA9F0), (0x0049E436, 0xA346)]


def test_scan_segment_keeps_header_offset(tmp_path):
    path = tmp_path / "CODE_1.bin"
    path.write_bytes(b"\x00\x00\x00\x00" + bytes.fromhex("A04A4E75"))
    assert seg.scan_segment(path) == {(4, 0xA04A)}


def test_recover_base_matches_word_and_pc_minus_two():
    sites = {(4, 0xA975), (10, 0xA970)}
    runtime = [(0x1006, 0xA975), (0x100C, 0xA970), (0x1006, 0xA975)]
    base, matches = seg.recover_base(sites, runtime)
    assert base == 0x1000
    assert matches == 2


def test_map_dispatches_counts_and_unmatched():
    segments = {1: {(4, 0xA975)}}
    bases = {1: 0x1000}
    fired, unmatched, ambiguous = seg.map_dispatches(
        [(0x1006, 0xA975), (0x1006, 0xA975), (0x2000, 0xA970)],
        segments,
        bases,
    )
    assert fired[1][0xA975] == 2
    assert unmatched == 1
    assert ambiguous == 0


def test_format_traps_uses_counts_and_names():
    census = {0xA975: ("TickCount", 61)}
    assert seg.format_traps(
        collections.Counter({0xA975: 8754}), census, {}, limit=3
    ) == "0xA975 TickCount (8754)"
    assert seg.format_traps([0xA970], census, {0xA970: "GetNextEvent"}) == (
        "0xA970 GetNextEvent"
    )


def test_write_tsv_has_one_row_per_segment(tmp_path):
    path = tmp_path / "runtime_segments.tsv"
    segments = {2: {(4, 0xA975), (6, 0xA9EB)}, 6: {(8, 0xAA14)}}
    bases = {2: 0x20BBF4, 6: 0x2E349C}
    fired = {
        2: collections.Counter({0xA975: 5}),
        6: collections.Counter({0xAA14: 3}),
    }
    census = {
        0xA975: ("TickCount", 61),
        0xA9EB: ("FP68K", 240),
        0xAA14: ("RGBForeColor", 77),
    }
    seg.write_tsv(path, segments, bases, fired, census, {}, [2, 6])
    lines = path.read_text(encoding="utf-8").splitlines()
    assert lines[0] == "segment\tbase\tdispatches\ttop_traps\tcold_traps\tpriority"
    assert len(lines) == 3
    assert lines[1].startswith("CODE 2\t0x20BBF4\t5\t")
    assert "0xA9EB FP68K" in lines[1].split("\t")[4]
    assert lines[2].startswith("CODE 6\t0x2E349C\t3\t")
