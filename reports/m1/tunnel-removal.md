# Tunnel removal lifecycle

TunnelRemovalOperation implements the3F..42 route of0044A2B1 through return.
It composes entry entity dirty, both portal dirty/writer calls, line elevation
mutation, explosion geometry, presentation boundary and common removal redraw.
No lookup table or scheduled phase is added. Port-cluster/ordinary fallback
removals, full growth scan, movement, live migration and multi-year M1 acceptance
remain open.

## Native behavior

Portal byte fixes direction independently of rotation:3F west,40 north,41 east,
42 south. Initial dirty/writer0 precede XZON&0F and ALTM&03FF. Prepare occurs
unconditionally. The first explosion consumes two CRT values, choosing its
sprite and flip independently of the terminal explosion. Projection uses cached
receiver scale, current origins and ALTM ground bits0..4 even on water.

The scan advances at least once. Each owned visited ALTM loses its upper six
bits before the building byte is read. It stops at the first of any3F..42,
regardless of facing. Interior buildings/zones, XBIT, XUND, XTXT and entity/label
metadata survive this body. Terminal dirty therefore observes cleared elevation
bits, unlike the first dirty. Terminal writer0/XZON&0F and the second two-draw
explosion follow. Common postlude uses the terminal coordinate because the
native function mutates its coordinate arguments during the scan.

Cleanup, receiver invalidation and UpdateWindow/Present are unconditional.
Animation controls only Sound504 and the subsequent100ms wait. Thus even an
unanimated tunnel consumes four CRT draws and emits two sprites. Prepare's
return is ignored. Active invalidations preserve native wrapper argument0;
this does not assert the wrapper's eventual USER32 erase policy.

## Ownership and call returns

Ready provides const views; mutable working city/state/streams/runtime are
available only at Presenting/Waiting. The caller must perform actual ordered
presentation, including synchronous callbacks, before ResumeAfterPresent, then
the actual filtered100ms pump before ResumeAfterWait when requested. The pump
may dispatch zero messages. Current post-return contexts/owners feed the final
numeric redraw, separately from cached receiver scale. Host execution is a
caller precondition, not an authenticated receipt or completed MFC wiring.

Prepare effects contain the rectangle at the native callsite, before sprites
and terminal dirty expand its alias. The host uses that snapshot with this
operation's acquired bitmap/current receiver binding. Cleanup empties modeled
rasterClip before Presenting, preserves shadowMode/004B13C0 and bufferBound/
004CF650, and requests host backend scratch cleanup (004B08EC is not shadowMode).
Actual00429D06 and host SetRectEmpty execute in the native capture.

Numeric data and prior output publish only on successful steps. Invalid source
coordinates/type/zoom reject Begin. A missing terminal or unsafe native scan
read, including y128's possible contiguous alias, seals a failed operation.
Late dirty/metric/redraw failures cannot replace root owners or prior effects.
Commit replaces the exclusive root owners once, only after completion. Physical
graphics cannot roll back. XTXT/label preservation above applies through the
body; successful common redraw retains its own mutation/random contract.

The same review found missing numeric raster cleanup and deferred Prepare
snapshots in PlantRemovalOperation and BridgeRemovalOperation. Both wrappers now
clear rasterClip at Cleanup and capture the rectangle before their draws.
Separate tests failed first for each omission, then passed, including exact
main-receiver pre-frame snapshots and preserved shadow/buffer fields.

## Evidence and limits

tools/probe_win32_tunnel_removal.py pins executable SHA256
`4aa2e3a2c11cea2ceb0a2475042623bdcddbbc631d4fc874bf51fadb4fd58ff0`.
Real parent/origin/writers/CRT, tile/entity dirty, sprite dirty, cleanup and common
postlude/redraw selection execute. Graphics, active-view lookup, failed graphics
resource initialization and CRT TLS are adapters; rectangle APIs use host
USER32. Explicit post-Present/wait snapshots establish numeric call/return
composition, not real paint/timer callback parity.

All194 native profiles repeat byte for byte across four stack/register fills,
observing1027 instructions. Code/write/frame/saved-register guards and exact
portal dirty/writer PCs/coordinates reject escapes. Packets include whole planes,
counts, raster/traversal/dirty scratch, shadow/buffer state, CRT/waits, sprites and
ordered intents. C++ compares serialized FNV-1a digests, not literal binaries.
Literal packets remain ignored under work/m1/tunnel-removal; tracked references
are hashes. No extracted lookup values are embedded.

Cases0..191 vary four directions, all three cached/live zooms, rotation,
animation, endpoint IDs, entity/marker owners, height/flag patterns, seeds and
lengths1,2,5,11,33,64,126,127. Case192 proves the early special-receiver Prepare
snapshot. Case193's underground/XUND0 witness produces Prepare.top70 and body
dirty.top2; independent native timing mutations distinguish both portal ordering
errors. Nonempty initial raster scratch must clear; explicit callback snapshots
then replace it, proving resumed redraw uses current owners rather than stale
entry state. Shadow and buffer ownership remain distinct.

Fresh-context gpt-6.2-astra/high design/code/reference reviews identified and
resolved clip alias, cleanup, height-order and post-callback failure coverage
gaps. An initial trace callsite range was corrected to AD45/AEDC and AD58/AEEC;
exact incidence/coordinates are asserted for every case. Independent scalar
checks reconstructed all earlier193 ALTM planes, sprite arguments and CRT
states; independent replay of21 profiles under all four fills reproduced84
literal packets, including final cases191..193. All194 packet records reconcile
at25,740,214 bytes. Public controls cover malformed/late failures, staged owner
access, real prior Present effects, callback edits, single publication and a
successful numeric surface redraw consuming the callback-updated marker/RNG.
That success control is C++ composition evidence; the continuous native
comparison lane deliberately uses graphics resource failure.

Full Debug/Release builds pass. All102 CTests pass in both configurations
(422.94s Debug,141.83s Release). All three affected removal suites pass without
original assets in39.90s. The tunnel integration test failed first before its
header existed; separate renderer cleanup/Prepare regressions failed against
the old plant/bridge wrappers before their corrections.
