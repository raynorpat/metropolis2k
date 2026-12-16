#!/usr/bin/env python3
"""Extract the Win32 ``.rsrc`` tree of ``simdemo.exe`` into a compilable ``.rc``.

The Windows 95 SimCity 2000 demo ships its menus, dialogs, string tables,
accelerators, icons, cursors, bitmaps, version block, and one 256-colour
custom resource (type 240) inside the PE resource section.  None of that
material may be committed to this repository, so this tool reads the
caller-supplied ``simdemo.exe`` and writes a self-contained resource script
plus the binary payloads into a build directory (normally
``build/generated_rsrc/``).

Only the Python standard library is used.  The Mini PE reader below
understands just enough of PE32 to walk the resource directory; it is kept
deliberately small so the tool also runs in test environments without
``pefile`` installed.

Usage::

    python tools/extract_win32_rsrc.py \
        --exe work/win95/simdemo.exe \
        --out-dir build/generated_rsrc

The generated ``simcity2000.rc`` preserves the original resource IDs and
languages.  Legacy ``DLGTEMPLATE`` resources are converted to ``DIALOGEX``;
menu, string-table, and accelerator templates are decoded properly.  Anything
that cannot be represented faithfully is left as close as possible and called
out in a ``// WARNING:`` comment in the generated script.
"""
from __future__ import annotations

import argparse
import hashlib
import re
import struct
import sys
from dataclasses import dataclass, field
from pathlib import Path
from typing import Callable, Iterator, Sequence

# ---------------------------------------------------------------------------
# PE / resource directory reader
# ---------------------------------------------------------------------------

RT_CURSOR = 1
RT_BITMAP = 2
RT_ICON = 3
RT_MENU = 4
RT_DIALOG = 5
RT_STRING = 6
RT_ACCELERATOR = 9
RT_GROUP_CURSOR = 12
RT_GROUP_ICON = 14
RT_VERSION = 16

RT_NAMES = {
    RT_CURSOR: "RT_CURSOR",
    RT_BITMAP: "RT_BITMAP",
    RT_ICON: "RT_ICON",
    RT_MENU: "RT_MENU",
    RT_DIALOG: "RT_DIALOG",
    RT_STRING: "RT_STRING",
    RT_ACCELERATOR: "RT_ACCELERATOR",
    RT_GROUP_CURSOR: "RT_GROUP_CURSOR",
    RT_GROUP_ICON: "RT_GROUP_ICON",
    RT_VERSION: "RT_VERSION",
}

# Standard control-class ordinals used by DLGITEMTEMPLATE.
SYSTEM_CLASSES = {
    0x80: "BUTTON",
    0x81: "EDIT",
    0x82: "STATIC",
    0x83: "LISTBOX",
    0x84: "SCROLLBAR",
    0x85: "COMBOBOX",
}


class RscError(Exception):
    """Raised when the input is not a supported PE/resource image."""


def _u16(data: bytes, offset: int) -> int:
    return struct.unpack_from("<H", data, offset)[0]


def _u32(data: bytes, offset: int) -> int:
    return struct.unpack_from("<I", data, offset)[0]


@dataclass(frozen=True)
class Section:
    name: str
    virtual_address: int
    virtual_size: int
    raw_size: int
    raw_pointer: int

    @property
    def span(self) -> int:
        return max(self.virtual_size, self.raw_size)


@dataclass(frozen=True)
class Resource:
    rtype: int | str
    name: int | str
    language: int
    data: bytes

    @property
    def type_label(self) -> str:
        if isinstance(self.rtype, int):
            return RT_NAMES.get(self.rtype, str(self.rtype))
        return self.rtype


