# Post-utility terrain/scratch stage (M1-07/09)

`AccumulateTerrainSupport` implements00429351..00429520 from the pinned Win95
demo's004292BA initializer. It consumes already-established XBLD/XZON/XBIT/XTER
and an explicit complete scratch seed, modifies scratch/XBIT and returns the
native16-bit active-tile count. It is not the complete initializer or a scheduled
simulation pass. Initial power and water run before this stage, building recount
runs afterwards. The helper is not implicitly invoked by metadata Load.

The128 native instructions (463 bytes) in this interval were freshly matched
to the supplied executable. The original caller zeroes ESI before its two
callee-saved utility calls; the isolated reference enters with ESI0 and stops
before subsequent counter resets/bond aggregation. No calls or random operations
occur in this interval.

## Exact accumulation contract

Scan x0..127 outer, y0..127 inner. For each tile, read Primary32 and Secondary32
at(x/4,y/4), preserving the shared128-word scratch stride and secondary row32
base documented in `layers.md`.

| Input | Primary addition | Secondary addition |
| --- | ---: | ---: |
| XBLD0, XBIT04 clear |4|0|
| XBLD0, XBIT04 set |12|12|
| XBLDD5 |40|0|
| XBLD6..13 |20|0|
| XBLD1..5 |-20|0|
| Other building ID |0|0|
| XBIT10 set, additional to the above |4|4|
| XTER1..15, additional to the above |12|0|

When XBLD>=1D or XZON's low nibble is nonzero, increment the returned count and
OR08 into **the128-wide XBIT plane at(x/2,y/2)**. This is neither the input tile
itself nor a flat64-wide statistics offset. Marking only changes bit08, so it
cannot change the04/10 inputs used by subsequent contributions. Existing flags
are preserved; this stage does not clear stale08 bits by itself.

Write both updated scratch cells with signed16 wrapping. No clamp or physical
unit is inferred. Non-view scratch cells remain unchanged. All tile arrays other
than XBIT remain unchanged. At most16384 tiles qualify, so the returned count
fits its native16 bits. Calling the helper adds to the supplied values; it does
not silently initialize or make repeated accumulation idempotent.

## Independent native reference

```powershell
python tools/probe_win32_terrain_support.py --exe work/win95/simdemo.exe --out work/m1/terrain-support-native
```

The probe executes the complete bounded interval without substitutions, with
stack/instruction/write guards. Four128x128 fixtures each ran twice identically:
an empty map with zero seed, two asymmetric byte patterns with seeds32760 and
-32760, and a third asymmetric pattern with varied signed16 seeds throughout the
whole allocation. The patterns exercise all byte IDs/flags/terrain/zone values,
coarse boundaries, both signed-wrap directions and preservation of unused cells.
They are supplied inputs, not claims about DEMOCITY's post-load utility outputs.

Each checksum packs active count as little-endian16, then the entire32768-byte
native scratch allocation and the entire16384-byte XBIT plane, totaling49154
bytes. The native results are:

| Variant | Active count | Output FNV-1a |
| --- | ---: | --- |
|0|0|76AD97CD|
|1|16267|E033BC03|
|2|16267|8217AEE3|
|3|16262|2BA4F187|

The C++ test first failed against the empty helper, then matched all four native
checksums. It additionally checks the empty-map primary64/secondary0 result,
source-plane preservation and preservation of every unrelated XBIT bit. Debug
and Release each pass all18 CTests, including the new TerrainSupport target;
the terrain target also passes without original asset tables. Independent review
found no actionable issue in the implementation, native probe or tests.

## Remaining integration

The future session must provide the seed explicitly, finish utilities first,
apply this stage once in recovered initialization order, and retain its returned
counter with the other derived outputs. Pre-utility underground counting/resets,
subsequent counter ownership, full utility/recount/graph/label publication,
canonical scratch startup and absent-plane policies remain outside this helper.
M1-07/09 and the overall M1 goal remain open.
