"""Generate a local, offline comparison of the supplied and linked dialog resources."""
import argparse
from html import escape
from pathlib import Path

from check_dialog_templates import templates


NOTES = {
    102: "Budget uses the original eight rows. Ledger and advisor buttons are drawn at runtime.",
    113: "Available plants use owner-drawn selection buttons.",
    151: "Arcologies use owner-drawn buttons and unlock with the city.",
    128: "Population paints its own chart in control 289.",
    142: "Tile analysis uses dynamic text. See also the additional query resource 4100.",
    145: "Scenario selection is disabled in the demo.",
    152: "Graphs replaces the chart and key areas at runtime.",
    153: "The bridge chooser positions available designs, tile previews and prices at runtime.",
    157: "SimNation expands the client area to 146 × 116 dialog units at runtime.",
    160: "Industry replaces the plot and legend areas at runtime.",
    163: "The scenario result uses the supplied bitmap and localized message.",
    187: "The newspaper adds a photograph, columns and story buttons at runtime.",
    219: "The rebuild uses a separate article reader, 4300. Version uses this template.",
    221: "City Hall draws the 11 land use categories from the building census.",
    232: "The demo route shows a purchase notice.",
    246: "City Map measures the tabs and resizes the map and list at runtime.",
    255: "The incident bar starts hidden.",
}


def panel(label, key, dialog):
    w, h = dialog["cx"], dialog["cy"]
    title = escape(dialog["title"])
    out = [f'<section><h3>{label} · {key} · {w} × {h}</h3>',
           f'<div class="box" style="width:{2*w}px;height:{2*h}px">']
    classes = {128: "button", 129: "edit", 130: "static", 131: "list",
               132: "scroll", 133: "combo"}
    for item in dialog["items"]:
        kind = classes.get(item["class_value"], "custom")
        style = item["style"]
        text = escape(str(item["text_value"] or ""))
        if kind == "button" and style & 15 == 7:
            kind = "group"
        elif kind == "button" and style & 15 in (2, 3, 4, 9):
            text = ("○ " if style & 15 in (4, 9) else "□ ") + text
            kind = "static"
        x, y, cx, cy = (item[k] for k in ("x", "y", "cx", "cy"))
        hint = f'{item["item_id"]} · {kind} · ({x}, {y}) · {cx} × {cy} · {style:#010x} {text}'
        out.append(f'<span class="{kind}" title="{hint}" style="left:{2*x}px;top:{2*y}px;'
                   f'width:{2*cx}px;height:{2*cy}px">{text}</span>')
    out.append(f'</div><p>{title} · {len(dialog["items"])} controls</p></section>')
    return "".join(out)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("original", "linked", "output"):
        parser.add_argument(name, type=Path)
    args = parser.parse_args()
    original, linked = templates(args.original), templates(args.linked)
    rows = []
    for key, demo in original.items():
        number, language = key
        other = linked[key]
        status = "Same resource" if demo == other else "Resource differs"
        title = escape(demo["title"] or "Untitled")
        note = NOTES.get(number, "")
        row = f'<details open><summary>{number} · {title} · {status}</summary><p>{note}</p>'
        row += '<div class="pair">' + panel("Demo", number, demo)
        row += panel("Linked", number, other) + '</div>'
        for extra in {142: [4100], 219: [4300]}.get(number, []):
            row += '<div class="pair">' + panel("Demo", number, demo)
            row += panel("Additional layout", extra, linked[extra, language]) + '</div>'
        rows.append(row + '</details>')
    args.output.write_text("""<!doctype html><meta charset="utf-8">
<title>M4 dialog comparison</title><style>
body{font:15px Segoe UI,sans-serif;margin:32px;background:#f3f6f8;color:#18374c}
details{background:white;padding:16px;margin:12px 0;overflow:auto}
summary{cursor:pointer;font-weight:600} .pair{display:flex;gap:28px}
section{min-width:46%;flex:none} h3{font-size:14px} .box{position:relative;
background:#ddd;border:2px outset #eee;color:#111;font:12px Arial}
span{box-sizing:border-box;position:absolute;overflow:hidden;white-space:pre-wrap}
.button{border:2px outset #eee;text-align:center}.group{border:1px solid #999}
.edit,.list,.combo{background:white;border:1px inset #bbb}
.custom,.scroll,.static:empty{border:1px dashed #7997a8}
span:hover{outline:2px solid #007075;z-index:1}button{padding:6px 12px}
</style><h1>M4 · Dialog resources</h1>
<p>Layout diagrams from simdemo.exe and simcity2000.exe. Each dialog unit is drawn
at two pixels on both axes. Hover for control IDs and bounds. These diagrams omit
runtime changes, artwork and Windows font scaling. Matching resources alone do
not establish visual parity.</p>
<button onclick="document.querySelectorAll('details').forEach(d=>d.open=false)">Collapse all</button>
<button onclick="document.querySelectorAll('details').forEach(d=>d.open=true)">Expand all</button>
""" + "".join(rows), encoding="utf-8")


if __name__ == "__main__":
    main()