class PEImage:
    """Minimal PE32 reader that can walk the resource directory."""

    def __init__(self, data: bytes):
        self.data = data
        if len(data) < 0x40 or data[:2] != b"MZ":
            raise RscError("not a DOS/PE image (missing MZ header)")
        pe_offset = _u32(data, 0x3C)
        if pe_offset + 24 > len(data) or data[pe_offset:pe_offset + 4] != b"PE\0\0":
            raise RscError("not a PE image (missing PE signature)")
        coff = pe_offset + 4
        self.machine = _u16(data, coff)
        section_count = _u16(data, coff + 2)
        optional_size = _u16(data, coff + 16)
        if self.machine != 0x014C:
            raise RscError(f"expected i386 PE32, machine=0x{self.machine:04X}")
        optional = coff + 20
        if optional + optional_size > len(data):
            raise RscError("truncated optional header")
        magic = _u16(data, optional)
        if magic != 0x010B:
            raise RscError(f"expected PE32 optional header, magic=0x{magic:04X}")
        # DataDirectory[2] (resource table) begins 96 bytes into PE32 optional
        # headers (16-bit magic + 90 bytes of standard/Windows fields).
        resource_rva = _u32(data, optional + 96 +
                           (2 * 8))
        resource_size = _u32(data, optional + 96 + (2 * 8) + 4)
        self.resource_rva = resource_rva
        self.resource_size = resource_size
        if not resource_rva or not resource_size:
            raise RscError("image has no resource directory")

        section_table = optional + optional_size
        self.sections: list[Section] = []
        for index in range(section_count):
            base = section_table + index * 40
            if base + 40 > len(data):
                raise RscError("truncated section table")
            name = data[base:base + 8].rstrip(b"\0").decode("ascii", "replace")
            self.sections.append(Section(
                name=name,
                virtual_address=_u32(data, base + 12),
                virtual_size=_u32(data, base + 8),
                raw_size=_u32(data, base + 16),
                raw_pointer=_u32(data, base + 20),
            ))
        if not any(s.virtual_address <= resource_rva < s.virtual_address + s.span
                   for s in self.sections):
            raise RscError(f"resource RVA 0x{resource_rva:X} is outside all sections")

    def rva_to_offset(self, rva: int) -> int:
        for section in self.sections:
            if section.virtual_address <= rva < section.virtual_address + section.span:
                delta = rva - section.virtual_address
                if delta >= section.raw_size:
                    raise RscError(f"RVA 0x{rva:X} has no file backing")
                return section.raw_pointer + delta
        raise RscError(f"RVA 0x{rva:X} is outside all sections")

    def read_rva(self, rva: int, size: int) -> bytes:
        offset = self.rva_to_offset(rva)
        if offset + size > len(self.data):
            raise RscError(f"RVA 0x{rva:X} size {size} runs past end of file")
        return self.data[offset:offset + size]

    def _directory_name(self, base: int, offset: int) -> int | str:
        """Decode a resource-directory Name field into an integer or string."""
        value = _u32(self.data, offset)
        if not (value & 0x80000000):
            return value
        string_offset = base + (value & 0x7FFFFFFF)
        length = _u16(self.data, string_offset)
        start = string_offset + 2
        end = start + length * 2
        if end > len(self.data):
            raise RscError("truncated resource name string")
        return self.data[start:end].decode("utf-16-le", "replace")

    def _walk_directory(self, base: int, offset: int, depth: int,
                        prefix: list[int | str]
                        ) -> Iterator[tuple[list[int | str], int, int]]:
        if depth > 2:
            raise RscError("resource directory nesting is deeper than three levels")
        directory = base + offset
        if directory + 16 > len(self.data):
            raise RscError("truncated resource directory")
        named = _u16(self.data, directory + 12)
        ids = _u16(self.data, directory + 14)
        total = named + ids
        for index in range(total):
            entry = directory + 16 + index * 8
            if entry + 8 > len(self.data):
                raise RscError("truncated resource directory entry")
            name = self._directory_name(base, entry)
            child = _u32(self.data, entry + 4)
            children = prefix + [name]
            if child & 0x80000000:
                yield from self._walk_directory(base, child & 0x7FFFFFFF,
                                                depth + 1, children)
            else:
                data_entry = base + child
                if data_entry + 16 > len(self.data):
                    raise RscError("truncated resource data entry")
                data_rva = _u32(self.data, data_entry)
                size = _u32(self.data, data_entry + 4)
                yield children, data_rva, size

    def resources(self) -> list[Resource]:
        base = self.rva_to_offset(self.resource_rva)
        resources: list[Resource] = []
        for names, data_rva, size in self._walk_directory(base, 0, 0, []):
            if len(names) != 3:
                raise RscError(f"unexpected resource path depth: {names!r}")
            rtype, name, language = names
            if not isinstance(language, int):
                raise RscError(f"resource language {language!r} is not numeric")
            # The third directory level is the language ID.  IMAGE_RESOURCE_
            # DATA_ENTRY.CodePage is unrelated (the demo stores 0 there).
            resources.append(Resource(
                rtype=rtype,
                name=name,
                language=language,
                data=self.read_rva(data_rva, size),
            ))
        return resources


# ---------------------------------------------------------------------------
# Text encoding for RC source
# ---------------------------------------------------------------------------


def rc_quote(text: str, warn: Callable[[str], None]) -> str:
    """Return *text* as an RC string literal.

    RC strings are code-page based and ``\\x`` consumes at most two hex
    digits, so characters above U+00FF cannot be represented without a
    Unicode source file.  Every resource text in this demo is ASCII; if that
    ever changes the character is replaced by ``?`` and a warning is recorded.
    """
    out = ['"']
    for char in text:
        code = ord(char)
        if char == '"':
            out.append('""')
        elif char == "\\":
            out.append("\\\\")
        elif char == "\t":
            out.append("\\t")
        elif char == "\n":
            out.append("\\n")
        elif char == "\r":
            out.append("\\r")
        elif 0x20 <= code < 0x7F:
            out.append(char)
        elif code < 0x100:
            out.append(f"\\x{code:02X}")
        else:
            warn(f"text contains U+{code:04X}, which RC cannot encode; wrote '?'")
            out.append("?")
    out.append('"')
    return "".join(out)


def _sort_part(value: int | str) -> tuple[int, int | str]:
    return (0, value) if isinstance(value, int) else (1, value)


