# Combined statistics contract:0045AD35 (phase2)

Target Win95 demo SHA-256:
`4aa2e3a2c11cea2ceb0a2475042623bdcddbbc631d4fc874bf51fadb4fd58ff0`.
All952 instructions/3442 bytes of0045AD35 and319/716 of spread0045BE68
match the pinned PE. The complete oracle executes both, point addition0045BE03,
and the original no-op yield RET. No calls, tables or maps are substituted and
no RNG is called. This is phase2 map work; it does not recover phase21 census,
people/jobs totals, traffic routing, finance or building evolution.

## Tables and outputs

| Input table | Consumed range | SHA-256 |
|---|---|---|
|Building pollution004D14B8|144 unsigned bytes, IDs70..FF|2a4be0498debbcb6b3d5fbe842c647bb21cbea10a05b76895b892627c762df04|
|Building density004D1548|86 unsigned bytes, IDs70..C5|0c84d51e2f6325ff41f2722f71c64e9d688e6c80c96c9fa1835416e14bb073f1|
|Land-value state004CF390|144 unsigned bytes, IDs70..FF|f67a6328e6be30b4f23a6778e6036d1612323697afbab43fa78911104dddb4bd|

Land value's first86 state bytes overlap the existing zone-state table, but
the native lookup has no C5 upper bound. Preserve the wider read domain without
inventing zone definitions for facilities. Hash-pinned generation and provenance
extend the existing ignored table provider; no extracted arrays are committed.

Native output scalars: pollution total004B5510:u32, value total004B3040:u32,
crime total004B4054:u32; centre004B4058/004B405C:u16 and active tiles004B1FB4:u16.
Their existing owners are state.statistics, state.viewport.centreX/Y, and
state.utilities.activeTiles. The pass writes XBIT08, XPLT/XVAL/XCRM64,
XPLC/XFIR/XPOP/XROG32 and shared signed16 scratch. It reads but never writes
XBLD/XZON/XTER/XTRF. Raw MISC stays the saved input snapshot.

## Ordered native stages

1. **Pollution source scratch:** For each64-cell, assign—not accumulate—old XPLT
   plus XTRF/5 plus the pollution byte for each of its four2x2 building samples
   at least70. ID5 contributes200 independently. Store as signed16 in Coarse64.
2. **Pollution output:** Centre weight2 plus existing orthogonal neighbours,
   clipped at64. Divisor starts at signed16(water predicate minus pollution
   industry modifier plus4, plus1 for policy80000), clamped to at least1, then
   increments as signed16 for each neighbour. Signed division truncates toward
   zero. Clamp only above255 before byte storage; preserve native byte conversion
   and signed contribution added modulo2^32 to the raw uint32 total. The extreme loaded modifier
   case deliberately exercises divisor-word wrapping rather than a guessed range.
3. **Building seed/centre:** Scan all128 tiles. For IDs at least70 set that
   Full128 scratch word to40, clear its XBIT08, and accumulate coordinate sums.
   Count starts at1. Half-centre is unsigned `sum/(2*(eligibleCount+1))`;
   stored tile centres are twice those half coordinates. This deliberate bias
   and even-coordinate quantization are part of the contract.
4. **Terrain support:** Run the already recovered accumulation, without utilities.
   It adds into Primary32/Secondary32, sets08 at half tile coordinates in the
  128-wide XBIT plane, and resets/recomputes active count.
5. **Land value:** Produce XVAL64 only where XBIT08 at tile-plane coordinates
   (coarseX,coarseY) is set; otherwise zero. Select zone nibble at tile(2x,2y),
   falling back to diagonal(2x+1,2y+1) only when the first nibble is zero.
   Read previous XCRM and XPOP, newly computed XPLT, and stable terrain scratch.
6. **Coverage/density scan:** Clear XPLC/XFIR and Primary32 scratch. Scan tile
   coordinates1..126 only. Zone IDs70..C5 add table density weight per tile and
   policy coverage. IDs at leastC6 add2, except FB..FE add12. Below70 adds none.
   Police D2/fire D3 sources additionally require XZON80; they use native powered
   funding strength and the ordered bounded stencil. No general anchor or
   footprint validation is substituted.
7. **Density/change:** XPOP is Primary32*4, capped above255. Read old XPOP before
   replacing it. XROG is signed-truncated `((new-old)*8+128 + oldXROG*7)/8`,
   with the native signed16 intermediate before addition and final0..255 clamp.
   These are density/change scores, not asserted physical population counts.
8. **Crime source/output:** Assign every Coarse64 scratch word from new
   XPOP[x/2,y/2] minus new XVAL/4 minus new XPLC/2, plus16 for policy4; assign
   zero when its XBIT08 gate is clear. Smooth centre weight1 plus valid clipped
   orthogonal neighbours, signed division, clamp0..255, and sum new XCRM.

