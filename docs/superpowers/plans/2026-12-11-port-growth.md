# Airport/seaport growth composition

Driver: dev-test-driven. Execute inline under the approved M1 plan.

Goal: complete the zone8/9 branches of00429D26 through next-tile0042AC67,
composing special-zone placement and actual airplane/helicopter/ship creation.

- [x] Capture actual parent entry and children over four stack/register fills.
  Extend the existing special-placement oracle only for explicit port-parent
  fixtures; unchanged standalone/military captures must retain their packets.
  Include normal signed building counts, cached old building, CRT state, dirty
  geometry, XTHG/XTXT, vehicle runtime, ordered placement choices/returns and
  creation arguments/effects. Retain native sound ordering validation.
- [x] Add red PortGrowth integration tests and production selector primitive.
  Airport selection uses (DD+DE)/5 then EE/4, E1*2, EA*2, E6, E4/2, E5/2, F6/4
  thresholds. Seaport selection uses E0 versus F2/4, F0/4 and E3/3, falling back
  to E3 only on native return0. Signed division truncates toward zero.
- [x] Implement the full tile executor. First CRT&3==0 selects placement only.
  Otherwise cached E0 may pass a second CRT&3 gate and call ship creation;
  cached DD may pass second CRT%30 then power0x40, draw CRT%10 to choose heli
  (<4) or plane, whose orientation0/2 uses rotation parity XOR XBIT mask0x02.
  Compose all actual child draws and lazy owners; any validation error rolls
  back city/state/vehicles/CRT/dirty/effects together. Other zones are no-ops.
- [x] Check all selector branches, accepted-but-unbuilt fallback suppression,
  source admission ordering, cached tile conditions, both power/rotation bits,
  exhausted/suppressed creation, raw zone upper bits, negative/asymmetric count
  arithmetic and late geometry rollback. Compare native packet hashes plus
  independent production selector/stream assertions, also asset-free.
- [x] Fresh design/code/reference review, full Debug/Release regression,
  standalone oracle stability, evidence/main M1 tracking and owned-file commit.

Doubt:yes. No new table or scheduled phase is introduced. Full staggered scan,
train/ferry/other remaining branches, frame runtime/movement, live migration
and multi-year M1 acceptance remain required after this composition.

Completed786 native parent profiles across four fills with full packet equality
among native fills, selected/ordered child arguments and acceptance, C++ whole-
packet hashes and independent selector/stream/effect assertions. Eighteen API
controls and the complete corpus pass asset-free. All95 Debug/Release CTests
pass. The824 military and1472 standalone native regressions are unchanged.
Evidence:`reports/m1/port-growth.md`. Overall M1 acceptance remains open.
