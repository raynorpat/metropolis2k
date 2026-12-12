# Airport and seaport entity creation

Driver: dev-test-driven. Execute inline under the approved M1 plan.

Goal: complete4448E9 airplane,444C3E helicopter and444D8A ship creation using
actual slot allocation, heading, CRT and entity dirty-region helpers. This
advances the remaining zone8/9 growth dependencies; the scan and movement pass
remain separate required work.

- [x] Define explicit EntityCreationRuntime with raw16-bit counters1850/54/58,
  suppression1864, DWORD helicopter timer1870 and word ship coordinatesCFF5C/60.
  No XTHG recount. Expose three creation operations; native gates are lazy,
  missing reached owners reject atomically along with CRT, maps and effects.
- [x] Capture actual native creation entries and actual allocator/heading/CRT/
  dirty children. Adapt only CRT TLS lookup, view lookup/invalidation, USER32
  UnionRect and ship asynchronous sound request41EA6F(0x205). The sound return
  is ignored and the playback path has no gameplay draw or message loop.
  Four fills/canaries/code/write guards; compare full native packets containing
  XTHG, XTXT, runtime fields, CRT, dirty bounds, invalidations and sound intent.
- [x] Add red unit/integration test AirportSeaportCreation. Cover every inbound
  side and outbound plane, full16-bit orientation versus stored lowbyte, all
  gates, marker200/201, exhausted/multiple-hole XTHG, preserved record byte11,
  signed counter extremes, ship last-edge-match and blocked last marker,
  no-water/allocation failures, dirty clipping/zoom/automatic invalidation and
  missing reached-owner/rules rollback. Implement each callback exactly.
- [x] Run native differential cases, focused and full Debug/Release tests;
  fresh adversarial design/code/reference review, evidence and owned-file commit.

Doubt:yes. Original decompiles and executable instructions are the authority.
Native sound ordering is after ship coordinates and before counter/marker;
capture that boundary state. Playback is asynchronous, though loading an uncached
WAV can read synchronously. The core reports the playback request for its host.
Aircraft source coordinates reject before out-of-owner dereference. Ship targets
are only heading operands, so all signed16 coordinates are supported. Ship
records preserve bytes8/9/11 and never call dirty geometry. Inbound aircraft may
overwrite occupied edge markers; test that and an edge/source alias explicitly.

Completed816 native profiles over four fills, with literal packet equality among
native fills and full-packet hash comparison in C++. API ownership controls and
all profiles pass asset-free. Fresh design/code/reference findings were applied;
all94 Debug/Release CTests pass. Evidence:`reports/m1/airport-seaport-creation.md`.
Parent zone8/9 composition and overall M1 acceptance remain open.
