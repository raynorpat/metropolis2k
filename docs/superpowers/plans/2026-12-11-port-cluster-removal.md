# Port-cluster removal

Driver: dev-test-driven, inline under approved M1. Doubt:yes.

Implement DD/DE airport and DF/E0 seaport cluster routes of0044A2B1 through
return. No table or scheduled phase is added. Ordinary fallback remains open.

- [x] Capture actual parent/origin, bounded queue helpers, writer, CRT, entry/
  sprite/tile dirty, Cleanup and common redraw resource-failure lane. Graphics,
  view/TLS/resource outcomes and explicit post-Present/wait snapshots are host
  boundaries, not real paint/timer parity. Four fills, guarded code/writes/frame,
  literal state/request/ordered-write-intent packets and independent replay.
  Exercise both families, mixed IDs, duplicates, capacity overflow, nonzero
  entities/metadata/terrain/water flags, cached/live scale and safe/unsafe edges.
- [x] Write red PortClusterRemoval integration test. Begin caches original
  family and resolved footprint size; size2 inputs whose bridge classifier
  signed low word exceeds12 belong to the earlier chain route and reject here.
  Start traversal at the original click, not resolved origin. Seed initialization
  alone resets head/tail. Each push writes X, advances tail,
  writes Y, then advances head on collision; capacity511 in512 slots. Pop decrements
  tail (LIFO). No visited set or deduplication: every pop mutates/draws again.
- [x] Implement private-owner operation. Every airport pop draws CRT once for
  rubble1..4 even on nonzero XTER/water or repeated visits. Seaport writes0 with
  no replacement draw. Writer precedes XZON&0F/XBIT&3D. Animated sprites add two
  CRT draws per pop; airport uses ground height, seaport current water-bit choice.
  Neighbors are checked/pushed west,east,north,south by current family membership.
  Preserve native south guard x<127 rather than y<127: x127 can skip valid south
  neighbors, while x<127,y127 reaches unsafe y128 and must fail explicitly.
- [x] Animation-only Prepare (early rectangle snapshot), draw loop, Cleanup/
  empty raster clip, invalidate/Present, then Sound504/100ms filtered pump and
  fresh-context common redraw. Use explicit Presenting and Waiting returns;
  unanimated has no body presentation or sound/wait but common redraw can draw.
  Root owners publish once after completion; Ready is read-only, callbacks use
  private Presenting/Waiting owners; failures preserve root/prior effects.
  Metadata survives body only; common redraw owns its separate mutations.
  Postlude uses original input coordinates and cached entry size, even after a
  moved origin or callback edits. Test moved size2 origins and signed classifier
  -1 versus bridge13..16. Entry entity-dirty precedes classifier selection.
- [x] Independent code/reference review, focused/asset-free/full Debug/Release
  checks, evidence/main M1 updates and owned-file commit.

Bitmap/receiver binding, actual presentation/synchronous callbacks and the real
filtered100ms pump (possibly zero dispatched messages) are caller preconditions.
No caller may replace the bounded native traversal with BFS or normal flood fill.
Ordinary general removal, remaining maintenance/full growth scan, frame movement,
live migration and multi-year M1 acceptance remain required.
