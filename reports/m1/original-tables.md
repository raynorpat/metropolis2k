# Original simulation table input (M1-07 foundation)

`tools/extract_win32_simulation_tables.py` reuses the existing stdlib PE reader
to supply graph minima from the caller's original Win95 executable. No extracted
table values are committed. Output must be in a `generated_simulation` directory,
which is ignored even when a build tree is outside the default `build` folder.

```powershell
python tools/extract_win32_simulation_tables.py --exe work/win95/simdemo.exe --out-dir build/generated_simulation
python -m pytest tests/test_extract_win32_simulation_tables.py tests/test_extract_win32_rsrc.py -q
```

The generator validates the original executable SHA-256
`4aa2e3a2c11cea2ceb0a2475042623bdcddbbc631d4fc874bf51fadb4fd58ff0`,
image base00400000, and64 bytes at VA004CF180/RVA000CF180. The16 signed32
little-endian minima have independent native table SHA-256
`b70d74b475bd9c0dc4573a04882b87b9841111d8348694413263cdccef4ded06`.
This is the table read by00428D50; it is not inferred from the loaded demo's
history values or the graph allocator's earlier defaults.

After all validation it emits `SimulationTables.generated.h` and `manifest.json`.
The manifest records source identity, image base, table address, shape, encoding
and byte hash. Complete temporary files are prepared before replacement. Invalid
input leaves existing outputs unchanged; output/source aliases are rejected.
Build availability must follow successful current generation, never stale-header
existence when assets are removed or extraction fails.

The four new tests first failed against the unimplemented generator, then passed.
Together with the existing resource extractor tests,13 checks pass. Native table
identity is checked by hashing the emitted signed values, not by committing a
copy of the table in a test fixture. Source/output protection and rejection without
altering old outputs are also covered. Both generated files were confirmed ignored.
Independent review found no actionable issue and confirmed publication is atomic
per file; current build availability must still depend on complete successful
generation rather than file existence.

The MFC-free `OriginalGraphMinima` provider now returns the generated table only
when this configuration successfully generated both artifacts. CMake tracks the
executable and generator inputs. Removing `SC2K_DEMO_DIR` disables the provider
even if its old header remains; an unsupported executable fails configuration.
No extracted values enter tracked source or tests.

Milestone progression now adds the11-entry unsigned32 table at004CE8D4 with
hash-checked generation and an optional provider. See `milestones.md` for its
natural0..10 domain, sentinel and independent hash. Stale-header behavior and
the no-committed-original-values policy are unchanged.

`SimulationState` initializes maxima after decoding history: seed each signed32
maximum from its original minimum, scan all52 samples, then overwrite maxima1..3
with maximum0. Explicit initialization without tables fails without modifying
history or prior maxima. Metadata loading without assets still succeeds with
maxima explicitly unavailable; the later complete session initializer must require
its original inputs.

Synthetic tests cover sample51, signed limits, minimum retention and the final
first-four override even when series1..3 independently contain larger values.
Native loaded and absent-XGRP captures match maxima FNV-1a hashes0x43753644 and
0x24DFD0C9 respectively (64 little-endian bytes). Full Debug and Release builds
pass all15 CTests. A separate configure/build/test matrix passes with assets and
without assets while retaining the generated header; an unsupported image is
rejected without changing that header. M1-07 remains open for other runtime state
and initialization. No graph advancement is implemented by this slice.

The same generator/provider now supplies the availability base masks from
VA004D13F0/RVA000D13F0:18 unsigned32 little-endian entries,72 bytes, SHA-256
`6fffc1a840c587e3e5222307ff97878bcf8de18f0a3ba589bf3f95640c96bb49`.
Both tables are validated before publishing either generated artifact. The new
table identity/provenance test brings the extractor checks to14 passing tests.
The availability initializer and slot5 exception are recorded in `availability.md`.

M1-08 now also supplies144 signed16 building sizes for IDs0x70..0xFF from
VA004D0548/RVA000D0548,288 bytes, SHA-256
`2121b2e0b7a982f645d92ced57479da17ee69324317f7e6b18ba02c152545018`.
The manifest includes the first ID112; earlier data at apparent base004D0468 is
not extracted as dimensions. All three tables are validated before publication.
The15 extractor tests pass, including shape/provenance and existing source/output
protection. `BuildingCatalog` caches the optional original table once; missing
assets remain explicit despite stale generated output. See `buildings.md` for
native behavior references and the scope of the implemented size-only accessor.

The catalog origin slice additionally supplies16 unsigned16 corner markers from
VA004C3F08/RVA000C3F08:32 bytes, four rotations by four corners, SHA-256
`f8047e76ddbd5451d68d989b720bcccf95e8acee15962db4a783f7fa06620203`.
All recovered tables validate before output publication.16 extractor checks pass.
`OriginalCornerMarkers` follows the same current-configuration availability gate;
the catalog caches it once. C++ additionally checks its32 native byte values by
FNV7E15F185 independently of the fixture built from that provider.

The zone-building slice adds three tables documented with individual hashes in
`buildings.md`:86 signed16 growth classes at004CF2E0,86 state bytes at004CF390,
and5 signed16 census base weights at004CF438. The catalog caches them together
through `OriginalZoneBuildingTables`. All seven table payloads validate before
publishing either artifact.19 extractor checks pass. Native branch references
also verify the class/state/weight relationship independently of extraction.

## Phase2 statistics inputs

Three additional hash-pinned unsigned-byte spans are generated into ignored
output: building pollution144 bytes at004D14B8, interior zone density86 at
004D1548, and the wider land-value state lookup144 at004CF390. The last overlaps
zone state bytes but has a different valid consumer domain. No extra zone
classification is inferred. OriginalStatisticsTables is unavailable without the
current configure's original-data generation. Three new failing extraction
cases passed after generation support; all13 extractor tests pass. Full hashes
and source bounds are in statistics.md; no table values are committed.

## RCI demand inputs

Three more spans are supplied by `OriginalDemandTables`:23 signed16 tax-response
entries at004D11B8,4 binary64 industry factors at004D13C8, and5 binary64 constants
at004C28C0. These are explicitly verified lookup intervals; the native arithmetic
does not acquire an upper clamp from the provider's shape. Addresses, hashes,
producer ranges and remaining consumer gates are in `finance-demand.md`.
All13 recovered table payloads validate before publication. Three new failing
tests passed after extraction support; all16 extractor tests pass. C++ verifies
the entire emitted payload fingerprints, including exact compiled double bytes.
The asset-free configuration still reports unavailable with retained headers.
No original coefficient arrays are committed.

## Regional and notice inputs

Two more PE intervals supply `OriginalRegionalTables`:4 signed16 factors at
004D13E8 and4 binary64 coefficients at004C28E8. `OriginalNoticePriorities` adds
the80 signed16 entries of DATA_USA resource1004, independently verified against
the supplied IDX/DAT pair and its big-endian-to-little-endian transformation.
Source/payload/runtime hashes and native loader addresses are in `regional.md`.
All16 supplied table payloads validate before publication.

The data pair is optional beside the supplied executable. If both are absent,
the notice provider returns `nullopt` while PE table providers remain enabled.
Partial/changed supplied pairs reject generation, preserving old outputs. No
zero-filled substitute is emitted. CMake tracks both additional input files.
Twenty-four simulation-table tests and33 combined extractor checks pass; C++
also verifies payload fingerprints and executable-only/asset-free availability.
Original data arrays remain ignored and uncommitted.
