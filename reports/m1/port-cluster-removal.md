# Port-cluster removal lifecycle

Follow-up: unified dispatch closes native size0 admission; four full native
profiles extend this report's historical98-case corpus to102. See
[dispatch evidence](removal-dispatch.md) for the updated packet SHA and checks.

PortClusterRemovalOperation implements the DD/DE airport and DF/E0 seaport
routes of0044A2B1 through return. It composes actual origin/classifier, entry
entity dirty, bounded traversal, tile/count writes, CRT, sprite dirty geometry,
presentation/wait returns and common redraw. No table or scheduled phase is
added. Ordinary fallback removal, remaining growth maintenance/full staggered
scan, frame movement, live Session/MFC migration and multi-year M1 acceptance
remain open.

## Traversal and mutation

The seed helper resets head/tail once and queues the original click. Neighbor
pushes use a512-slot ring with511 retained entries. Each pop decrements tail:
this is LIFO, with the oldest pending entry discarded on collision. There is
no visited set. Every queued duplicate is processed again even after another
pop has replaced its building. Eligibility is checked only when pushing current
west/east/north/south neighbors, accepting either ID in the original family.
The south guard deliberately tests X<127, not Y<127. X127 can therefore leave
valid south neighbors untouched; an X<127,Y127 read fails explicitly rather than
aliasing the next column or silently repairing the native condition.

Every airport pop consumes one CRT value and writes rubble1..4, independent of
terrain, water flags or duplicate visits. Seaports write0 without a replacement
draw. ReplaceBuildingTile runs before XZON&0F and XBIT&3D, preserving its separate
zone7 sector-count mapping, signed16 wrapping and decrement/increment order.
Body terrain/elevation, underground, labels, XTXT and entity slots survive.
Successful common redraw retains its own metadata/random mutation contract.

Animated pops consume another two CRT values for sprite392+500*cachedZoom+
(draw&3) and flip. Airport elevation always uses ALTM ground bits0..4. Seaport
elevation selects current XBIT04 water bits5..9 after masking. Cached receiver
scale, current origin and active-view dirty width remain distinct. There are
no per-pop TileDirty calls or waits.

Entry origin/size are resolved before entity dirty; size2 then performs the
signed low-word bridge test at(resolvedX,resolvedY-1). Results above12 belong
to the earlier bridge-chain route and reject this API; -1 admits a port. The
queue and final redraw use the original click. Redraw also uses the cached
entry size, even if the origin moved or callbacks changed buildings. Size1
origin resolution does not read rotation; its removal path accepts a raw saved
rotation until a later reached helper actually requires that input.

## Host boundaries and failure

Bitmap acquisition and entry entity dirty occur even when unanimated. Only
animation requests Prepare, sprites, Cleanup, receiver invalidate and Present.
Prepare snapshots the early rectangle, including the special main receiver's
dirty alias. Its return is ignored; draw requests do not imply painted pixels.
Final receiver invalidation uses the expanded dirty rectangle, or null for the
main receiver. Sprite invalidations target the current active receiver with
null rectangle/wrapper argument0; final invalidation uses original receiver/
wrapper argument1. These arguments do not assert eventual USER32 erase policy.

Cleanup empties numeric rasterClip and requests backend004B08EC scratch cleanup;
that scratch is graphics-adapter owned, distinct from shadowMode/004B13C0.
shadowMode and bufferBound/004CF650 survive Cleanup. The native capture executes
actual00429D06 and host SetRectEmpty before Present. The explicit Presenting
return requires actual presentation and synchronous callbacks, followed by
Sound504 and a Waiting return for the actual100ms filtered pump (possibly zero
messages). Current post-return environments/private owners feed final redraw.
Unanimated execution skips those body host boundaries and runs common redraw
directly, which can itself draw and consume randomness.

Ready exposes const owners only. Mutable callback owners exist at Presenting/
Waiting; references expire across Advance/resume/Commit. Failed steps retain
root owners and preceding effects; exceptions seal the private operation before
propagating. Commit publishes once after completion. Host binding/execution and
exclusive root ownership are caller preconditions. Physical graphics cannot
roll back. This core does not complete live MFC wiring or prove paint/timer
callback parity.

## Native evidence

`tools/probe_win32_port_cluster_removal.py` pins executable SHA256
4aa2e3a2c11cea2ceb0a2475042623bdcddbbc631d4fc874bf51fadb4fd58ff0.
It supplies explicit synthetic size/corner tables to both implementations;
no extracted lookup values are tracked. Actual parent, origin/classifier,
queue, writer, CRT, entity/tile/sprite dirty, Cleanup and common redraw numeric
selection execute. Graphics, active view/TLS and resource-initialization failure
are adapters; post-Present/wait snapshots test numeric call/return composition.
Code/write/frame guards and four fills(00,5A,A5,FF) require literal packet repeat.

98 profiles execute1,453 unique instructions. Captured packets total14,464,958
bytes, SHA256 cbf3fec0119bb6c16b978dbaa6f44b1d417764ce552a6f4ed63e61f410cf0aab.
They cover both mixed-ID families, zooms0..2, animated/unanimated paths, nonzero
terrain/metadata/entities/counters, sizes1..4, moved origins, asymmetric water/
ground and cached/live scales, callback edits, east-edge skips, and animated
main-receiver aliasing. The corpus has26,666 pops,12,452 duplicate pops,432 drops,
40,025 CRT calls and50 waits. A32x32 pressure case visits1,024 distinct tiles in
1,949 pops, with925 duplicates and36 drops. Probe max_queue512 records attempted
pre-eviction demand; maximum retained occupancy is511.

Independent gpt-6.2-astra/high design, code and reference reviews found queue/
postlude contract omissions, missing animated main witnesses, premature size1
rotation validation and exception retry exposure; all were addressed. Reference
review compared every reconstructed packet byte to native, independently derived
all pop/duplicate/drop counts, sprite requests and53,332 ordered counter writes,
and replayed six profiles over all four fills(24 fresh native executions).
Case54's tenth pop re-visits(16,18), writing count[0] first32772 then32773,
restoring its pre-pop value. Net count differences alone would miss those writes.
Case33 resolves(17,18), size2, reads signed classifier-1 and still seeds(17,17);
its20 postlude dirty calls use original coordinates. Case45 resolves(17,20),
size4, with48 original-click postlude calls. Both main profiles preserve early
Prepare[0,-1000,0,0] and null final receiver rectangles.

The integration test first failed to compile without the API, then passed its
core behavior controls. The savedrotation65535 regression failed before its
fix and now reaches Presenting. Initial synthetic terrain IDs beyond71 exposed
a fixture error; the final corpus uses valid nonzero terrain0..71. Additional
controls cover unsafe south reads, wrong routes/types/zoom, sealed owners,
single publication, callback edits, post-callback failure and successful numeric
surface redraw with a fresh marker and all three random streams changed.

## Verification

All103 Debug and Release CTests pass. Debug ran the102 existing regressions
(323.14s) and the final new port suite(12.36s) separately. Release ran all103
together(55.43s). The complete new suite also passes in the asset-free Debug
build(11.03s). Both full builds completed successfully. Python syntax checking
and eight additional four-fill replays pass after removing unreachable copied
fixture branches. No unrelated files were changed by this increment.