def resource_id(value: int | str) -> str:
    """Format a resource name for the left-hand side of an RC statement.

    rc.exe treats a quoted string there as a name *including* the quote
    characters; string names must be written as a bare identifier instead.
    """
    if isinstance(value, int):
        return str(value)
    if re.fullmatch(r"[A-Za-z_][A-Za-z0-9_]*", value):
        return value
    return rc_quote(value, lambda _message: None)


def safe_stem(value: int | str) -> str:
    if isinstance(value, int):
        return str(value)
    cleaned = "".join(ch if ch.isalnum() or ch in "._-" else "_" for ch in value)
    return cleaned.strip("_") or "unnamed"


# ---------------------------------------------------------------------------
# MENU templates
# ---------------------------------------------------------------------------


@dataclass
class MenuItem:
    flags: int
    item_id: int | None
    text: str
    children: list["MenuItem"] = field(default_factory=list)


def _read_utf16z(data: bytes, offset: int) -> tuple[str, int]:
    end = offset
    while end + 1 < len(data) and data[end:end + 2] != b"\0\0":
        end += 2
    if end + 1 >= len(data):
        raise RscError("unterminated UTF-16 string in menu template")
    return data[offset:end].decode("utf-16-le", "replace"), end + 2


def parse_menu(data: bytes) -> list[MenuItem]:
    """Parse a MENU resource template (MENUHEADER + MENUITEMTEMPLATE list)."""
    if len(data) < 4:
        raise RscError("menu template is shorter than MENUHEADER")
    version = _u16(data, 0)
    header_size = _u16(data, 2)
    if version != 0:
        raise RscError(f"unsupported MENU version {version}")
    position = 4 + header_size

    def parse_level(start: int, depth: int) -> tuple[list[MenuItem], int]:
        items: list[MenuItem] = []
        p = start
        while p + 2 <= len(data):
            flags = _u16(data, p)
            p += 2
            # A lone zero word at the tail is alignment padding.  A zero word
            # followed by an id and a string is a real empty menu item (the
            # demo uses these in place of some separators).
            if flags == 0 and p + 4 > len(data):
                break
            popup = bool(flags & 0x10)
            item_id: int | None = None
            if not popup:
                if p + 2 > len(data):
                    break
                item_id = _u16(data, p)
                p += 2
            text, p = _read_utf16z(data, p)
            item = MenuItem(flags=flags, item_id=item_id, text=text)
            if popup:
                item.children, p = parse_level(p, depth + 1)
            items.append(item)
            if flags & 0x80:  # MF_END: last item in this menu level
                return items, p
        if depth == 1 and not items:
            raise RscError("menu template has no items")
        return items, p

    items, _end = parse_level(position, 0)
    if not items:
        raise RscError("menu template has no items")
    return items


_MENU_ITEM_FLAGS = (
    (0x0001, "GRAYED"),
    (0x0002, "INACTIVE"),
    (0x0008, "CHECKED"),
    (0x0020, "MENUBARBREAK"),
    (0x0040, "MENUBREAK"),
    (0x4000, "HELP"),
)
_MENU_ITEM_KNOWN = 0x0001 | 0x0002 | 0x0004 | 0x0008 | 0x0010 | 0x0020 | \
                   0x0040 | 0x0080 | 0x0100 | 0x0800 | 0x4000
_MENU_POPUP_KNOWN = 0x0001 | 0x0002 | 0x0004 | 0x0008 | 0x0010 | 0x0020 | \
                    0x0040 | 0x0080 | 0x0100 | 0x4000


def _menu_options(flags: int, popup: bool,
                  warn: Callable[[str], None]) -> list[str]:
    options = [name for bit, name in _MENU_ITEM_FLAGS if flags & bit]
    known = _MENU_POPUP_KNOWN if popup else _MENU_ITEM_KNOWN
    if flags & 0x0004:
        warn("MF_BITMAP menu item cannot be represented as text; "
             "emitted the raw identifier as a string")
    if flags & 0x0100:
        warn("MF_OWNERDRAW menu item cannot be represented; emitted a normal item")
    unknown = flags & ~known
    if unknown:
        warn(f"menu flags 0x{unknown:04X} have no RC equivalent and were dropped")
    return options


def render_menu(name: int | str, items: Sequence[MenuItem],
                warn: Callable[[str], None]) -> str:
    lines: list[str] = []

    def emit(item_list: Sequence[MenuItem], depth: int) -> None:
        indent = "    " * depth
        for item in item_list:
            if item.flags & 0x0010:
                options = _menu_options(item.flags, True, warn)
                suffix = (", " + ", ".join(options)) if options else ""
                lines.append(f"{indent}POPUP {rc_quote(item.text, warn)}{suffix}")
                lines.append(f"{indent}BEGIN")
                emit(item.children, depth + 1)
                lines.append(f"{indent}END")
            elif item.flags & 0x0800:
                lines.append(f"{indent}MENUITEM SEPARATOR")
            else:
                options = _menu_options(item.flags, False, warn)
                suffix = (", " + ", ".join(options)) if options else ""
                item_id = 0 if item.item_id is None else item.item_id
                lines.append(
                    f"{indent}MENUITEM {rc_quote(item.text, warn)}, "
                    f"{item_id}{suffix}")

    emit(items, 1)
    return "\n".join([f"{resource_id(name)} MENU", "BEGIN", *lines, "END",
                      "", ])