Scratch views retain their previously recovered128-word physical stride.
Industrial land-value neighbourhoods deliberately mix views: centre/horizontal
samples use Secondary32, vertical samples use Primary32. Other zone classes
sample Primary32 exclusively. Final Coarse64 is crime scratch; unused full-map
cells preserve their seed unless the building-seed stage wrote40. A scratch-only
case proves final city maps can match while the full scratch output differs.
This is not permission to erase scratch initialization requirements before the
first phase2, especially for a city loaded at phase10.

## Land-value arithmetic

Let A be the clipped orthogonal scratch average (centre weight1), D the Manhattan
distance from the biased half-centre to the64-cell, P new pollution, C old crime,
and N old32-cell density. Every division is signed truncation toward zero.

* Zone3/4: `A + max(0,64-D) - P/4 - C/3 + N/3`.
* Zone5/6: mixed-view A; add21 for zone6, then `max(0,(64-D)/4) - P/16 - C/4`.
* All other nibbles: add21 if N<64, then `max(0,(64-D)/2) - P/5 - C/3`.

If the primary tile ID is at least70 and its wider state-table byte equals2,
replace value with `value - value/2`, then clamp0..255 and accumulate. The
scratch carried from pollution production also enters terrain support: traffic
can therefore affect value through more than the explicit pollution penalty.
Do not impose an assumed monotonic desirability model on these native results.

## Coverage arithmetic and order

Reuse the recovered funding conversions: police `(modifier+5)*rate/2`, fire
`5*rate/2`, native low32 multiplication, signed16 narrowing and another signed
halving when unpowered. Per eligible zone tile, policy800 adds2 police and
policy10 adds2 fire only while that cell is below254. These additions interleave
with station scans in x-outer/y-inner order; saturation and negative contributions
make scan order observable.

Spread0045BE68 writes37 distinct positions: centre strength; four orthogonal
neighbours at4/5 strength; four diagonals at3/4 of that; twelve offsets at2/3
of the preceding strength (one coordinate±2, the other -1..1); then sixteen at
half that (one coordinate±3 and the other -1..1, plus four±2/±2 corners).
Round/narrow at each native stage. Point addition clips outside0..31, narrows
existing byte plus contribution to signed16, then clamps0..255. A generic wide
saturating add would be wrong for overflowed loaded strengths. Coverage always
starts cleared, so removed/zero-funded stations cannot retain stale service.

## Native corpus and reproduction

```powershell
python tools/probe_win32_statistics.py --exe work/win95/simdemo.exe --out work/m1/statistics-native
python tools/probe_win32_statistics.py --exe work/win95/simdemo.exe --out work/m1/statistics-repeat-native --case 1 --case 5 --passes 2
```

The effective36 single-pass cases combine the original0..7 capture, isolated8..33
capture and corrected/follow-up16/34/35 capture. The initial isolated16 was a
duplicate input because gradient stations were already unpowered; it is
superseded by the sparse powered-station case16. Case34 shifts building IDs by1
to exercise odd IDs at the land-value even-tile sample points. Case35 changes
only scratch. Cases8..15 isolate each policy, divisor input and selected funding;
16/17 isolate power/marker eligibility;18..23 isolate prior layers;24/25 are
separated traffic/pollution impulses;26..28 isolate fresh water/service/terrain;
29..32 isolate zone classes and33 exercises diagonal fallback.

Inputs pack all PLANES in declared order, full scratch, and little-endian
`<IhHiih>` policy, pollution modifier, water predicate, police/fire rates and
police modifier. Execution count is separate manifest configuration (one or two
passes over the same evolving state, never reset between those passes).
Output is65554 bytes: the declared18 scalar bytes,32768 scratch bytes, then
XBIT/XPLT/XVAL/XCRM/XPLC/XFIR/XPOP/XROG. FNV-1a32 covers all bytes; plane hashes
are additionally recorded. Every effective single-pass binary length, complete
hash, plane hash and input SHA-256 was recomputed. Full native results are local
ignored evidence, not a committed dump or a claim of full-city monthly parity.

Independent source review established the required signed arithmetic, buffered
versions and industrial view asymmetry. Phase21 occupancy/jobs and the complete
M1-21 census contract remain open, as do traffic routing and whole-year evolution.

## Raw demo-map reference and reconstruction

Case36 reads the hash-pinned supplied DEMOCITY.SC2
(`9c4c6e3698c6c3754c8add96bceb9514f6ae03da77475b07d6c27ab59fe42da4`),
uses its raw decoded planes and relevant MISC inputs with an explicit zero
scratch seed, and executes one complete statistics refresh. Native and C++
full output FNV is7BF32FB8: pollution9502, value40523, crime2257, centre(68,56),
active1156. This is an equivalent-input saved-map refresh, not the native
loader's utility-mutated initial state or a whole simulated demo month.

