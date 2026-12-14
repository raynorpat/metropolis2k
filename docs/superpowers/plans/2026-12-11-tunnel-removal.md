# Tunnel removal lifecycle

Driver: dev-test-driven, inline under approved M1. Doubt:yes.

Implement the complete3F..42 tunnel route of0044A2B1 through return, reusing
tile/entity dirty, building writer and common removal redraw. Other general
removal branches remain separate. No table or scheduled phase is added.

- [x] Capture original parent entry with real origin, entry/entity/tile dirty,
  writers, CRT/sprite dirty and common postlude/redraw selection. Graphics,
  active view, CRT TLS and failed resource setup are adapters; rectangle APIs
  use host USER32. Four fills, code/write/frame/register guards, whole map/count/
  RNG/runtime packets and ordered graphics/helper trace. Explicit post-Present
  and post-wait snapshots test host reentry lifetimes without claiming paint or
  timer callback parity. Vary four directions, terminal ID independent of facing,
  lengths/edges, zooms, markers/entities, rotations, ground/water/heights and seeds.
- [x] Write red TunnelRemoval integration test before implementation. Directions
  3F=(-1,0),40=(0,-1),41=(1,0),42=(0,1), independent of rotation. First dirty and
  writer0 precede XZON&0F and ALTM&03FF. Prepare and first two-draw explosion
  always occur. Scan advances at least once, clears each owned ALTM&03FF before
  reading XBLD, and stops at the first of ANY3F..42. Interiors otherwise survive.
- [x] Implement private-owner TunnelRemovalOperation. Terminal dirty occurs
  after scan's ALTM clear, then writer0/XZON&0F and another independent two-draw
  explosion. Both use cached receiver scale and source ground-height bits0..4,
  not water height; XBIT, XUND, XTXT/metadata and interior buildings/zones retain
  their values through Presenting (common redraw has its own mutation contract).
  Capture the Prepare rectangle before sprites/terminal dirty change its alias.
  Cleanup empties modeled rasterClip, leaving shadowMode/4B13C0 and bufferBound/
  4CF650 unchanged; backend4B08EC is adapter-owned scratch. Add failing regressions
  and fix missing raster cleanup in the existing plant/bridge wrapper owners.
  Cleanup/receiver invalidate/Present are unconditional, as are
  all four CRT draws. Source modifies its input-coordinate locals, so common
  postlude uses the terminal coordinate, not the original click.
- [x] Add explicit Presenting boundary before any later numeric redraw; actual
  presentation and synchronous callbacks must complete before ResumeAfterPresent.
  Only animation requests Sound504 then100ms Wait. ResumeAfterWait requires the
  actual filtered100ms pump (which may dispatch zero messages). Both returns use current environment/working owners, distinct
  from cached scale. Ready is read-only; mutable access at Presenting/Waiting
  only. Errors seal private state, preserve root/prior effects; Commit is single
  use after completion. Reject unsafe native scan reads, not fabricated portals.
- [x] Independent code/reference review, focused/asset-free/full Debug/Release
  checks, evidence/main M1 update and owned-file commit.

Adapters own acquired bitmap/current receiver binding and actual presentation/
timer execution. Headless snapshots prove numeric call/return composition only.
Port clusters, ordinary fallback removal, remaining growth/full scan, movement,
live MFC migration and multi-year M1 acceptance remain open.