# ---------------------------------------------------------------------------
# DIALOG templates (legacy DLGTEMPLATE -> DIALOGEX)
# ---------------------------------------------------------------------------


@dataclass
class DialogItem:
    style: int
    exstyle: int
    x: int
    y: int
    cx: int
    cy: int
    item_id: int
    class_kind: str
    class_value: int | str | None
    text_kind: str
    text_value: int | str | None
    extra: bytes = b""


@dataclass
class Dialog:
    extended: bool
    style: int
    exstyle: int
    x: int
    y: int
    cx: int
    cy: int
    menu_kind: str
    menu_value: int | str | None
    class_kind: str
    class_value: int | str | None
    title: str
    font: tuple[int, int, int, int, str] | None
    items: list[DialogItem]
    help_id: int = 0


def _align4(value: int) -> int:
    return (value + 3) & ~3


def _read_var_field(data: bytes, offset: int) -> tuple[str, int | str | None, int]:
    if offset + 2 > len(data):
        raise RscError("truncated variable dialog field")
    first = _u16(data, offset)
    if first == 0:
        return "empty", None, offset + 2
    if first == 0xFFFF:
        if offset + 4 > len(data):
            raise RscError("truncated ordinal dialog field")
        return "ordinal", _u16(data, offset + 2), offset + 4
    text, end = _read_utf16z(data, offset)
    return "string", text, end


def parse_dialog(data: bytes) -> Dialog:
    """Parse either a legacy DLGTEMPLATE or a DIALOGEX template."""
    extended = len(data) >= 4 and _u16(data, 0) == 1 and _u16(data, 2) == 0xFFFF
    if extended:
        if len(data) < 26:
            raise RscError("truncated DIALOGEX header")
        help_id = _u32(data, 4)
        exstyle = _u32(data, 8)
        style = _u32(data, 12)
        count = _u16(data, 16)
        x, y, cx, cy = struct.unpack_from("<hhhh", data, 18)
        position = 26
    else:
        if len(data) < 18:
            raise RscError("truncated DLGTEMPLATE header")
        help_id = 0
        style = _u32(data, 0)
        exstyle = _u32(data, 4)
        count = _u16(data, 8)
        x, y, cx, cy = struct.unpack_from("<hhhh", data, 10)
        position = 18

    menu_kind, menu_value, position = _read_var_field(data, position)
    class_kind, class_value, position = _read_var_field(data, position)
    _title_kind, title_value, position = _read_var_field(data, position)
    title = title_value if isinstance(title_value, str) else ""

    font = None
    if style & 0x40:  # DS_SETFONT
        if extended:
            if position + 6 > len(data):
                raise RscError("truncated DIALOGEX font header")
            point_size = _u16(data, position)
            weight = _u16(data, position + 2)
            italic = data[position + 4]
            charset = data[position + 5]
            position += 6
        else:
            if position + 2 > len(data):
                raise RscError("truncated DLGTEMPLATE font header")
            point_size = _u16(data, position)
            # Legacy DLGTEMPLATE has no weight field; the system default is
            # FW_NORMAL (400).  Spell it out in DIALOGEX rather than 0.
            weight, italic, charset = 400, 0, 0
            position += 2
        face, position = _read_utf16z(data, position)
        font = (point_size, weight, italic, charset, face)

    position = _align4(position)
    items: list[DialogItem] = []
    for _index in range(count):
        if extended:
            if position + 24 > len(data):
                raise RscError("truncated DIALOGEX item")
            item_exstyle = _u32(data, position + 4)
            item_style = _u32(data, position + 8)
            item_x, item_y, item_cx, item_cy = struct.unpack_from(
                "<hhhh", data, position + 12)
            item_id = _u32(data, position + 20)
            position += 24
        else:
            if position + 18 > len(data):
                raise RscError("truncated DLGTEMPLATE item")
            item_style = _u32(data, position)
            item_exstyle = _u32(data, position + 4)
            item_x, item_y, item_cx, item_cy = struct.unpack_from(
                "<hhhh", data, position + 8)
            item_id = _u16(data, position + 16)
            position += 18
        item_class_kind, item_class, position = _read_var_field(data, position)
        item_text_kind, item_text, position = _read_var_field(data, position)
        if position + 2 > len(data):
            raise RscError("truncated dialog item extra-count")
        extra_count = _u16(data, position)
        position += 2
        if position + extra_count > len(data):
            raise RscError("truncated dialog item extra data")
        extra = data[position:position + extra_count]
        position = _align4(position + extra_count)
        if not extended and item_id == 0xFFFF:
            # Legacy WORD 0xFFFF is the signed IDC_STATIC (-1).  Keeping it
            # as 0xFFFF in a DIALOGEX (DWORD IDs) would change the value and
            # makes rc.exe warn about every duplicate static label.
            item_id = -1
        items.append(DialogItem(
            style=item_style, exstyle=item_exstyle,
            x=item_x, y=item_y, cx=item_cx, cy=item_cy,
            item_id=item_id, class_kind=item_class_kind, class_value=item_class,
            text_kind=item_text_kind, text_value=item_text, extra=extra))

    return Dialog(extended=extended, style=style, exstyle=exstyle,
                  x=x, y=y, cx=cx, cy=cy,
                  menu_kind=menu_kind, menu_value=menu_value,
                  class_kind=class_kind, class_value=class_value,
                  title=title, font=font, items=items, help_id=help_id)


