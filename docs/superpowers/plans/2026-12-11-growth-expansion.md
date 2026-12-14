# Growth expansion and candidate selection

Parent:M1-37/38 and2026-12-11-growth-building-mutation.md. Driver:dev-test-driven.

Implement complete0042C26A candidate eligibility,0042C151 anchored2×2 splitting
and0042B8C7 expansion through the actual renewal/count-aware mutation helpers.
No conventional occupancy/road heuristic replaces the source's fixed masks/order.

1. Native capture covers the pure candidate predicate with byte IDs, height/zone/
   signed threshold/bounds controls, then complete expansion/splitting, actual
   renewal, tile writer and CRT. Only TLS supplies a pointer. Guard code/writes/
   return/stack and compare complete mutable maps/counts/stream packets across
   independent fills. Source coordinates and maps must distinguish wrong cells.
2. Red candidate test, then implement native height-low5/raw-zone/ceiling rules
   and the exact road/rail exclusions. Rejecting candidates consumes no random.
3. Red anchored splitting test, then implement marker/rotation-to-origin mapping,
   signed coordinate wraps and four ordered class1/sector4 renewals. Rotation uses
   low2 bits here. Undefined native marker nibbles reject atomically, not guessed.
4. Red expansion tests, then implement source class0→1 and2→3 paths and class1's
   eight-bit neighbourhood with its four fixed placement priorities. Class3 tries
   four3×3 anchors, checks only eight perimeter tiles, then the four source road
   corner patterns. It splits reached live perimeter buildings>8B in order and
   performs final class4/sector3 renewal. Recheck live IDs after each split.
5. Preserve actual-use validation: rejected candidates/unknown classes require no
   rules/RNG; accepted edge no-ops still draw. Final renewal margins can reject
   placement after earlier splitting succeeds, and that private work must commit
   on a successful no-op. Any actual validation failure rolls back the whole call.
   Classes1/3 read origin ALTM before eligibility, and splitting immediately reads
   origin XZON: invalid origins on these paths reject atomically. Classes0/2 still
   reach renewal at invalid coordinates; unknown classes return before map reads.
6. Configured provider assertions, asset-free controls, fresh-context adversarial
   reviews, native/focused/full Debug/Release checks, evidence and commit.

Use the existing BuildingMutation private owners/renewal to compose without
publishing intermediate root changes. No new game-asset table is required. The
larger scan's RCI demand weights, maintenance and runtime scratch remain separate
work before growth3..18 is enabled; full-M1 live/headless acceptance remains open.

Implemented: all three kernels, actual child renewal composition and atomic error
handling.1104 pure cases/1096 mutation profiles/four fills cover selection ties,
field and ceiling boundaries, all perimeter slots, live reads and split order.
Native fills compare complete packet bytes; C++ uses packet references and draws.
17 controls and pure predicates run asset-free. Code/reference review corrections
and verification are in reports/m1/growth-expansion.md. Next: source class/state
weights and scan accounting, maintenance, then full staggered scan scheduling.
