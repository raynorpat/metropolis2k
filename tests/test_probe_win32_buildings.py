"""Native-reference publication guards; execution coverage lives in the probe matrix."""
from pathlib import Path

import pytest

pytest.importorskip('pefile')
pytest.importorskip('unicorn')
import probe_win32_buildings as probe


def test_rejects_output_outside_private_reference_root(tmp_path, monkeypatch):
    monkeypatch.chdir(tmp_path)
    output = tmp_path / 'source-output'
    with pytest.raises(ValueError, match='work/m1'):
        probe.run(tmp_path / 'missing.exe', output)
    assert not output.exists()


def test_rejected_image_preserves_existing_reference(tmp_path, monkeypatch):
    monkeypatch.chdir(tmp_path)
    source = tmp_path / 'unsupported.exe'
    source.write_bytes(b'not the pinned image')
    output = tmp_path / 'work/m1/capture'
    output.mkdir(parents=True)
    reference = output / 'footprints.json'
    reference.write_text('previous reference\n', encoding='utf-8')
    with pytest.raises(ValueError, match='SHA-256'):
        probe.run(source, output)
    assert reference.read_text(encoding='utf-8') == 'previous reference\n'
    assert source.read_bytes() == b'not the pinned image'


def test_output_cannot_alias_supplied_image(tmp_path, monkeypatch):
    monkeypatch.chdir(tmp_path)
    output = tmp_path / 'work/m1/capture'
    output.mkdir(parents=True)
    source = output / 'footprints.json'
    original = Path(__file__).resolve().parents[1] / 'work/win95/simdemo.exe'
    if not original.exists():
        pytest.skip('caller-supplied original absent')
    payload = original.read_bytes()
    source.write_bytes(payload)
    # Exercise the real publisher without rerunning the unrelated native matrix.
    monkeypatch.setattr(probe, "cases", lambda sizes: iter(()))
    with pytest.raises(ValueError, match='overwrite'):
        probe.run(source, output)
    assert source.read_bytes() == payload
