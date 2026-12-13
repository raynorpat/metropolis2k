"""Read the phrase-compressed WinHelp 3.1 topic text in the supplied SC2USA.HLP."""
import json
import re
import struct


def stream(data, name):
    # This edition contains older directory pages before the active directory.
    directory = struct.unpack_from("<I", data, 4)[0]
    record = data.index(name + b"\0", directory)
    offset = struct.unpack_from("<I", data, record + len(name) + 1)[0]
    length = struct.unpack_from("<I", data, offset + 4)[0]
    return data[offset + 9:offset + 9 + length]


def expand(data):
    """LZ block with groups of eight literals or overlapping back references."""
    out = bytearray()
    i = 0
    while i < len(data):
        flags = data[i]
        i += 1
        for bit in range(8):
            if i >= len(data):
                break
            if flags & (1 << bit):
                pair = struct.unpack_from("<H", data, i)[0]
                i += 2
                for _ in range((pair >> 12) + 3):
                    out.append(out[-1 - (pair & 4095)])
            else:
                out.append(data[i])
                i += 1
    return out


def phrases(data):
    count, _, length = struct.unpack_from("<HHI", data)
    offsets = struct.unpack_from(f"<{count + 1}H", data, 8)
    text = expand(data[8 + offsets[0]:])
    if len(text) != length:
        raise ValueError("Invalid help phrase table")
    return [text[a - offsets[0]:b - offsets[0]] for a, b in zip(offsets, offsets[1:])]


def decode(text, words, length):
    if length > len(text):
        out = bytearray()
        it = iter(text)
        for c in it:
            if 0 < c < 16:
                token = (c - 1) * 256 + next(it)
                out.extend(words[token // 2])
                if token & 1:
                    out.append(32)
            else:
                out.append(c)
        text = out
    line = text.decode("cp1252", "replace").replace("\0", " ").strip()
    return re.sub(r" +([.,?!])", r"\1", re.sub(r" {2,4}(?! )", " ", line))


def topics(data):
    words = phrases(stream(data, b"|Phrases"))
    topic = stream(data, b"|TOPIC")
    # Each compressed 4 KiB block occupies 16 KiB of virtual topic space.
    blocks = [expand(topic[i + 12:i + 4096]) for i in range(0, len(topic), 4096)]
    pos = 12
    pages = []
    while pos != -1:
        block, index = divmod(pos, 16384)
        record = blocks[block][index - 12:]
        size, length, _, link, header, kind = struct.unpack_from("<iiiiib", record)
        if (link != -1 and link <= pos) or not 21 <= header <= size:
            raise ValueError("Invalid help topic link")
        pos = link
        if len(record) < size:
            record += blocks[block + 1]
        line = decode(record[header:size], words, length)
        if kind == 2:
            pages.append([])
        if line and (not pages[-1] or line != pages[-1][0]):
            pages[-1].append(line)
    return [page for page in pages if page]


def generate_help(source, out):
    pages = topics(source.read_bytes()) if source.exists() else []
    with (out / "HelpTopics.h").open("w", encoding="utf-8") as f:
        print("#pragma once\nnamespace sc2k::sdl {", file=f)
        print("struct Topic { const char *title, *body; };", file=f)
        print("inline constexpr Topic manual[] = {", file=f)
        for title, *lines in pages or [["Contents", "Cannot open SC2USA.HLP."]]:
            body = "\n\n".join(lines)
            print("{", json.dumps(title), ",", json.dumps(body), "},", file=f)
        print("};\n}", file=f)
