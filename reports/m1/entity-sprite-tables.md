# Original entity-overlay rule data

`OriginalEntitySpriteTables()` now supplies the rule inputs for the verified
entity-overlay component from the caller-supplied original executable. It
returns no value in a build without verified original assets, including when a
stale generated header exists. Sprite dimensions are supplied separately by [sprite-metrics.md](sprite-metrics.md).
This rule provider does not perform viewport traversal, panel callbacks or a
complete phase23.

## Source intervals and identity

The provider packs22 source intervals into319 bytes in declaration order.
`tools/extract_win32_simulation_tables.py` checks every interval length and the
combined SHA-256 before publishing either generated output. The manifest records
each field's address, element type/count, byte length and individual hash.

|Field|Original address|Elements|
|---|---|---|
|base sprites / minimum zoom|004CFF10 /004CFF38|17 signed16 each|
|direction frames / flips|004CFFA8 /004CFFB0|8 unsigned8 /8 unsigned32|
|default frames / flips|004CFFD0 /004CFFD8|4 unsigned8 /4 unsigned32|
|horizontal / vertical divisors|004CFFE8 /004CFFEC|3 unsigned8 each|
|train routes / alternatives|004CFFF0 /004D0010|25 /8 unsigned8|
|train frames / flips / x offsets|004D0018 /004D0030 /004D0048|24 unsigned8 each|
|train y offsets|004D0060|24 signed16|
|articulated offsets|004D00E8..004D0104|8 separately attributed pairs of signed16|

These are the bounded fields consumed by EntitySpriteTables, not a dump of the
whole surrounding data region or permission to clamp invalid record directions.
Unrelated gaps and mutable animation004CFF6C are excluded. That animation value
remains an explicit per-invocation environment owner.

The concatenated rule payload SHA-256 is
`1c4b61d72db1dc7812493479908e711bd8bad8813fe664bb442212c76245e870`,
FNV1a `9E7DF4D9`. PE identity remains
`4aa2e3a2c11cea2ceb0a2475042623bdcddbbc631d4fc874bf51fadb4fd58ff0`.
Actual values are emitted only into ignored generated_simulation output.
The typed provider uses explicit little-endian reads and defined signed-word
conversion, with no host-endian/alignment reinterpretation or placeholder data.
Original provider APIs and existing resource/table payloads retain their prior
contracts. A build with both DATA_USA resources now has25 manifest payloads;
without those optional resources it has23.

## Native comparisons with original rules

`tools/probe_win32_entity_sprite.py --original-rules` runs the same333 profiles
with all rule segments read from the pinned PE instead of synthetic rule data.
There is no rule replacement between the dispatcher and reached helpers. Sprite
metrics are still explicit synthetic data:2000 records in this second corpus,
covering reached frame indices without claiming original raster geometry. The
original-rule guard values can suppress branches that the independent synthetic
corpus deliberately exercises.

The original-rule corpus has1332 repeated cases,921 distinct instructions and
combined output FNV1a `D6A10FFD`. Each8373-byte entry packet includes the actual
319 rule bytes and8000 compact metric bytes. The346-byte output ABI is unchanged.
EntitySpriteOriginalRules constructs the C++ entry owners independently, assigns
the real optional provider, and compares every native entry/output fingerprint.
A configured demo build requires the provider and runs all333 cases. Asset-free
mode explicitly requires its absence; lookup failure cannot silently skip a
configured comparison. The existing synthetic-rule333-profile corpus remains
an independent branch/edge gate with `EA336815` and924 observed instructions.

Python tests independently reconstruct the source bytes and verify generated
identity and per-segment provenance. Changed/truncated rule reads reject while
preserving previous header/manifest outputs. No source file is modified.
Native references remain ignored under `work/m1/entity-sprite-original-rules`.

```powershell
python tools/probe_win32_entity_sprite.py --exe work/win95/simdemo.exe --out work/m1/entity-sprite-original-rules --original-rules
ctest --test-dir build -C Debug -R '^(EntitySprite|EntitySpriteOriginalRules)$' --output-on-failure
python -m pytest tests/test_extract_win32_simulation_tables.py tests/test_extract_win32_rsrc.py -q
```

All49 CTests pass in Debug and Release. All44 extractor/resource Python checks
pass. Asset-free EntitySprite and EntitySpriteOriginalRules pass with a stale
generated header present, verifying that provider availability follows the
verified build input. Both original and synthetic native captures were
regenerated with explicit source metadata and reproduce their prior hashes.
Fresh-context review on the same tier independently parsed all22 source hashes
and matched both corpora to the C++ entry/output fingerprints. Its provenance
wording findings were corrected; no decoding, gating, ABI or corpus issue was
found.