def _control_class(item: DialogItem, warn: Callable[[str], None]) -> str:
    if item.class_kind == "empty":
        return '"STATIC"'
    if item.class_kind == "ordinal":
        ordinal = int(item.class_value)
        if ordinal in SYSTEM_CLASSES:
            return f'"{SYSTEM_CLASSES[ordinal]}"'
        warn(f"control 0x{item.item_id:X} uses unknown class ordinal "
             f"0x{ordinal:04X}; emitted as a numeric class")
        return str(ordinal)
    return rc_quote(str(item.class_value), warn)


def _dialog_text(item: DialogItem, warn: Callable[[str], None]) -> str:
    if item.text_kind == "ordinal":
        return str(item.text_value)
    if item.text_kind == "empty":
        return '""'
    return rc_quote(str(item.text_value), warn)


def render_dialog(name: int | str, dialog: Dialog,
                  warn: Callable[[str], None]) -> str:
    header = [
        f"{resource_id(name)} DIALOGEX {dialog.x}, {dialog.y}, "
        f"{dialog.cx}, {dialog.cy}",
        f"STYLE 0x{dialog.style:08X}",
        f"EXSTYLE 0x{dialog.exstyle:08X}",
    ]
    if dialog.menu_kind == "ordinal":
        header.append(f"MENU {dialog.menu_value}")
    elif dialog.menu_kind == "string":
        header.append(f"MENU {rc_quote(str(dialog.menu_value), warn)}")
    if dialog.class_kind == "ordinal":
        header.append(f"CLASS {dialog.class_value}")
    elif dialog.class_kind == "string":
        header.append(f"CLASS {rc_quote(str(dialog.class_value), warn)}")
    if dialog.title:
        header.append(f"CAPTION {rc_quote(dialog.title, warn)}")
    if dialog.font:
        point_size, weight, italic, charset, face = dialog.font
        # Always spell out weight/italic/charset.  A bare legacy FONT makes
        # rc.exe default the charset to DEFAULT_CHARSET (1), while the legacy
        # template implies ANSI_CHARSET (0).
        header.append(f"FONT {point_size}, {rc_quote(face, warn)}, "
                      f"{weight}, {italic}, {charset}")
    header.append("BEGIN")

    body: list[str] = []
    for item in dialog.items:
        cls = _control_class(item, warn)
        text = _dialog_text(item, warn)
        # rc.exe unconditionally adds WS_VISIBLE to dialog controls unless
        # the style expression clears it.  Original templates have controls
        # that start hidden; preserve them with `& ~WS_VISIBLE`.
        style_expr = f"0x{item.style:08X}"
        if not (item.style & 0x10000000):
            style_expr += " & ~0x10000000"
        line = (f"    CONTROL {text}, {item.item_id}, {cls}, "
                f"{style_expr}, {item.x}, {item.y}, "
                f"{item.cx}, {item.cy}")
        if item.exstyle:
            line += f", 0x{item.exstyle:08X}"
        if item.extra:
            warn(f"control 0x{item.item_id:X} has {len(item.extra)} bytes of "
                 "extra data with no RC equivalent")
        body.append(line)
    return "\n".join([*header, *body, "END", ""])


# ---------------------------------------------------------------------------
# STRINGTABLE / ACCELERATORS
# ---------------------------------------------------------------------------


def parse_string_table(data: bytes) -> list[tuple[int, str]]:
    """Return ``(index_within_block, text)`` for one RT_STRING block."""
    strings: list[tuple[int, str]] = []
    position = 0
    for index in range(16):
        if position + 2 > len(data):
            break
        length = _u16(data, position)
        position += 2
        if length == 0:
            strings.append((index, ""))
            continue
        end = position + length * 2
        if end > len(data):
            raise RscError("truncated string-table entry")
        strings.append((index, data[position:end].decode("utf-16-le", "replace")))
        position = end
    return strings


@dataclass(frozen=True)
class Accelerator:
    flags: int
    key: int
    command: int


def parse_accelerators(data: bytes) -> list[Accelerator]:
    if len(data) % 8:
        raise RscError("accelerator table length is not a multiple of 8")
    result = []
    for position in range(0, len(data), 8):
        flags, key, command, _padding = struct.unpack_from("<HHHH", data, position)
        result.append(Accelerator(flags=flags, key=key, command=command))
    return result


