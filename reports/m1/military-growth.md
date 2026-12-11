# Military-zone growth decisions

SelectMilitaryGrowth and UpdateMilitaryGrowthTile compose the complete zone7
branch of00429D26 through the next-tile boundary, using actual special-zone
placement. The selector is a production primitive consumed directly by the
executor; it reads the existing MISC915 special-area byte and raw sector words.
No new table, unit conversion, placement heuristic or scheduled phase is added.

## Native decisions and arithmetic

Modes2/3/4 draw once from CRT and proceed only when its low two bits are zero.
Mode5 performs no random draw and attempts F9 unless the cached tile is already
F9. Other raw bytes consume no random stream. The extracted executor skips
nonmilitary tiles; the full native scan has distinct zone8/9 and maintenance
branches that must still execute in the eventual complete owner.

Every sector word is sign-extended before arithmetic. Sums/doubles are32-bit;
division truncates toward zero. The source rules are:

| Mode | Primary selection | Fallback after native0 only |
| --- | --- | --- |
|2 | E8 when sector13/12 < sector3/4, otherwise EF | E8 |
|3 | DD when sector3/4 >= target; otherwise the priority list below | None |
|4 | E0 when sector4/4 >= sector10; otherwise F1 when sector9/4 < sector10; otherwise E3 when sector6/3 < sector10; otherwise F2 | E3 |
|5 | F9 unless existing F9 | None |

Mode3 target is `(signed sector1 + signed sector2)/5`. After rejecting DD, test
in order:2*sector11 for E2,2*sector5 for EA, sector12 for E7, sector7/2 for E4,
sector8/2 for E5, sector14/4 for F6, each strictly below target. Otherwise choose
EF. Signed extremes retain the full promoted sum/double, not a narrowed16-bit
intermediate. No counts are clamped or interpreted as physical facility units.

Native child return1 suppresses fallback even when its building helper refused
construction. This matters for consistent zone7 maps: generic placement refuses
zone7 before metadata/geometry, but the special parent can accept after flag/
zone changes. DD/F9 and pier DF mutations still execute. Consequently military
cases produce no dirty-geometry call or invalidation; the oracle verifies this
invariant. The standalone placement corpus retains its separate geometry scope.

## Ownership and failure

The executor checks the owned tile, then admission, then selection/resources in
source order. It stages city, simulation, CRT and dirty owners together. Failed
resources or unsafe suboperations preserve the original effects and streams,
including a CRT draw consumed before a rejected child. Late F9 failure after
nine building/pipe writes rolls back neighbouring tiles, normal/sector/pipe
counts and runtime, not just the selected tile. Successful native refusal keeps
the actual parent's partial-work behavior. Identical invalidation intents are
aggregated, although none are reached by these military paths.

## Native and regression evidence

`tools/probe_win32_military_growth.py` pins executable SHA256
`4aa2e3a2c11cea2ceb0a2475042623bdcddbbc631d4fc874bf51fadb4fd58ff0`.
It starts at actual00429D26, executes all numeric placement/CRT children, and
stops at0042AC67 with the active frame and saved-register words verified. The
entry's corner-mask global write is allowed as outer-scan setup; it is not
silently assigned to the extracted tile helper. TLS/view lookups are explicit
adapters without numeric stubs; the reused USER32 adapter is reached only by
the separate standalone placement scope. Write/code/adapter bounds remain
guarded. Native child IDs are decoded as formal low words; returns are observed
at their actual caller continuations.

The824 profiles repeat over four stack fills/register canaries and compare
literal66114-byte gameplay/CRT/runtime packets, selected child calls and returns.
The32 count patterns cover signed thresholds, equality, priority and extreme
sums/doubles. Additional CRT seeds cover all low-bit outcomes and zero. An
asymmetric mode3 case with counts(-11,7,-4) and XZON=A7 chooses EF: doubling either
input or flooring the negative sum changes the native choice. It also verifies
low-nibble military admission rather than raw-byte equality. Existing-F9,
accepted-without-footprint and actual fallback outcomes are included.

The C++ harness independently constructs inputs, compares each output packet's
32-bit FNV-1a hash and stream state, and tests the production selector against observed native IDs where
the admission gate reached a child. Thirteen explicit controls cover no-op and
missing-resource paths, four coordinate bounds and late whole-owner rollback.
The entire numeric corpus runs without original assets using explicit supplied
test rules; configured providers are checked rather than silently skipped.

The reused placement capture has an explicit parent mode, leaving its default
standalone behavior intact. All1472 standalone profiles were regenerated across
four fills: per-profile packet hashes and call traces, the total visited
instruction count and the generated header remain identical. Test setup/snapshot
code is shared without production tracing
hooks. The standalone evidence still covers actual dirty/entity composition;
military evidence does not claim to reach it.

## Verification and remaining work

Final reviewed824-profile capture and asset-free checks pass, including the
standalone1472-profile regression corpus. All92 Debug CTests pass in158.40s and
all92 Release CTests pass in36.88s, including rendering and launch smoke tests.
Syntax/whitespace and fresh-context design/code/reference reviews pass after
the asymmetric-count/environment fixture corrections and late rollback checks.
No resource extractor or original39-table provider changed.
Remaining zone0/entity/zone8/9/underground paths, full staggered scan composition,
live Session/MFC migration and multi-year M1 acceptance remain open.
