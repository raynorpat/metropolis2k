from pathlib import Path

import pytest

import cityfile
import rsrc_survey

ROOT = Path(__file__).resolve().parents[1]
DEMO_CITY = ROOT / "work/dos/DEMOCITY.SC2"

EXPECTED_CITY_OUTPUT = """FORM 67436 bytes, SCDH, 20 chunks
id\toffset\tstored_size\tuncompressed\tstored
MISC\t0xc\t2935\t4800\trle
ALTM\t0xb8b\t32768\t32768\traw
XTER\t0x8b93\t8854\t16384\trle
XBLD\t0xae31\t5166\t16384\trle
XZON\t0xc267\t1297\t16384\trle
XUND\t0xc780\t1062\t16384\trle
XTXT\t0xcbae\t363\t16384\trle
XLAB\t0xcd21\t5990\t6400\trle
XMIC\t0xe48f\t1143\t1200\trle
XTHG\t0xe90e\t428\t480\trle
XBIT\t0xeac2\t2249\t16384\trle
XTRF\t0xf393\t399\t4096\trle
XPLT\t0xf52a\t610\t4096\trle
XVAL\t0xf794\t517\t4096\trle
XCRM\t0xf9a1\t215\t4096\trle
XPLC\t0xfa80\t158\t1024\trle
XFIR\t0xfb26\t136\t1024\trle
XPOP\t0xfbb6\t155\t1024\trle
XROG\t0xfc59\t154\t1024\trle
XGRP\t0xfcfb\t2665\t3328\trle
XGRP at 0xfcfb
"""
CHUNK_IDS = ["MISC", "ALTM", "XTER", "XBLD", "XZON", "XUND", "XTXT",
             "XLAB", "XMIC", "XTHG", "XBIT", "XTRF", "XPLT", "XVAL",
             "XCRM", "XPLC", "XFIR", "XPOP", "XROG", "XGRP"]


def require_demo_city() -> None:
    if not DEMO_CITY.is_file():
        pytest.skip(f"{DEMO_CITY} is not extracted")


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


def form(body: bytes) -> bytes:
    return b"FORM" + (len(body) + 4).to_bytes(4, "big") + b"SCDH" + body


def test_rle_decode_literals_repeats_and_zero_rejection():
    assert cityfile.rle_decode(b"\x03abc") == b"abc"
    assert cityfile.rle_decode(b"\x81A") == b"AA"
    assert cityfile.rle_decode(b"\x01A\x82B") == b"ABBB"
    with pytest.raises(SystemExit):
        cityfile.rle_decode(b"\x00")


def test_rle_decode_rejects_truncated_literal_and_repeat():
    with pytest.raises(SystemExit, match="truncated RLE literal"):
        cityfile.rle_decode(b"\x05AB")
    with pytest.raises(SystemExit, match="truncated RLE repeat"):
        cityfile.rle_decode(b"\xff")


def test_parse_city_reads_form_scdh_and_validates_lengths(tmp_path):
    body = (chunk("MISC", b"\x00" * 4800)
            + chunk("ALTM", b"\x00" * 32768, raw=True)
            + chunk("XGRP", b"\x00" * 3328))
    path = tmp_path / "DEMOCITY.SC2"
    path.write_bytes(form(body))
    total, chunks = cityfile.parse_city(path)
    assert total == path.stat().st_size
    assert [item["id"] for item in chunks] == ["MISC", "ALTM", "XGRP"]
    assert chunks[0]["offset"] == 0xC
    assert chunks[0]["uncompressed"] == 4800
    assert chunks[1]["stored"] == "raw"
    assert chunks[2]["uncompressed"] == 3328


def test_parse_city_rejects_truncated_input(tmp_path):
    path = tmp_path / "bad.sc2"
    path.write_bytes(b"FORM" + (8).to_bytes(4, "big") + b"SCDH")
    with pytest.raises(SystemExit, match="does not match"):
        cityfile.parse_city(path)

    path.write_bytes(form(b"MISC"))
    with pytest.raises(SystemExit, match="truncated chunk header"):
        cityfile.parse_city(path)

    path.write_bytes(form(b"MISC" + (10).to_bytes(4, "big") + b"\x00\x00"))
    with pytest.raises(SystemExit, match="runs past EOF"):
        cityfile.parse_city(path)

    path.write_bytes(form(chunk("XTXT", b"\x05A", raw=True)))
    with pytest.raises(SystemExit, match="truncated RLE literal"):
        cityfile.parse_city(path)

    path.write_bytes(form(chunk("XTXT", b"\xff", raw=True)))
    with pytest.raises(SystemExit, match="truncated RLE repeat"):
        cityfile.parse_city(path)


def test_demo_city_has_20_chunks_with_spec_lengths():
    require_demo_city()
    total, chunks = cityfile.parse_city(DEMO_CITY)
    assert total == 67_436
    assert [item["id"] for item in chunks] == CHUNK_IDS
    assert chunks[0]["offset"] == 0xC
    assert next(item for item in chunks if item["id"] == "XGRP")["offset"] == 0xFCFB
    for item in chunks:
        assert item["uncompressed"] == cityfile.CITY_CHUNK_LENGTHS[item["id"]]


def test_rsrc_survey_city_output_is_unchanged(capsys):
    require_demo_city()
    assert rsrc_survey.main(["city", str(DEMO_CITY)]) == 0
    assert capsys.readouterr().out == EXPECTED_CITY_OUTPUT

    assert cityfile.main([str(DEMO_CITY)]) == 0
    assert capsys.readouterr().out == EXPECTED_CITY_OUTPUT
