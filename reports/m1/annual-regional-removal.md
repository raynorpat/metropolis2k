# Annual FE removal and credit

The annual operation now completes the regional mass-removal branch with explicit
message211/212 ports and actual animated FE children. It publishes no root owners
until final Commit. The legacy atomic wrapper continues to reject a reached
external message/child callback instead of silently claiming its completion.

## Original behavior recovered

The Ghidra C output omits the FE-specific switch entry. In the pinned shipped PE,
FE dispatch reaches00441681 (`inc word ptr [ebp-8]`) before the shared FB..FE
producer. At00441927..00441933, the signed counter is multiplied by100000 and
added to the live32-bit treasury after scanning and before message212. The count
is FE XMIC rows visited, not FE tiles removed. It is retained through callbacks.
There are at most149 visited rows, so the word counter cannot overflow here;
the treasury addition deliberately wraps at32 bits.

After the tail assignments and final warnings, the original tests current FE
tile-count/16>300 and final feedback>6000000. It calls message211, then scans live
XBLD in X outer/Y inner order. Each FE tile calls actual0044A2B1 with animation
enabled and the receiver captured at annual entry. After the child returns the
scan advances one tile, re-reading subsequent cells. There is no plant-specific
annual XMIC slot clear. Actual footprint metadata cleanup still applies.

FE shares the verified size4 animation/mutation/postlude kernel with C9..CF.
Its animated prefix additionally resets dirty.top to0 before the first frame.
The common child remains named `PlantRemovalOperation` for API continuity and
explicitly accepts C9..CF and FE only. No road, bridge or special-prefix route is
implicitly enabled.

The scan and postmessage continuation do not require XMIC or utility owners
unless an actual child reaches them. Message212 callback changes are retained
without replaying the annual loop, tail, cash credit or earlier callbacks.

## Evidence

The native removal probe now covers96 profiles: the existing84 plant profiles
and12 FE profiles across three zooms, animation on/off and ground/water selection.
All frame requests, dirty rectangles, CRT results, map hashes and draw/sound totals
match four stack fills plus repeats,723 original instructions. The old84 rows are
preserved.

The continuous annual probe now has five profiles across four stack fills plus
repeats,1244 original instructions. The original annual, FE switch entry, actual
removal, origin, metadata, writer, CRT and feedback helpers execute. Explicit
external message, wait and presentation boundaries retain the prior scope.

| Regional case | Final hash | CRT calls | Waits | FE row credit |
| --- | --- | --- | --- | --- |
| No FE tiles; message211 clears records |D53344E2|0|0|14900000|
| Two footprints; mixed FB/FE records |B3B77C1C|288|8|14800000|
| First wait changes records, cash and scan cells |7236AEB2|432|12|14800000|

The third case inserts FE footprints at(1,99) and(70,19) while removing the
footprint selected at(17,26). Only(70,19) is subsequently removed. This
distinguishes X-major from Y-major traversal and proves that scanning does not
restart. The replacement XMIC canary in slot149 survives; the FE row count
accumulated before message211 still controls the cash credit. Tests explicitly assert selected
locations(17,26),(49,56),(70,16). Both record and map edits use current child
owners. Captured entry/return hashes and feedback stream values are checked for
repeatability across all fills, not only the final packet.

Independent tests clear optional owners after211 with no children, test wrapped
cash credit, and alter cash after212. Existing203 annual native inputs and the
earlier plant/newspaper/centering/rollback controls continue to pass. The packet
scope remains XMIC/XBLD/XTXT/building counts, selected scalars, CRT and observed
calls/waits; separate feedback values and dialog order are checked. It does not
claim parity for other map planes, actual notice-queue insertion or full OS/UI
delivery.

Fresh-context Astra review corrected the omitted native credit and lazy-owner
requirements during design, then strengthened scan-order and stack-fill controls
during implementation. Full UI/newspaper panels, audio and animation timing
retain the parent milestone deferrals. Annual/phase0 integration remains next;
this does not complete M1.

Full Debug and Release builds pass all80 CTests (90.59s and25.24s). Final
scan-order/snapshot controls pass focused Debug/Release tests and all three
asset-free removal/annual tests. Exact regenerated fixture comparisons, Python
compilation and whitespace checks pass.
