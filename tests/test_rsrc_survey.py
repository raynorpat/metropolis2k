import csv
from pathlib import Path

import rsrc_survey

ROOT = Path(__file__).resolve().parents[1]


def test_sample_ids_keeps_all_short_lists_and_ends_of_long_ones():
    assert rsrc_survey.sample_ids([0, 1, 2]) == "0,1,2"
    ids = list(range(20))
    assert rsrc_survey.sample_ids(ids) == "0,1,2,3,4,5,6,7,12,13,14,15,16,17,18,19"


def test_render_is_lf_terminated_with_preamble_and_header():
    rows = [{
        "type": "SPRT", "count": 1, "total_size": 4, "min_id": 128,
        "max_id": 128, "sample_ids": "128", "largest_id": 128,
        "largest_size": 4, "first_bytes": "01 02 03 04", "classification": "custom",
    }]
    text = rsrc_survey.render(rows)
    lines = text.splitlines()
    header = next(index for index, line in enumerate(lines)
                  if line == "\t".join(rsrc_survey.COLUMNS))
    assert header > 0
    assert all(line.startswith("#") for line in lines[:header])
    assert text.endswith("\n")
    assert "\r" not in text
    assert lines[-1].endswith("\tcustom")


def test_survey_accounts_for_every_resource_and_breaks_size_ties(tmp_path):
    app = {"type": "APPL", "resources": [
        {"type": "CODE", "id": 0, "name": None, "size": 4},
        {"type": "CODE", "id": 1, "name": "Two", "size": 4},
        {"type": "SPRT", "id": 128, "name": None, "size": 4},
    ]}
    (tmp_path / "CODE_0.bin").write_bytes(b"\x00\x01\x02\x03")
    (tmp_path / "CODE_1_Two.bin").write_bytes(b"abcd")
    (tmp_path / "SPRT_128.bin").write_bytes(b"wxyz")

    rows, totals = rsrc_survey.survey(app, tmp_path)
    assert totals == {"resources": 3, "types": 2, "bytes": 12,
                      "standard": 1, "custom": 1}
    code = next(row for row in rows if row["type"] == "CODE")
    assert code["sample_ids"] == "0,1"
    assert code["largest_id"] == 0
    assert code["first_bytes"] == "00 01 02 03"
    assert next(row for row in rows if row["type"] == "SPRT")["classification"] == "custom"


def test_committed_survey_table_invariants():
    text = (ROOT / "reports/resource_types.tsv").read_text(encoding="utf-8")
    lines = [line for line in text.splitlines() if not line.startswith("#")]
    assert lines[0] == "\t".join(rsrc_survey.COLUMNS)
    rows = list(csv.DictReader(lines, delimiter="\t"))
    assert len(rows) == 35
    assert sum(int(row["count"]) for row in rows) == 448
    assert sum(int(row["total_size"]) for row in rows) == 2_444_585

    code = next(row for row in rows if row["type"] == "CODE")
    assert int(code["count"]) == 14
    assert [int(rid) for rid in code["sample_ids"].split(",")] == [
        0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 12, 13, 14, 15]

    custom = {row["type"] for row in rows if row["classification"] == "custom"}
    assert custom == {"SPRT", "DATA", "STRS", "ZERO", "SCDD"}
    assert {row["classification"] for row in rows} == {"standard", "custom"}