_VK_COMMENTS = {
    0x08: "VK_BACK", 0x09: "VK_TAB", 0x0D: "VK_RETURN", 0x1B: "VK_ESCAPE",
    0x20: "VK_SPACE", 0x21: "VK_PRIOR", 0x22: "VK_NEXT", 0x23: "VK_END",
    0x24: "VK_HOME", 0x25: "VK_LEFT", 0x26: "VK_UP", 0x27: "VK_RIGHT",
    0x28: "VK_DOWN", 0x2D: "VK_INSERT", 0x2E: "VK_DELETE",
}
for _index in range(1, 25):
    _VK_COMMENTS[0x6F + _index] = f"VK_F{_index}"


def _accel_key(key: int) -> str:
    """Emit an accelerator key numerically so RC cannot case-fold it.

    rc.exe turns a quoted ``"p"`` with VIRTKEY into virtual key 0x50.  The
    demo stores 0x70, which is VK_F1 (not lowercase 'p'), so the numeric form
    is the only faithful spelling.
    """
    return f"0x{key:02X}"


def _accel_comment(key: int, virtkey: bool) -> str | None:
    if virtkey and key in _VK_COMMENTS:
        return _VK_COMMENTS[key]
    if 0x20 <= key <= 0x7E:
        return repr(chr(key))
    return None


def render_accelerators(name: int | str, accelerators: Sequence[Accelerator],
                        warn: Callable[[str], None]) -> str:
    lines = [f"{resource_id(name)} ACCELERATORS", "BEGIN"]
    for accel in accelerators:
        virtkey = bool(accel.flags & 0x01)
        key_text = _accel_key(accel.key)
        modifiers = []
        if accel.flags & 0x04:
            modifiers.append("SHIFT")
        if accel.flags & 0x08:
            modifiers.append("CONTROL")
        if accel.flags & 0x10:
            modifiers.append("ALT")
        if virtkey:
            modifiers.insert(0, "VIRTKEY")
        if accel.flags & 0x02:
            modifiers.append("NOINVERT")
        suffix = (", " + ", ".join(modifiers)) if modifiers else ""
        line = f"    {key_text}, {accel.command}{suffix}"
        comment = _accel_comment(accel.key, virtkey)
        if comment:
            line += f"  // {comment}"
        lines.append(line)
    lines.extend(["END", ""])
    return "\n".join(lines)


# ---------------------------------------------------------------------------
# ICON / CURSOR group files
# ---------------------------------------------------------------------------


def _build_ico(entries: Sequence[tuple[bytes, int, int, int, int, int]],
               kind: int) -> bytes:
    """Build an ICO/CUR file.

    Each entry is ``(payload, width, height, color_count, planes_or_hotspot_x,
    bit_count_or_hotspot_y)``.
    """
    count = len(entries)
    out = bytearray(struct.pack("<HHH", 0, kind, count))
    offset = 6 + 16 * count
    for payload, width, height, color_count, a, b in entries:
        if kind == 2:
            planes, bit_count = 0, 0
            hotspot_x, hotspot_y = a, b
        else:
            planes, bit_count = a, b
            hotspot_x = hotspot_y = 0
        out += struct.pack("<BBBBHHII",
                           width & 0xFF, height & 0xFF, color_count & 0xFF, 0,
                           hotspot_x if kind == 2 else planes,
                           hotspot_y if kind == 2 else bit_count,
                           len(payload), offset)
        offset += len(payload)
    for payload, *_rest in entries:
        out += payload
    return bytes(out)


def render_group_icon(name: int | str, data: bytes,
                      by_key: dict[tuple[int | str, int | str], bytes],
                      warn: Callable[[str], None]) -> tuple[str, dict[str, bytes]]:
    if len(data) < 6:
        warn(f"group icon {name!r} is truncated")
        return "", {}
    reserved, kind, count = struct.unpack_from("<HHH", data, 0)
    if reserved != 0 or kind != 1:
        warn(f"group icon {name!r} has unexpected header {reserved}/{kind}")
    if len(data) < 6 + 14 * count:
        warn(f"group icon {name!r} is truncated")
        return "", {}
    entries = []
    for index in range(count):
        width, height, color_count, _reserved, planes, bit_count, size, icon_id = \
            struct.unpack_from("<BBBBHHIH", data, 6 + index * 14)
        payload = by_key.get((RT_ICON, icon_id))
        if payload is None:
            warn(f"group icon {name!r} references missing RT_ICON {icon_id}")
            continue
        if len(payload) != size:
            warn(f"group icon {name!r} ICON {icon_id} size {size} != "
                 f"actual {len(payload)}")
        entries.append((payload, width, height, color_count, planes, bit_count))
    if not entries:
        return "", {}
    filename = f"icon_{safe_stem(name)}.ico"
    return (f"{resource_id(name)} ICON {rc_quote(filename, warn)}\n",
            {filename: _build_ico(entries, 1)})


