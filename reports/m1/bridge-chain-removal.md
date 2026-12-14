# Bridge-chain removal operation

Follow-up: the tunnel-removal verification also corrected this wrapper's numeric
raster cleanup and early Prepare rectangle snapshots. See
[tunnel-removal.md](tunnel-removal.md) for the native scratch/alias evidence and
regressions. The historical checks below precede that correction.

BridgeRemovalOperation reconstructs selected size1/size2 chain routes of
0044A2B1 through return. It composes the original origin/classifier, endpoint
terrain, span body, tile/entity dirty helpers, building/underground writers and
common removal redraw. Tunnel, port-cluster and ordinary fallback routes are
still separate required work. No table or scheduled phase is added.

## Admission and traversal

Size1 entry51..5C uses source XBIT02 for a fixed horizontal/vertical step. Both
walks also accept interior6A/6B without recomputing their sizes or directions.
Any catalog size2 input can enter if QueryBridgeSegment(resolved.x,resolved.y-1)
returns more than12; even AX means horizontal, odd means vertical. Size2 bridge
IDs align their origin; ordinary catalog size2 follows rotation/corner markers.
QueryRemovalOrigin preserves a safely derived outside result, notably y128,
until this caller subtracts1. Existing QueryOrigin keeps its bounded contract.

Original ID, resolved origin, direction, receiver scale and bitmap acquisition
belong to entry. The backward scan reads current owners until its endpoint.
Size1 dry leading endpoints execute dirty, writer0, unmasked low-height minus1
(including0→FFFF word wrap), water-bit set, terrain reconstruction and XBIT02
clear. The trailing dry endpoint omits that final clear. Wet endpoints skip
these operations. For size2, unless the cached original is49/4A, each endpoint
runs exactly dirty(root), then terrain/dirty at(root),(x+1,y),(x+1,y+1),(x,y+1).

Forward queries are fresh after any child changes. A child can eliminate the
first span, producing zero parent spans, or leave spans to run with updated
origins, active zoom, CRT, water/mode and count owners. Cached parent scale and
original-ID exceptions remain. Unsafe native building/ALTM/neighbor reads fail
explicitly; an outside size2 classifier root instead returns0 normally.

## Lifecycle and external work

Animation emits Sound504 and Prepare once before the forward loop. There are
no waits between spans. Cleanup, receiver invalidation, Present and one100ms
wait precede the common redraw. No parent explosion/sound/wait occurs when
unanimated, but numeric redraw may still draw and consume random if reached.
Final redraw uses current parent receiver zoom, separately from cached parent
scale and current active-view zoom. Ordered effects preserve child boundaries;
there is no implicit parent Prepare after a trailing child's Cleanup.

Working city/state/random/runtime remain private until single-use Commit
replaces root owners. Root owners must not be edited concurrently. Ready permits
const views only; mutable access requires Waiting, NestedRemoval or a pending
post-child terrain return. Failed operations cannot publish or expose partial
working owners. Complete const views remain available until Commit.

Terrain requests require actual animated child removal at captured view/x/y.
ResumeAfterNestedRemoval is a caller assertion that this child completed; the
numeric core does not manufacture or authenticate an external completion receipt.
It continues the real terrain tail with post-child owners/rules. If that tail
fails, ChildReturnPending seals the child request and permits repair/retry of
the tail without re-running the committed child or preceding calls. Rendering
and real100ms timer dispatch must also happen before wait resume. The adapter
must retain each operation's entry bitmap and use current receiver fields at
Prepare. These are explicit caller preconditions, not completed MFC wiring or
proof of timer callback parity. Private owner references expire across advance,
resume, nested child commit and final commit.

## Evidence

tools/probe_win32_bridge_chain.py pins original executable SHA256
`4aa2e3a2c11cea2ceb0a2475042623bdcddbbc631d4fc874bf51fadb4fd58ff0`.
Actual parent entry, origin/classifier, terrain/writers, span and generic child
explosion bodies, dirty helpers, common postlude and redraw selection execute.
Graphics, active-view lookup, failed graphics resource initialization and CRT
TLS are adapters. UnionRect/IntersectRect use host USER32. Waits inject explicit
post-dispatch snapshots; they do not replace numeric child bodies with stubs.

All188 cases repeat across four stack/register fills, observing2101 native
instructions. Code/write bounds, root return frame and saved registers are
checked. Literal packets contain ALTM, all relevant planes/XTHG, normal/sector/
underground counts, dirty/traversal/bounds, CRT/waits/draws, nested roots, sprites
and selected ordered helper/graphics intents. Only hashes are tracked; literal
packets remain ignored under work/m1/bridge-chain. Synthetic lookup/metric inputs
are shared with C++; no extracted lookup values are embedded.

Cases0..167 cover seven width/family/direction configurations, varied lengths,
input corners, animation/zooms, dry/wet/zero-height endpoints and terrain rules.
Cases168..179 run actual nested C9/FE removals with four child waits. Cases170/
171 retain three parent spans after those waits (76 sprites,159 draws,5 waits);
other leading-child cases retain zero spans. Cases180..183 cover ordinary size2
admission and derived south-edge y128. Cases184/185 scan both mixed6A/6B tiles
backward then remove four spans forward. Cases186/187 run real trailing children
inside the parent prepare/cleanup interval. Bitmap sentinels are distinct per
frame; native acquisition/Prepare validate cached handle and current receiver
arguments, including mutated fields after child waits. Invalidate/Present checks
establish intent/order and rectangle payloads; host receiver binding is deferred.

Fresh-context gpt-6.2-astra/high design/code/reference reviews identified and
closed admission, mutable Ready access, post-child retry and fixture coverage
gaps. Independent strided-row replay reproduced all188 earlier packets byte
for byte (25,121,112 bytes), including the corrected south-edge setup. The four
subsequently changed witnesses match independently computed native hashes;
the final corpus repeats them under all four fills. Public controls cover late
edge failure/rollback, pre-seeded effects, sealed access, Begin fallback/domain,
wait misuse, whole-window invalidation, external Game/Feedback updates, lazy
unanimated zoom, live nonzero entry entity, bounded/raw origin distinction and
terrain-tail repair after actual leading/trailing children.

Full Debug and Release builds pass. All101 CTests pass in both configurations
(368.91s Debug,89.64s Release). The final asset-free BridgeChainRemoval test
passes all188 native comparisons and public controls in27.15s including runner
overhead. The integration test originally failed before BridgeRemoval.h existed.
