"""Compare linked Win32 dialog templates to the supplied demo by ID and language."""
from dataclasses import asdict
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools"))
from extract_win32_rsrc import PEImage, RT_DIALOG, parse_dialog


def templates(path):
    result = {}
    for resource in PEImage(path.read_bytes()).resources():
        if resource.rtype != RT_DIALOG:
            continue
        key = resource.name, resource.language
        if key in result:
            raise ValueError(f"Duplicate dialog {key} in {path}")
        dialog = parse_dialog(resource.data)
        # rc.exe emits DIALOGEX. IDC_STATIC widens from WORD to DWORD.
        for item in dialog.items:
            if item.item_id == 0xFFFFFFFF:
                item.item_id = -1
        fields = asdict(dialog)
        del fields["extended"]
        result[key] = fields
    return result


def main(original, linked):
    expected = templates(original)
    actual = templates(linked)
    if len(expected) != 35:
        raise ValueError(f"Expected 35 demo dialogs, found {len(expected)}")
    errors = []
    for key, dialog in expected.items():
        if key not in actual:
            errors.append(f"Missing dialog {key}")
            continue
        for field, value in dialog.items():
            other = actual[key][field]
            if field == "items":
                if len(value) != len(other):
                    errors.append(f"{key} control count differs")
                for index, (a, b) in enumerate(zip(value, other)):
                    for name in a:
                        if a[name] != b[name]:
                            errors.append(f"{key} control {index} ID {a['item_id']} differs in {name}")
            elif value != other:
                errors.append(f"{key} differs in {field}")
    if errors:
        raise SystemExit("\n".join(errors))
    count = sum(len(d["items"]) for d in expected.values())
    print(f"Matched {len(expected)} demo dialogs and {count} controls in {linked}")
    print("Additional dialogs", sorted(actual.keys() - expected.keys(), key=str))


if __name__ == "__main__":
    main(Path(sys.argv[1]), Path(sys.argv[2]))
