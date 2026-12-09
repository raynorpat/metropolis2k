import hashlib
from pathlib import Path

import systemless_run


def test_normalize_log_uses_lf_and_one_final_newline():
    assert systemless_run.normalize_log("a\r\nb\rc\n\n") == "a\nb\nc\n"


def test_count_all_traps_counts_only_trace_lines():
    text = (
        "[ALL-TRAP] PC=$0045602A trap=$A9F0 base=$A9F0 tool=true num=0x1F0\n"
        "[TRAP] GetPicture(131) -> handle=$002058E4 ptr=$002E1398\n"
        "[ALL-TRAP] PC=$0049E436 trap=$A346 base=$A046 tool=false num=0x046\n"
    )
    assert systemless_run.count_all_traps(text) == 2


def test_parse_hist_total_reads_summary():
    text = "[TRAP-HIST] top 40 of 117 distinct traps (17220 total dispatches)\n"
    assert systemless_run.parse_hist_total(text) == 17220


def test_parse_hist_total_absent():
    assert systemless_run.parse_hist_total("[TRAP-HIST] nothing\n") is None


def test_sha256_file(tmp_path):
    path = tmp_path / "input.bin"
    path.write_bytes(b"abc")
    assert systemless_run.sha256_file(path) == hashlib.sha256(b"abc").hexdigest().upper()


def test_build_header_names_tool_command_environment_and_input():
    header = systemless_run.build_header(
        "systemless 0.131.0",
        "systemless.exe game.sit --headless --max-ticks 600",
        {"SYSTEMLESS_TRACE_TRAP_COUNTS": "1", "SYSTEMLESS_TRACE_ALL_TRAPS": "1"},
        Path("game.sit"),
        "A" * 64,
        17220,
        17220,
        0,
    )
    assert "# Systemless version: systemless 0.131.0" in header
    assert "# Command: systemless.exe game.sit --headless --max-ticks 600" in header
    assert (
        "# Environment: SYSTEMLESS_TRACE_TRAP_COUNTS=1 SYSTEMLESS_TRACE_ALL_TRAPS=1"
        in header
    )
    assert "# Input SHA-256: " + "A" * 64 in header
    assert "# Total dispatches: 17220" in header
    assert "Warning" not in header


def test_build_header_warns_when_histogram_total_disagrees():
    header = systemless_run.build_header(
        "systemless 0.131.0",
        "cmd",
        {"SYSTEMLESS_TRACE_TRAP_COUNTS": "1", "SYSTEMLESS_TRACE_ALL_TRAPS": "1"},
        Path("game.sit"),
        "B" * 64,
        10,
        9,
        0,
    )
    assert "Warning: TRAP-HIST total 9 differs from ALL-TRAP lines" in header