def render_group_cursor(name: int | str, data: bytes,
                        by_key: dict[tuple[int | str, int | str], bytes],
                        warn: Callable[[str], None]) -> tuple[str, dict[str, bytes]]:
    if len(data) < 6:
        warn(f"group cursor {name!r} is truncated")
        return "", {}
    reserved, kind, count = struct.unpack_from("<HHH", data, 0)
    if reserved != 0 or kind != 2:
        warn(f"group cursor {name!r} has unexpected header {reserved}/{kind}")
    if len(data) < 6 + 14 * count:
        warn(f"group cursor {name!r} is truncated")
        return "", {}
    entries = []
    for index in range(count):
        width, height, planes, bit_count, size, cursor_id = \
            struct.unpack_from("<HHHHIH", data, 6 + index * 14)
        payload = by_key.get((RT_CURSOR, cursor_id))
        if payload is None:
            warn(f"group cursor {name!r} references missing RT_CURSOR {cursor_id}")
            continue
        if len(payload) < 4:
            warn(f"RT_CURSOR {cursor_id} is too short for a hotspot")
            continue
        hotspot_x, hotspot_y = struct.unpack_from("<HH", payload, 0)
        image = payload[4:]
        if len(payload) != size:
            warn(f"group cursor {name!r} CURSOR {cursor_id} size {size} != "
                 f"resource size {len(payload)}")
        entries.append((image, width, height // 2, 0, hotspot_x, hotspot_y))
    if not entries:
        return "", {}
    filename = f"cursor_{safe_stem(name)}.cur"
    return (f"{resource_id(name)} CURSOR {rc_quote(filename, warn)}\n",
            {filename: _build_ico(entries, 2)})


# ---------------------------------------------------------------------------
# BITMAP payloads and raw resources
# ---------------------------------------------------------------------------


def bitmap_to_bmp_file(data: bytes, warn: Callable[[str], None]) -> bytes:
    """Convert an RT_BITMAP DIB into a .bmp file (14-byte file header)."""
    if len(data) < 12:
        raise RscError("bitmap is shorter than a BITMAPCOREHEADER")
    header_size = _u32(data, 0)
    if header_size < 12 or header_size > len(data):
        raise RscError(f"invalid bitmap header size {header_size}")
    if header_size == 12:
        bit_count = _u16(data, 10)
        colors = 1 << bit_count if bit_count <= 8 else 0
        palette_entry = 3
        compression = 0
    else:
        bit_count = _u16(data, 14)
        compression = _u32(data, 16)
        colors_used = _u32(data, 32)
        colors = colors_used if colors_used else (
            1 << bit_count if bit_count <= 8 else 0)
        palette_entry = 4
    mask_bytes = 0
    if compression == 3:  # BI_BITFIELDS
        mask_bytes = 12
    elif compression == 6:  # BI_ALPHABITFIELDS
        mask_bytes = 16
    offset = 14 + header_size + mask_bytes + colors * palette_entry
    if offset > 14 + len(data):
        warn("bitmap palette extends past the resource; wrote the file header anyway")
        offset = 14 + len(data)
    file_header = struct.pack("<2sIHHI", b"BM", 14 + len(data), 0, 0, offset)
    return file_header + data


# ---------------------------------------------------------------------------
# Extraction driver
# ---------------------------------------------------------------------------


@dataclass
class ExtractResult:
    rc_path: Path
    files: list[Path]
    counts: dict[str, int]
    warnings: list[str]


def _language_line(language: int) -> str:
    primary = language & 0x3FF
    sub = (language >> 10) & 0x3F
    return f"LANGUAGE {primary}, {sub}"


def extract(exe_path: Path, out_dir: Path) -> ExtractResult:
    data = exe_path.read_bytes()
    pe = PEImage(data)
    resources = pe.resources()
    out_dir.mkdir(parents=True, exist_ok=True)

    warnings: list[str] = []
    counts: dict[str, int] = {}
    files: dict[str, bytes] = {}
    by_key: dict[tuple[int | str, int | str], bytes] = {
        (resource.rtype, resource.name): resource.data for resource in resources
    }

    def warn(message: str) -> None:
        if message not in warnings:
            warnings.append(message)

    sections: dict[int, list[str]] = {}

    def add(language: int, text: str) -> None:
        sections.setdefault(language, []).append(text)

    for resource in sorted(resources, key=lambda r: (
            r.language, _sort_part(r.rtype), _sort_part(r.name))):
        rtype = resource.rtype
        label = resource.type_label
        counts[label] = counts.get(label, 0) + 1

        try:
            if rtype == RT_MENU:
                items = parse_menu(resource.data)
                add(resource.language, render_menu(resource.name, items, warn))

            elif rtype == RT_DIALOG:
                dialog = parse_dialog(resource.data)
                add(resource.language, render_dialog(resource.name, dialog, warn))

            elif rtype == RT_STRING:
                if not isinstance(resource.name, int) or resource.name < 1:
                    warn(f"RT_STRING block {resource.name!r} has no numeric block id")
                    continue
                base = (resource.name - 1) * 16
                entries = parse_string_table(resource.data)
                lines = ["STRINGTABLE", "BEGIN"]
                for index, text in entries:
                    if text:
                        lines.append(f"    {base + index} {rc_quote(text, warn)}")
                lines.extend(["END", ""])
                add(resource.language, "\n".join(lines))

            elif rtype == RT_ACCELERATOR:
                add(resource.language,
                    render_accelerators(resource.name,
                                        parse_accelerators(resource.data), warn))

            elif rtype == RT_GROUP_ICON:
                statement, assets = render_group_icon(
                    resource.name, resource.data, by_key, warn)
                if statement:
                    add(resource.language, statement)
                    files.update(assets)

            elif rtype == RT_GROUP_CURSOR:
                statement, assets = render_group_cursor(
                    resource.name, resource.data, by_key, warn)
                if statement:
                    add(resource.language, statement)
                    files.update(assets)

            elif rtype == RT_BITMAP:
                filename = f"bitmap_{safe_stem(resource.name)}.bmp"
                files[filename] = bitmap_to_bmp_file(resource.data, warn)
                add(resource.language,
                    f"{resource_id(resource.name)} BITMAP "
                    f"{rc_quote(filename, warn)}\n")

            elif rtype == RT_VERSION:
                # rc.exe reserves numeric type 16 for VERSIONINFO and will not
                # accept a raw payload.  The version block is not needed by
                # M0; keep the bytes available in the manifest but do not
                # attempt to emit a VERSIONINFO tree we cannot reproduce
                # byte-for-byte.
                filename = f"version_{safe_stem(resource.name)}.bin"
                files[filename] = resource.data
                warn("RT_VERSION is extracted to a .bin but not emitted in the "
                     ".rc: rc.exe requires a parsed VERSIONINFO statement")

            elif rtype in (RT_ICON, RT_CURSOR):
                # These are referenced by the group .ico/.cur files above.
                # Emitting them separately would duplicate the ids RC assigns
                # to the images inside those group files.
                pass

            elif isinstance(rtype, int):
                # Preserve custom resource types (including the demo's type
                # 240) verbatim under their original numeric type.
                filename = f"raw_{rtype}_{safe_stem(resource.name)}.bin"
                files[filename] = resource.data
                add(resource.language,
                    f"{resource_id(resource.name)} {rtype} "
                    f"{rc_quote(filename, warn)}\n")

            else:
                warn(f"resource type {rtype!r} has no RC representation; skipped")

        except (RscError, struct.error) as exc:
            warn(f"{label} {resource.name!r}: {exc}")

    # Remove generated files from previous runs so the directory matches the
    # generated script.  Only our own naming patterns are touched.
    for pattern in ("*.ico", "*.cur", "*.bmp", "*.bin"):
        for old in out_dir.glob(pattern):
            old.unlink()

    for filename, payload in files.items():
        (out_dir / filename).write_bytes(payload)

    digest = hashlib.sha256(data).hexdigest()
    lines = [
        "// Generated by tools/extract_win32_rsrc.py -- do not edit.",
        f"// Source: {exe_path.name} SHA-256 {digest}",
        "// Extracted resources are copyrighted and must stay out of git.",
        "//",
        "// Notes:",
        "// - Legacy dialog controls that omitted WS_VISIBLE are emitted with",
        "//   `& ~0x10000000`, because rc.exe otherwise adds WS_VISIBLE to every",
        "//   control it compiles.",
        "// - RT_VERSION is extracted to version_*.bin but not emitted: rc.exe",
        "//   requires a parsed VERSIONINFO tree.",
        "// - \\xAE and \\xA2 escapes assume Windows code page 1252.  The pragma",
        "//   below pins the code page so compiled strings are host-locale",
        "//   independent.",
        "",
        "#pragma code_page(1252)",
        "",
    ]
    if warnings:
        lines.append("// WARNING: resources that could not be represented exactly:")
        lines.extend(f"//   {message}" for message in warnings)
        lines.append("")
    for language in sorted(sections):
        lines.append(_language_line(language))
        lines.append("")
        lines.extend(sections[language])

    rc_path = out_dir / "simcity2000.rc"
    rc_path.write_text("\n".join(lines), encoding="ascii", newline="\n")
    return ExtractResult(rc_path=rc_path,
                         files=[out_dir / name for name in files],
                         counts=counts, warnings=warnings)


def main(argv: Sequence[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        description="Extract simdemo.exe Win32 resources into a compilable .rc")
    parser.add_argument("--exe", type=Path, required=True,
                        help="path to the Win32 simdemo.exe")
    parser.add_argument("--out-dir", type=Path, required=True,
                        help="directory for the generated .rc and payloads")
    args = parser.parse_args(argv)

    if not args.exe.is_file():
        parser.error(f"{args.exe} does not exist")
    try:
        result = extract(args.exe, args.out_dir)
    except (OSError, RscError, struct.error) as exc:
        print(f"error: {exc}", file=sys.stderr)
        return 1

    print(f"wrote {result.rc_path} ({sum(result.counts.values())} resources: "
          + ", ".join(f"{name} {count}" for name, count in sorted(result.counts.items()))
          + ")")
    for message in result.warnings:
        print(f"warning: {message}", file=sys.stderr)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
