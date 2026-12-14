"""Prepare the SDL desktop from the same local Win95 resources as MFC."""
import json
from extract_sdl_help import generate_help
from pathlib import Path
import sys
from extract_win32_rsrc import PEImage, bitmap_to_bmp_file, parse_dialog, parse_menu, parse_string_table


def generate(exe, out):
    out.mkdir(parents=True, exist_ok=True)
    generate_help(exe.parent / "SC2USA.HLP", out)
    strings, commands, graphs = {}, {}, {}
    for r in PEImage(exe.read_bytes()).resources():
        if r.rtype == 2 and (r.name in range(197, 205) or r.name == 178 or
                             r.name in {"BOOKU", "BOOKD", "BOOKF", "ADVICEU", "ADVICED", "ADVICEF"}):
            (out / f"{r.name}.bmp").write_bytes(bitmap_to_bmp_file(r.data, print))
        elif r.rtype == 2 and r.name in (2, 247):
            filename = "tools.bmp" if r.name == 2 else "tabs.bmp"
            (out / filename).write_bytes(bitmap_to_bmp_file(r.data, print))
        elif r.rtype == 6:
            for index, value in parse_string_table(r.data):
                if value:
                    strings[(r.name-1)*16+index] = value
        elif r.rtype == 4 and r.name == 136:
            for group in parse_menu(r.data):
                for item in group.children:
                    if item.item_id:
                        commands[item.item_id] = item.text
        elif r.rtype == 5 and r.name == 152:
            for item in parse_dialog(r.data).items:
                if 264 <= item.item_id <= 279:
                    graphs[item.item_id-264] = item.text_value
    if len(graphs) != 16 or 32831 not in commands or not all((out / p).exists() for p in ("tools.bmp", "tabs.bmp")):
        raise ValueError("Missing city UI resources")
    with (out / "CityStrings.h").open("w", encoding="utf-8") as f:
        print("#pragma once\nnamespace sc2k::sdl {", file=f)
        for name, values in (("String", strings), ("Choice", commands), ("GraphName", graphs)):
            print(f"inline const char* {name}(int id) {{ switch(id) {{", file=f)
            for key, value in sorted(values.items()):
                print(f"case {key}: return {json.dumps(value, ensure_ascii=False)};", file=f)
            print('default: return ""; } }', file=f)
        print("}", file=f)


if __name__ == "__main__":
    generate(Path(sys.argv[1]), Path(sys.argv[2]))
