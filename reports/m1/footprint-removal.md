# Footprint removal mutation block

`RemoveFootprintTiles` implements original0044B2FE through exclusive0044B4AA,
including the real tile writer00435488 and metadata cleanup0043F7A7 contracts.
This is the generic footprint mutation loop inside0044A2B1, not its complete
wrapper. January plant/region removal remains gated until the surrounding
animation, dirty walks, redraw and other reached callbacks are composed.

## Ordered mutations

The caller supplies the already-resolved origin and original building byte.
The loop visits x offsets outside, y offsets inside: tile(origin.x+dx,
origin.y-dy). Wide signed coordinate checks clip each visit before narrowing
the valid tile arguments. Sizes0..4 are supported;0 performs an empty loop.
The original footprint table for byte IDs contains sizes1..4. Larger API sizes
reject without mutation rather than extrapolating an unverified caller contract.

For each in-bounds tile:

1. If XTER is zero, draw CRT once and choose rubble(draw&3)+1; otherwise choose0
   without a draw. Write XBLD through the incremental count helper. Zone7 uses
   sector counters; other zone nibbles use raw signed16 building counts.
2. Apply XBIT&3D and XZON&0F, preserving the zone nibble used by the writer.
3. Read XTXT. Nonzero tags below241 or equal250 enter metadata cleanup. Tags
   below201 and tag250 clear the XTXT byte first;201..240 retain it.
4. For tag250, decrement the raw16 marked-transport counter when the original
   building byte is1D..2B,3F..46,4B,4C or5D..60. Otherwise decrement the separate
   raw16 connection-edit counter. These are wrapping decrements, not saturation.

Metadata cleanup is deliberately selective:

| XTXT tag | Additional cleanup |
|---|---|
|1..50|Clear only byte0 of the corresponding normalized label record|
|51..60|No metadata write; these reserved tags still lose their XTXT byte|
|61..200|Clear XMIC slot(tag−51) byte0 and normalized label(tag) byte0|
|201..240|Clear XTHG record(tag−201) byte10; retain XTXT and labels|
|241..249,251..255|No cleanup and retain XTXT|
|250|No metadata helper write; clear XTXT and update the selected FA counter|
|0|No metadata work|

The normalized label owner is `SimulationState::labels`; the retained raw XLAB
file snapshot is not rewritten. XMIC/XTHG cleanup touches single bytes only and
does not reinterpret their other file-order fields. All record/label suffixes
must survive. Optional XTXT, XMIC, XTHG and utility-counter owners are required
only at reached reads/writes. A wholly clipped or empty footprint needs none.

The API stages city, state and streams privately. Success publishes only XBLD,
XBIT, XZON, XTXT, XMIC, XTHG, labels, both count channels and the two possible
FA counters, plus random/effects. XTER and other owners remain read-only. Failure
publishes nothing. Effects report actual tile visits and CRT draws; Game and
feedback streams do not advance in this block.

## Native evidence

`tools/probe_win32_footprint_removal.py` verifies original PE SHA256
4aa2e3a2c11cea2ceb0a2475042623bdcddbbc631d4fc874bf51fadb4fd58ff0.
It enters the actual loop initializer with explicitly bound frame locals for
origin, size and original ID. Actual00435488,0043F7A7 and CRT execute; only CRT
TLS access is adapted. Code/write guards reject escapes and writes outside
the owned regions. The reached helper thunks and final stack balance are checked.
It does not substitute callbacks in the excluded wrapper with numeric no-ops.

All592 profiles run with four stack fills and exact repeats:2368 serialized
cases,4736 executions,247 distinct instructions. Input90560-byte packets include
geometry, seed/counters, complete planes/counts/metadata and terrain. Output
74176-byte packets retain every owned byte and include CRT state/draws, visits
and both FA counters. Combined output FNV092D3375; the private binary contains
175648768 bytes. Raw reference data stays ignored under
`work/m1/footprint-removal-native`; only input/output hashes are committed.

Fixtures cover all256 XTXT values, all256 original IDs in the FA predicate,
mixed multi-tile footprints, both count channels, count/counter wrapping,
partially and wholly clipped edges, signed-coordinate extremes and empty loops.
These exercise the isolated loop, including inputs that a different outer
wrapper branch would intercept; they do not prove every root enters this loop.
Normal packets match across stack fills, and every case repeats exactly.

Independent mutation controls preserve each input fingerprint:

| Mutation in private in-memory PE | Profile | Original output | Changed output |
|---|---|---|---|
|0044B3C3 flag mask3D to3F|0|4C667086|32E6704C|
|0043F7DC reserved maximum60 to59|60|90D9CF56|5EBE7FE4|

The C++ test first failed on the missing API, then matched all592 input and
output pairs. Additional checks cover unsupported size rejection and late
missing-XTHG rollback after XMIC/label clearing, sector and ordinary counts,
flags/zones/XTXT, rubble draws and each FA counter. Both optional engagement
and all effect/stream values survive failure. The fully clipped case succeeds
without optional metadata owners. Fresh-context review on the same model tier
found no implementation mismatch; its rollback-proof gap was corrected and
re-reviewed. After successful full builds, all65 CTests pass in
Debug(261.24s) and Release(88.56s). The asset-free footprint test also passes.
Wrong-image and outside-work/m1 output controls reject before native execution
or publication; the original PE hash remains unchanged. Python compilation and
whitespace checks pass. No original table/asset payload is added to the repository.

## Remaining wrapper dependencies

0044A2B1 also handles transport/water/terrain-connected removal branches,
availability changes for special buildings and a D7 sector-mask update before
this loop. Its explosion animation consumes CRT before footprint mutation.
The timer wait0044C72D pumps timer messages while toggling004B6B64. Those timer
callbacks still require audit; they cannot automatically be dismissed as delay.

After the mutations, dirty-region helpers0042E439/00443C05 and final redraw
0042DCFB have their own state.0042DCFB can invoke surface/underground numeric
render traversals, so redraw is not merely bitmap presentation: it may consume
random values and alter XTXT/labels. These effects must run in their original
position inside an enclosing candidate transaction. The source export is in
ignored `work/m1/building-removal`; `AnnualMicro` still rejects reached removal
until these contracts and complete wrapper publication are implemented.
