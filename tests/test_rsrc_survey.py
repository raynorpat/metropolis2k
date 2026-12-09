import pytest

import rsrc_survey


def literal_rle(data: bytes) -> bytes:
    """Encode data as SC2 literal runs only (1..127 bytes each)."""
    out = bytearray()
    for position in range(0, len(data), 127):
        part = data[position:position + 127]
        out.append(len(part))
        out += part
    return bytes(out)


def chunk(chunk_id: str, payload: bytes, *, raw: bool = False) -> bytes:
    body = payload if raw else literal_rle(payload)
    return chunk_id.encode("latin-1") + len(body).to_bytes(4, "big") + body


def test_sample_ids_keeps_all_short_lists_and_ends_of_long_ones():
    assert rsrc_survey.sample_ids([0, 1, 2]) == "0,1,2"
    ids = list(range(20))
    assert rsrc_survey.sample_ids(ids) == "0,1,2,3,4,5,6,7,12,13,14,15,16,17,18,19"


def test_render_is_lf_terminated_with_a_header():
    rows = [{
        "type": "SPRT", "count": 1, "total_size": 4, "min_id": 128,
        "max_id": 128, "sample_ids": "128", "largest_id": 128,
        "largest_size": 4, "first_bytes": "01 02 03 04", "classification": "custom",
    }]
    text = rsrc_survey.render(rows)
    assert text.startswith("type\tcount\ttotal_size\t")
    assert text.endswith("\n")
    assert "\r" not in text
    assert text.splitlines()[1].endswith("\tcustom")


def test_rle_decode_literals_repeats_and_zero_rejection():
    assert rsrc_survey.rle_decode(b"\x03abc") == b"abc"
    assert rsrc_survey.rle_decode(b"\x81A") == b"AA"
    assert rsrc_survey.rle_decode(b"\x01A\x82B") == b"ABBB"
    with pytest.raises(SystemExit):
        rsrc_survey.rle_decode(b"\x00")


def test_parse_city_reads_form_scdh_and_validates_lengths(tmp_path):
    body = (chunk("MISC", b"\x00" * 4800)
            + chunk("ALTM", b"\x00" * 32768, raw=True)
            + chunk("XGRP", b"\x00" * 3328))
    data = b"FORM" + (len(body) + 4).to_bytes(4, "big") + b"SCDH" + body
    path = tmp_path / "DEMOCITY.SC2"
    path.write_bytes(data)
    total, chunks = rsrc_survey.parse_city(path)
    assert total == len(data)
    assert [item["id"] for item in chunks] == ["MISC", "ALTM", "XGRP"]
    assert chunks[0]["offset"] == 0xC
    assert chunks[0]["uncompressed"] == 4800
    assert chunks[1]["stored"] == "raw"
    assert chunks[2]["uncompressed"] == 3328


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
