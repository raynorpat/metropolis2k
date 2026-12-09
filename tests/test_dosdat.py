import struct

import dosdat


def records(order):
    return (struct.pack(order + "12sI", b"TEXT_USA   ", 0x40)
            + struct.pack(order + "12sI", b"LARGE      ", 0x200) + b"\x00" * 16)


def test_index_reads_names_and_offsets():
    assert dosdat.index(records("<"), "<") == [("TEXT_USA", 0x40), ("LARGE", 0x200)]


def test_pick_uses_rising_offsets_to_choose_byte_order():
    assert dosdat.pick(records("<")) == "<"
    assert dosdat.pick(records(">")) == ">"
