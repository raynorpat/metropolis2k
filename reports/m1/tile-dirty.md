# Tile dirty-region composition

`UpdateTileDirtyRegion` implements complete numeric0042E439 and calls the
verified00443C05 entity dirty helper. It updates shared dirty rectangle and
signed-word diagonal bounds atomically. The city is const; RNG, shadow mode,
raster scratch and other runtime fields are unchanged. Its output counts the
original identical whole-active-window, erase=false invalidations, including
both entity and tile calls when reached. Consumers must preserve that count.

Out-of-map signed coordinates return before optional owners, zoom or metrics
are needed. In-map tiles adjust diagonal bounds before visibility. Supported
geometry uses zoom0..2 and the two72-entry terrain lookup blocks. Missing
reached metrics/owners, negative or unavailable metric indices, unsupported
terrain/rotation, and unowned entity references reject with complete rollback.
A culled tile still publishes its diagonal bounds and needs no entity owner.
XTXT is read before visibility; XUND is required only underground. Large-building
metrics are lazy behind the original corner-mask/zone test.

Surface terrain uses ground height for XTER below16, otherwise water height.
The underground bottom begins as a promoted integer subtraction, without word
narrowing. Its top's working baseline initially equals the height step, not
projected tile Y. A nonzero upper-elevation field or pipe replaces that working
baseline with its own signed-word result. Pipe metrics are indexed directly,
without a zoom offset. Initial terrain top subtracts an unsigned height without
word narrowing; later building candidates narrow to signed words. Network
building water adjustments, large-building quarter-width Y offsets and wrapped
right extents retain their native order. Label markers1..50 lower top by20 when
the raw labels flag is nonzero.

Horizontal clip differences wrap in32 bits before signed comparisons. The
visibility gate is inclusive and has no generic empty-rectangle skip. Dirty
top-1000 copies the raw rectangle; other updates use native UnionRect semantics.
Visible XTXT above200 invokes entity expansion, then the tile's own automatic
invalidation. Slots above39 remain unsupported retained ownership, including
visible special markers above240. Such failures roll back the earlier tile
bounds/rectangle changes; culled special markers do not reach that owner.

`tools/probe_win32_tile_dirty.py` executes the actual tile function and actual
entity helper continuously. Active-view lookup/invalidation are explicit
adapters and USER32 supplies UnionRect. Write guards permit only stack, dirty
rectangle and four bounds. Synthetic terrain/corner/entity rules and sprite
heights/widths are fingerprinted inputs. Every building byte is exercised at
all three zooms in both surface/underground states (1536 profiles), followed by
64 coordinate-edge profiles. All1600 input/output profiles match C++. Four stack
fills with exact repeats produce6400 serialized cases,526 observed instructions,
combined FNV`55C211B5`. This is not an exhaustive cross-product of all terrain,
pipe, label, rotation and entity states; some matrix fixture fields correlate.
Fresh-context source/provenance review found no actionable discrepancy.

Independent controls break key fixture correlations. With underground ground31,
no upper layer/pipe and originY-32768, zoom0/1/2 retain top3/6/12 and promoted
bottom-32861/-32954/-33140, respectively. The dirty sentinel copies those
inverted rectangles. Visible marker240 reaches slot39/type3 at zoom2, producing
dirty(0,-16,32,80), bounds(126,-1,128,1) and two invalidations. Each control repeats
across four stack fills and agrees with the C++ assertions. Missing reached
XTHG/XUND/XTXT/metrics, malformed entity type, high marker, invalid rotation,
terrain and metric indices prove rollback/lazy-owner behavior.

`OriginalTileDirtyTables` publishes296 original rule bytes from004CF4B0
(72 signed terrain words),004CF540 (72 underground words), and004C3F00
(four rotation masks). Combined SHA256 is
`6157950a9a1c592ae308053477953962827936e0a4ab31aa5b35a63a5a7074ed`;
provider FNV is`8FD82287`. Extraction pins segment lengths/identity before
publishing either output. Changed/truncated-source tests preserve previous
files. Generated values remain ignored assets; the manifest now has33 tables
with DATA_USA. Provider availability still follows verified supplied assets,
not existence of a stale generated header.

This completes the tile dirty-walk component, not the surrounding0044A2B1
removal wrapper. Binding the existing footprint/origin query, special removal branches,
connection callbacks, timer dispatch and final wrapper composition remain open.
Annual removal, phase0 and whole-M1 completion remain gated.

A late structural alias control caught a real composition gap before commit.
When active view is004B3818, clip at+130 aliases shared dirty004B3948. Tile
sentinel replacement changes that clip before the nested entity visibility
gate. `EntityDirtyEnvironment.dirtyAliasesClip` now resolves each gate against
its current runtime owner: incoming dirty for the tile, updated candidate dirty
for the entity. With initial dirty(-16,-1000,16,1000), tile0,0/metric8 and a type3
entity at5,5, native alias mode culls the entity and leaves dirty(0,-8,8,0),
bounds(127,0,127,0), one invalidation. The stale-snapshot implementation failed
this C++ regression before the fix. Eight native executions agree, as do eight
more with a disjoint supplied snapshot, proving that snapshot is ignored in
alias mode. Fresh-context review checked references, ordering, ownership and
rollback for the fix. Normal profiles retain defaultfalse.

This models structural native alias behavior, not proven live reachability.
The active-view constructor0040A9C0 stores its this receiver into004CE6F4 at
0040AA0F. No initialization of that receiver to004B3818 was established. The
explicit alias mode preserves the raw branch without making that stronger claim.

Final verification after the alias fix: successful Debug/Release builds and
all70 CTests pass (Debug225.38s, Release58.75s). Both asset-free dirty-region
tests pass with a valid stale generated header present. All56 Python extractor/
resource tests pass; native independent/alias controls, compilation, whitespace
checks and both fresh-context reviews pass. No original table values were added
to tracked files.