The C++ implementation matches all37 single-pass full outputs, plus consecutive
refresh hashes3E61C6DA (case1) and D1377CD6 (case5). Repeat executions retain
updated layers and scratch, rather than restarting fixtures. Coverage and density
are separate internal scans with disjoint outputs/read dependencies and no RNG;
coverage itself preserves the observable policy/station scan ordering. Research
and fresh independent arithmetic/integration reviews found no actionable defect.
The three new tables first failed extractor tests, then passed all13 extractor
checks; their arrays remain ignored generated assets. The first C++ API build
failed before implementation, then the full reference corpus passed. A session
integration test failed while phase2 was unsupported, then passed after actual
phase2 dispatch, checking committed map/scalar changes and unchanged RNG.

Five pre-capture controls reject wrong executable identity, output outside work/m1,
and executable aliases at JSON/first/last binary targets, preserving source bytes.
A missing-plane rejection preserves the previously published statistics and scratch.
M1-22/26/27/28/29 use this shared native pipeline/fixture corpus; density map work
is the phase2 slice of M1-21/23, whose phase21 scalar census/jobs work remains open.

## Single-pass native output ledger

| Case | Pollution sum | Value sum | Crime sum | Station calls | Full FNV-1a32 |
|---|---:|---:|---:|---:|---|
| 0 | 0 | 0 | 0 | 0 | 656D3B8D |
| 1 | 445492 | 534527 | 190630 | 123 | 3EADD873 |
| 2 | 400740 | 540862 | 217874 | 123 | 30E57601 |
| 3 | 744025 | 491733 | 8316 | 123 | 751F0A94 |
| 4 | 0 | 595053 | 179502 | 123 | 42AB429B |
| 5 | 133 | 1119 | 0 | 3 | 2122ED78 |
| 6 | 133 | 1119 | 0 | 3 | 02E60D65 |
| 7 | 400740 | 540862 | 261922 | 123 | 2E970FF2 |
| 8 | 400740 | 540862 | 189401 | 123 | C627AD7B |
| 9 | 445492 | 534527 | 172444 | 123 | 36EE3BBF |
| 10 | 445492 | 534527 | 190630 | 123 | C32495FF |
| 11 | 445492 | 534527 | 238737 | 123 | 5FC04847 |
| 12 | 502134 | 526339 | 192260 | 123 | 7186A551 |
| 13 | 502134 | 526339 | 192260 | 123 | 7186A551 |
| 14 | 445492 | 534527 | 229788 | 123 | 01DF60D5 |
| 15 | 445492 | 534527 | 190630 | 123 | 3B76DAB2 |
| 16 | 133 | 1119 | 0 | 3 | 7ED3E904 |
| 17 | 445492 | 534527 | 190630 | 62 | 3B76DAB2 |
| 18 | 377351 | 507429 | 194818 | 123 | 98C6CACE |
| 19 | 99097 | 282843 | 230963 | 123 | 3ACCB248 |
| 20 | 445492 | 667552 | 171287 | 123 | 1676AD66 |
| 21 | 445492 | 548614 | 187744 | 123 | F77C194D |
| 22 | 445492 | 534527 | 190630 | 123 | 3EADD873 |
| 23 | 445492 | 534527 | 190630 | 123 | 93AB15FD |
| 24 | 31 | 0 | 0 | 0 | 7A3D0F77 |
| 25 | 168 | 0 | 0 | 0 | 4490A81D |
| 26 | 133 | 1120 | 0 | 3 | 0059F0FA |
| 27 | 133 | 1120 | 0 | 3 | F26F84A6 |
| 28 | 133 | 1121 | 0 | 3 | 16C3FF28 |
| 29 | 445492 | 552042 | 188230 | 123 | E75A0A1E |
| 30 | 445492 | 636143 | 174811 | 123 | 18908071 |
| 31 | 445492 | 657097 | 170886 | 123 | ED274852 |
| 32 | 445492 | 510855 | 195855 | 123 | 856A7B45 |
| 33 | 133 | 1226 | 0 | 3 | 5CED0D8D |
| 34 | 445337 | 537925 | 190275 | 125 | 20C4CCCD |
| 35 | 445492 | 534527 | 190630 | 123 | 7A876FD6 |
| 36 | 9502 | 40523 | 2257 | 4 | 7BF32FB8 |

All23 Debug and Release CTests pass, including rendering and launch/lifecycle
checks. Asset-free Statistics and SimulationSession checks pass by rejecting
unavailable original tables, and all13 extractor tests pass. The completion
review found no missing acceptance item for M1-22/26/27/28/29 after correcting
M1-26 wording to preserve documented native narrowing/wrapping. No complete
month, phase21 census/jobs or MFC session migration is claimed.
