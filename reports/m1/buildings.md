# Building catalog recovery (M1-08 in progress)

This is the initial footprint-source audit, not a complete catalog or native
footprint execution reference. Building classifications, capacity/population/job
contracts, supported identifiers and an implemented catalog remain open.

The target is the supplied Win95 demo, SHA-256
`4aa2e3a2c11cea2ceb0a2475042623bdcddbbc631d4fc874bf51fadb4fd58ff0`.
Addresses below use its preferred00400000 image base. Read-only Ghidra output
for four helpers is under `work/m1/building-footprints`; no project changes were
saved. Their966 instructions (3428 bytes) were compared instruction by
instruction with the PE.

```powershell
$env:JAVA_HOME = "C:\Program Files\Java\jdk-21.0.12"
D:\ghidra\support\analyzeHeadless.bat work/ghidra/win32 SimcityWin32 -process simdemo.exe -readOnly -noanalysis -scriptPath ghidra_scripts -postScript SurveyWin32Schedule.java work/m1/building-footprints 0044C340 004342F7 0042B630 0042B1FD
```

## Size lookup and mixed table boundaries

Within the catalog byte-ID domain0x00..0xFF, native0044C340 returns size1 for
IDs below0x70 except two transport ranges:
0x49..0x50 and0x61..0x6B use size2, rounding the queried x coordinate down to an
even value and y down to even then adding1. These transport cases do not read
the building-size table or use corner markers.

For IDs0x70..0xFF the helper reads signed16 at004D0468 +2*ID. This is the
288-byte subrange starting at004D0548:144 signed16 entries, all observed values
in1..4 in the pinned image. Its SHA-256 is
`2121b2e0b7a982f645d92ced57479da17ee69324317f7e6b18ba02c152545018`.
The future generator should retain this precise ID base and subrange provenance.

Do not extract004D0468 as a homogeneous256-entry size table. Earlier addresses
are used differently:0044D293 indexes32-bit direction values from004D0468 and
004D0478 with a direction index, not a building ID. The native size helper's
explicit0x70 branch prevents those values from becoming dimensions. The original helper accepts a signed16 argument; behavior outside the byte-ID
domain is not covered by this catalog interpretation. A size result
also does not establish that an ID is an occupied building or a supported facility.

## Corner markers and origin queries

The corner table at004C3F08 has four rotation rows of four16-bit entries,32 bytes
total, SHA-256
`f8047e76ddbd5451d68d989b720bcccf95e8acee15962db4a783f7fa06620203`.
Placement code reads the low bytes at row offsets0,2,4,6. Origin helper0044C340
compares the16-bit entries with XZON's high nibble. Thus the table's stride is
eight bytes per rotation, not four byte-sized entries per rotation.

General placement004342F7 successively clears XZON's low and high nibbles on
each tile before marking corners: AND0xF0 at004345DC, then AND0x0F at00434607.
Its single-tile path subsequently sets all four high bits. The2x2 helper0042B630
likewise clears both nibbles at0042B6C0/0042B6EB before marking its corners.
In contrast, growth placement0042B1FD clears only the high nibble and preserves
the existing zone bits. Corner assignments preserve the current low nibble,
which may already have been cleared by the general placement path. Catalog query
accessors must be read-only, while later placement mutations must retain this
intentional distinction rather than imposing one shared zone-preservation rule.

For size2,0044C340 uses the queried corner marker to adjust its returned origin.
For sizes3/4 it first searches adjacent corner candidates, updating coordinates
as it goes, then converts the matching corner candidate to its returned origin.
These probes compare marker bits without checking neighbouring building IDs or
footprint membership; a marker match alone does not prove footprint ownership. The search is
not a generic connected-component flood fill. The native helper lacks explicit
coordinate checks on several neighbour reads; valid footprint probes and safe
reconstruction edge/error contracts must be established before translation.
Placement004342F7 separately enforces its own interior margin for multi-tile
structures. Do not mistake that placement rule for the bounds of every existing
footprint query.

## Consumer units are separate from footprint identity

Power refresh00458117 scans plant tile IDs0xC6..0xCF and invokes its network
traversal00458250. That traversal adds capacity contributions per eligible visited
plant tile (including its XBIT0x80 test and traversal visitation conditions); a catalog-wide rule that collapses every contribution to one anchor would
change the native computation. Police/fire coverage in0045AD35 instead gates
station IDs0xD2/0xD3 on XZON0x80. Existing building tile recount likewise counts
eligible tiles, not anchors. The catalog must support footprint identity while
each consumer retains its own recovered per-tile/per-building units.

Next evidence gate: execute the native size/origin helper on all byte IDs and
controlled1x1/2x2/3x3/4x4 footprints across rotations and query positions; separate
transport rounding, valid edges and malformed-marker behavior. Then extend the
ignored original-table provider and add failing catalog tests before implementation.
Classifications and capacity/population/job tables still need independent sources.

Independent source review corrected the placement-versus-growth XZON distinction
above and clarified the byte-ID scope, marker-only ownership limitation and
utility tile eligibility. No catalog implementation has yet relied on these
static findings; the native execution gate remains open.
