# Growth metadata occupancy maintenance

Driver: dev-test-driven. Execute inline under the approved M1 plan.

Goal: complete the zone0 FB..FE metadata branch of00429D26 through0042AC67.

- [x] Capture actual parent entry over four fills, including its Feedback(128)
  prefix and real integer arithmetic. Only active-view lookup is adapted. Guard
  code/writes/parent frame; capture all1200 XMIC bytes and feedback plus native
  record writes. Exercise512 map bucket triples ×4 source power/water states,
  eligibility boundaries, raw flag/marker/type values and asymmetric/edge coords.
- [x] Add red GrowthMetadata tests. Current XBLD must be FB..FE in zone0 with
  XZON upper nibble80; marker51..200 maps to XMIC slot(marker-51), whose type
  must independently be FB..FE. Type equality is not required; slot0 is allowed.
  Update byte1 only:12+(XVAL>>5)-(XCRM>>5)-(XPLT>>5), divide by2 for missing
  source power0x40, again for missing source water0x10, then clamp0..12.
- [x] Implement the complete tile API. Own one Feedback(128) draw for these
  IDs regardless of draw result or later admission. No Game/CRT, dirty/audio,
  table or scheduling effect. Nonzero zones/IDs<1D no-op before draws; other
  zone0 IDs reject because their maintenance belongs to separate branches.
  Validate optional XTXT, XMIC and coarse maps only when reached, preserving
  metadata/random on errors. Preserve every other record/map/city byte.
- [x] Verify independent source/record types, marker200/201, wrong anchor bits,
  map rounding/stride, upper buckets and low5 bits, clamp-after-service halves,
  unrelated XBIT bits, lazy owners and failed-call output/identity preservation.
- [x] Fresh adversarial design/code/reference review, full Debug/Release and
  asset-free checks, evidence/main M1 update and owned-file commit.

Doubt:yes. No new lookup table or scheduled phase. Highway/tunnel/general
removal, other underground maintenance, full staggered scan, frame movement,
live Session/MFC migration and multi-year M1 acceptance remain required.
