# Airport and seaport growth composition

`SelectPortGrowth` and `UpdatePortGrowthTile` implement the selected zone8/9
branches of00429D26 through next-tile0042AC67. They compose actual special-zone
placement and airplane/helicopter/ship creation. The full staggered scan, other
remaining zone branches and live scheduling remain separate required work.

## Decisions and ownership

The selector uses signed normal building counts, independently of military
sector counts. Airport target=(countDD+countDE)/5 uses widened32-bit addition.
The priority is DD when target<=EE/4, otherwise E1 when2*E1<target, EA when
2*EA<target, E6 when E6<target, E4 when E4/2<target, E5 when E5/2<target, F6 when
F6/4<target, otherwise EE. Doubling is32-bit; all division truncates toward zero.
Airport selection has no fallback. Seaport selection compares countE0 with
F2/4, F0/4 and E3/3 to choose E0,F0,E3,F2, with fallback E3 on native acceptance0
only. The E3->E3 duplicate attempt is retained. Acceptance1 suppresses fallback
even if the placement child declined to construct a footprint.

Every port tile owns the first CRT draw. If its low two bits are zero, only
placement executes. Otherwise cached E0 in zone9 owns a second CRT draw and
calls ship creation when its low two bits are zero. Ships have no parent power
gate. Cached DD in zone8 owns a second draw; CRT%30 must be zero before the
source tile's powered0x40 flag is tested. A third draw chooses helicopter when
CRT%10<4, otherwise airplane. Airplane orientation is2 when rotation parity
differs from XBIT mask0x02, otherwise0. XBIT0x04 is independent. Actual creation
children then own their additional draws and marker/count/dirty/audio behavior.

The placement power predicate can use nearby power, unlike the aircraft gate.
Source buildings are cached before selection and placement/creation are mutually
exclusive. Upper zone bits are decoded before dispatch. Other zones are local
no-ops; this API does not replace their eventual complete scan paths.

City, SimulationState, explicit vehicle runtime, CRT, dirty geometry and effects
publish together. Validation failures roll back parent draws as well as candidate
child prefix work. Earlier source gates skip later owners/resources. The existing
child operations retain their normal-return refusal/partial-work semantics;
native acceptance0 is distinct from an API owner-validation error.

## Native reference and review

The native probe enters actual00429D26 and stops at0042AC67 with its parent frame
still active. Placement, preclear, map/count writers, power, dirty geometry,
allocation, heading, CRT and creation instructions execute unchanged. Only view
lookup/invalidation, USER32 UnionRect, CRT TLS lookup and normal sound0x205 are
host adapters. The outer corner cache is observed; its ownership remains with
the eventual complete scan. Parent stack/saved-register canaries and exact
instruction/write bounds guard execution. Literal published packets and ordered
child calls/returns agree across four stack/register fills.

The packet extends the existing66114-byte placement/CRT packet with retained
XTHG480, XTXT16384, four vehicle words, helicopter timer, ship coordinates and
sound count, for82998 bytes. C++ compares FNV32 over the whole packet plus
independent selector choices, random-stream states and effects. Native ordered
calls distinguish refused choices that can leave the same final state. No
production trace-only hook is introduced. Original executable SHA256 is
`4aa2e3a2c11cea2ceb0a2475042623bdcddbbc631d4fc874bf51fadb4fd58ff0`.

Fixtures cover every selected ID; signed/asymmetric counts and addition/doubling
widths; successful E0/F0/F2 fallbacks; duplicate E3 refusals; accepted-but-unbuilt
F0/F2; all rotation/mask combinations with contrary0x04; nearby-only/source/no
power; cached building guards; raw zone upper bits; creation limits/suppression;
and exhausted/blocked/no-water paths. Original military sector words deliberately
differ from normal counts. API controls cover late placement/fallback geometry
failure, admitted aircraft and ship missing owners, early ownerless no-ops and
unsupported coordinates.

Fresh-context gpt-6.2-astra/high design/code/reference reviews requested explicit
mask0x02 coverage, duplicate and successful F0/F2 fallback discriminators, widened
EA multiplication cases, unconditional selector-fallback assertions and native
placement argument evidence. These were applied, along with negative EE/4
division and exact helicopter cutoff remainders3/4. All786 native parent cases
repeat across four fills and match C++ packet hashes, selector choices and random
streams. The capture reaches2259 distinct instructions,68 invalidations and77
sound requests. All placement argument bindings are asserted and retained.
The780 prior packets remain byte-identical after adding the six boundary cases.
Eighteen API controls verify ownership, early no-ops and complete rollback.

The shared oracle's824 military and1472 standalone placement profiles were fully
regenerated across four fills; parsed JSON and generated headers are unchanged.
Literal port packets and native traces remain in ignored
`work/m1/port-growth-verified`; committed reference data contain hashes and
observable selector/stream/effect expectations, not original asset bytes.

Full Debug/Release application and test builds succeed. All95 CTests pass in
Debug(163.78s) and Release(38.40s). All786 port profiles and18 API controls also
pass with SC2K_DEMO_DIR empty and explicit supplied geometry/placement rules.

## Remaining M1 scope

Train/ferry creation, remaining zone0/underground maintenance, full staggered
scan, frame runtime/movement ownership, Session/MFC migration and multi-year
deterministic acceptance remain open. No scheduled phase or original table is
added here. The39-table provider is unchanged.
