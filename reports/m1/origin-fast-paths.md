# Removal origin early returns

Ordinary-removal lifecycle review found that BuildingCatalog::ResolveOrigin
incorrectly normalized synthetic size0 through marker tables and rejected
unused raw removal rotation before native early returns. This prerequisite is
corrected before composing the full ordinary wrapper.

Native0044C340 returns low singletons unchanged and aligns49..50/61..6B without
reading rotation/corners. For other high IDs, table sizes outside2..4 return
that signed size and the unchanged click immediately. Only sizes2..4 reach the
marker/rotation calculation. Size0 therefore needs neither corners nor XZON
reads, even at an edge with a matching marker. Negative and greater-than4 sizes
are raw query results, not validated footprints.

QueryRemovalOrigin now follows those read-dependent gates and retains safely
derived outside results on marker paths. QueryOrigin retains its documented
valid-rotation0..3 and bounded-result contracts. Both still require owned input
coordinates and reached size tables. Marker calculation/read bounds are
unchanged; only reached marker paths require valid rotation/corners. Bridge and
port callers reject unsupported sizes before narrowing; plant remains bounded
and requires size4. No table or random draw is added.

The new catalog regression first failed on size0/FB at(127,127), XZONF0 and no
corners. It now preserves the click. Four native corpus groups cover every byte
ID with raw rotationsFFFF,4,8000,3 at asymmetric/edge coordinates, explicit size
matrices and absent corners. The first matrix gives all144 high IDs distinct
signed sizes(-1-index), detecting arbitrary table-index permutations even
asset-free; the remaining matrices supply0,1,5. A direct -1 assertion protects
signed results beyond low-word digest equality. Additional raw-query controls
reject invalid input coordinates and reached size2/3/4 rotations. The existing
bounded invalid-rotation tests and3,880 normal native-origin cases remain valid.

## Native proof

`tools/probe_win32_origin_fast_paths.py` pins executable SHA256
4aa2e3a2c11cea2ceb0a2475042623bdcddbbc631d4fc874bf51fadb4fd58ff0.
Actual0044C340 executes through return with no adapters. Every rotation, corner,
zone and undeclared data read rejects. Exact reached size-table bindings,
16-byte save-frame reads/writes, caller arguments, callee-saved registers and
return stack are guarded. Transport writes must be byte X then word Y, with
exact addresses/values; other exits write no coordinates. Four fills00,5A,A5,FF
and poisoned entry registers require literal repeat. Synthetic tables are input
fixtures; no extracted lookup data is tracked.

1,024 profiles execute41 unique instructions, with576 size-table reads and76
transport write pairs. Three returned signed words per case total6,144 bytes,
SHA25640f172a499028c8d516dcc045660f6fa8ae8ed3252b31d4bff96505aff56252a.
Only four computed group digests enter the C++ test header. Independent
gpt-6.2-astra/high design/code/reference reviews verified original instructions,
caller bounds/size validation and the initial full packet/read/write matrix.
An independent Unicorn mapping with rotation/zone/corner memory unmapped and
strict16-byte stack reproduced208 representative executions. Review findings
for signed-result/bounds checks, frame/write guards and table-index observation
were addressed. Final matrix revalidation is recorded below.

The ordinary lifecycle itself, precise XBLD<=4 terrain-tail invariant, frontend/
presentation/timer boundaries, footprint/terrain/redraw composition and full
removal dispatcher remain open. Remaining growth scan, movement, live migration
and multi-year M1 acceptance still follow.

## Final verification

Reference review independently reproduced every final case at all four fills
(4,096 fresh executions), all1,024 packets/read/write records and all four
header digests. All144 distinct negative sizes matched with forbidden pages
unmapped and16-byte frame guards. No outstanding review findings remain.
Both full builds completed successfully. All104 Debug CTests pass(271.09s),
followed by all104 Release tests(53.60s). The asset-free catalog suite passes
(6.63s), including the synthetic/native fast-path digests and input bounds.
Python syntax checking passes. The ordinary lifecycle still follows next.
