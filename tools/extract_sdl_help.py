"""Read the supplied WinHelp 3.1 topics, bitmap references and internal links."""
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
    return text.decode("cp1252", "replace")


def destinations(data):
    # CONTEXT leaf keys are hashes, values are logical topic addresses.
    # TTLBTREE enumerates those addresses in topic order, including unnamed popups.
    context = stream(data, b"|CONTEXT")
    titles = stream(data, b"|TTLBTREE")
    block = struct.unpack_from("<H", titles, 4)[0]
    addresses = {}
    leaf = 0
    while leaf != 0xffff:
        start = 38 + leaf * block
        count, _, leaf = struct.unpack_from("<HHH", titles, start + 2)
        cursor = start + 8
        for _ in range(count):
            address = struct.unpack_from("<I", titles, cursor)[0]
            if address in addresses:
                raise ValueError("Duplicate help topic address")
            addresses[address] = len(addresses)
            cursor = titles.index(0, cursor + 4) + 1
    # The supplied context index fits in one leaf.
    count = struct.unpack_from("<H", context, 40)[0]
    return {key: addresses[addr] for key, addr in
            struct.iter_unpack("<II", context[46:46 + 8 * count])}


def commands(header, count):
    # One formatting command per NUL in a display record. Skip the variable
    # paragraph descriptor by matching the complete command suffix.
    sizes = {0x80: 3, 0x82: 1, 0x83: 1, 0x89: 1, 0xe2: 5, 0xe3: 5, 0xff: 1}
    for start in range(6, len(header)):
        pos = start
        result = []
        while pos < len(header):
            op = header[pos]
            if op == 0x86:
                end = header.index(0, pos + 10) + 1
            elif op in sizes:
                end = pos + sizes[op]
            else:
                break
            result.append(header[pos:end])
            pos = end
        if pos == len(header) and len(result) == count and result[-1][0] == 0xff:
            return result
    raise ValueError("Unsupported WinHelp display commands")


def display(header, text, links, pictures):
    # Store control markers inline. Preserve original whitespace across font
    # changes so words either side of a link remain searchable.
    parts = text.split("\0")
    output = []
    for part, command in zip(parts, commands(header, len(parts) - 1)):
        output.append(part)
        op = command[0]
        if op in (0xe2, 0xe3):
            target = links[struct.unpack_from("<I", command, 1)[0]]
            output.append(("\x02" if op == 0xe2 else "\x03") + str(target) + ";")
        elif op == 0x89:
            output.append("\x04")
        elif op == 0x86:
            name = command[10:-1].split(b", ")[-1]
            if not re.fullmatch(rb"help\d{4}\.bmp", name):
                raise ValueError("Unsupported help illustration")
            index = pictures.setdefault(bytes(name), len(pictures))
            output.append("\x01" + str(index) + ";")
        elif op == 0x82:
            output.append("\n")
        elif op == 0x83:
            output.append("    ")
    return "".join(output).strip(" \r\n")


def topics(data, pictures):
    links = destinations(data)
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
            line = line.rstrip("\0")
        else:
            line = display(record[21:header], line, links, pictures)
        if line and (not pages[-1] or line != pages[-1][0]):
            pages[-1].append(line)
    if any(not page for page in pages[:-1]):
        raise ValueError("Empty topic would invalidate help links")
    pages = [page for page in pages if page]
    for page in pages:
        for line in page:
            targets = re.findall(r"[\x02\x03](\d+);", line)
            if len(targets) != line.count("\x04") or any(int(i) >= len(pages) for i in targets):
                raise ValueError("Invalid help link in " + page[0])
    return pages


def generate_help(source, out):
    pictures = {}
    data = source.read_bytes() if source.exists() else None
    pages = topics(data, pictures) if data else []
    with (out / "HelpTopics.h").open("w", encoding="utf-8") as f, \
            (out / "HelpImages.bin").open("wb") as images:
        print("#pragma once\nnamespace sc2k::sdl {", file=f)
        print("struct Illustration { int offset, size; };", file=f)
        print("inline constexpr Illustration illustrations[] = {", file=f)
        for name in pictures:
            bmp = stream(data, name)
            if not bmp.startswith(b"BM"):
                raise ValueError("Invalid WinHelp bitmap")
            print("{", images.tell(), ",", len(bmp), "},", file=f)
            images.write(bmp)
        print("{0,0}};", file=f)
        print("struct Topic { const char *title, *body, *search; };", file=f)
        print("inline constexpr Topic manual[] = {", file=f)
        for title, *lines in pages or [["Contents", "Cannot open SC2USA.HLP."]]:
            body = "\n\n".join(lines)
            plain = re.sub(r"[\x01-\x03]\d+;|\x04", "", body)
            encoded = json.dumps(body)
            for i in range(1, 5):
                encoded = encoded.replace(r"\u000" + str(i), "\\00" + str(i))
            print("{", json.dumps(title), ",", encoded, ",", json.dumps(plain), "},", file=f)
        print("};\n}", file=f)
