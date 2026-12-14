# Power recovery contract (M1-14)

Target: pinned Win95 demo SHA-256
`4aa2e3a2c11cea2ceb0a2475042623bdcddbbc631d4fc874bf51fadb4fd58ff0`.
The source/network research is complete, and the isolated C++ rebuild now
implements it. Live session initialization and phase publication remain M1-17.

## Entry points and cadence

M1-03 established the unconditional phase1 call at0040ECC2 to00458117. Initial
load004292BA also invokes it before water, terrain scratch accumulation and
building recount.00458117 invokes traversal00458250 through004020BD. Shared
queue reset/push/pop are0040F2A6/0040F2CC/0040F32C; their thunks are00401483/
00402F13/004023EC. The apparent yield0044890D is exactly RET in this pinned demo,
and the oracle executes that RET rather than substituting a callback.

The root/traversal cached listings'477 instructions (1652 bytes) were freshly
matched to the PE. Queue, no-op and CRT helpers were independently disassembled
from the PE through their returns: another46 instructions (190 bytes). All five
jump-thunk bindings are checked before emulation.

## Reset, source selection and connectivity

The root first ANDs every XBIT byte with B7, clearing powered40 and visited08
while preserving every other bit. It clears unsigned32 globals004B1FB0 (capacity)
and004B3650 (credited-load accumulator, later replaced by its metric). It scans
x0..127 outer/y0..127 inner and invokes traversal for each unpowered tile with
XBLD C6..CF. Selection does not use footprint markers or ownership queries.

Gathering processes a dequeued cell only when visited08 is clear and conductive
80 is set. It marks08 only on eligible conductive cells. Orthogonal neighbors
are considered in this exact order: (x,y-1), (x-1,y), (x,y+1), (x+1,y), with bounds
clipped to0..127. No diagonal, wraparound, underground or tile-specific crossing
rule is present in these routines. Connectivity comes from XBIT80; existing
wire crossings connect through their ordinary orthogonal conductive neighbors.
Unvisited neighbors are enqueued even when nonconductive, then filtered on pop.
Duplicates are possible because visitation occurs on pop, not enqueue.

The native FIFO uses512 coordinate-pair slots, with head==tail denoting empty,
so511 pending entries are usable. Push writes at tail and advances modulo512.
If the new tail equals head, it advances head too, dropping the oldest queued
entry. Reset zeros only the indices and enqueues the supplied root. Both gather
and allocation use this exact queue. An unbounded BFS or marking on enqueue
would not preserve the recovered queue behavior.

## Capacity, demand and allocation

Eligible visited plant cells contribute exactly the existing
`BuildingCatalog::PowerPlantContribution` conversion. The earlier3016-case
plant oracle covers all byte IDs, constant/wind/solar conversions and CRT state,
including undefined solar divisors91..109. Full-network fixtures below exercise
C6/C8/C9/CC; the other plant conversions rely on that earlier oracle and assembly,
not on an inflated claim about these16 fixtures. Capacity units are native budget
units; no per-anchor or physical MW conversion is inferred.

Every visited70..C5 or D0..FF cell adds one demand credit. IDs below70 add none;
plant IDs C6..CF supply capacity instead. Raw capacity for this traversal is added
to unsigned32 global004B1FB0 **before** policy adjustment. Policy10000 increases
the working budget by integer budget/12. The credited-load global receives
`min(adjustedBudget, demandCount)`.

Allocation resets the queue to the same root and visits only cells still marked
08. While budget is nonzero it sets powered40 on a cell; every XBLD>=70 consumes
one budget unit, including plant cells. Lower IDs conduct without spending budget.
It then clears08 and queues neighboring08 cells in the same orthogonal order.
Traversal continues after budget reaches zero to clear/process remaining marks.

Source scan selection uses the powered flag left by earlier allocation. A late
plant still unpowered can therefore trigger another traversal of the same
network, adding its gathered capacity/credits again. Do not replace the native
root scan with unique connected-component accounting. Conversely, a served
multi-tile plant normally causes only the first source cell to start traversal,
while **all** eligible visited source cells still contribute capacity.

After all source scans, the root sets004B3650 to100 when total raw capacity is
zero. Otherwise it computes unsigned32 `(creditedLoad*100)/rawCapacity`, with
native low32 multiplication, and caps the result at100. This metric is not the
fraction of loads or tiles powered: a sufficient network can show50 while all
its cells are powered. Global additions retain native32-bit wrap semantics.

These routines read altitude, weather bytes and policy bits. They contain no
year, unlock-table or effective-funding gate. That statement is scoped to these
routines, not every placement/caller rule in the game. Invalid solar weather
already has an explicit rejection contract in the catalog helper; the future
transactional pass must not publish a partly cleared city or consumed RNG state
on that failure. This is reconstruction error handling, not successful behavior
of the native zero-divisor path.

## Original full-rebuild references

```powershell
python tools/probe_win32_power.py --exe work/win95/simdemo.exe --out work/m1/power-native
```

All16 baseline fixtures execute the complete root, traversal, original queue operations,
no-op yields and actual CRT arithmetic twice identically. Only0047F4AB adapts
TLS lookup to an emulated per-case CRT state pointer. Instruction/stack/write
bounds and call-thunk bindings are enforced. No service result, capacity, random
draw, queue result or traversal instruction is substituted. This is isolated PE
execution, not a Windows-process or live reconstruction comparison.

Full XBIT outputs stay ignored beside `power.json`. Each FNV-1a packs raw capacity,
final native metric and final CRT state as little-endian32, then all16384 XBIT
bytes, totaling16396 bytes. Input hashes cover every supplied plane and control.
The published binaries were separately checked against their recorded checksums.

| Fixture | Capacity | Metric | Powered tiles | Root calls | CRT draws | Queue drops | Output FNV-1a |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | --- |
|no-source|0|100|0|0|0|0|ABCB6202|
|nonconductive-source|0|100|0|1|0|0|52B61380|
|sufficient|40|50|21|1|0|0|46C60970|
|shortfall-order|11|100|11|1|0|0|D61ADB59|
|disconnected|40|22|10|1|0|0|CE3C1800|
|edges|51|80|42|2|0|0|5A530127|
|two-sources|44|100|44|2|0|0|18958A9E|
|multitile-source|176|6|28|1|0|0|B76F5412|
|wind-solar|21|28|8|1|2|0|B8B393A4|
|policy-off|40|100|40|1|0|0|537D572A|
|policy-on|40|100|43|1|0|0|48D8946A|
|dense-ring|40|100|40|1|0|0|1E73FAE8|
|diagonal|40|0|1|1|0|0|7E469C74|
|wire-crossing|40|7|61|1|0|0|F8978149|
|zero-wind|0|100|0|1|1|0|DB5C53D2|
|sparse-wall-ring|40|100|40|1|0|803|6C6398E8|

The shortfall fixture's11-cell priority set is the root(64,64), four distance1
arms, four distance2 arms, then(64,61)/(61,64). Its complete native result matches
that independently listed set. Edge/diagonal fixtures confirm no unintended
corner wrapping or diagonal service. The C9 four-by-four source supplies16*11=
176 units, powers28 tiles and produces metric6. Two distant C9 source cells in
one shortfall network cause two root calls and capacity44, rather than unique
capacity22. Policy off/on preserves raw capacity40 but powers40/43 tiles.

The dense fixture reaches508 pending entries without overflow. Adding sparse
nonconductive walls reaches511 and records803 queue drops. Full resulting XBIT
bytes and all scalar/RNG outputs are retained, so reconstruction tests compare the complete observed network result. A later
capacity mutation showed this particular network result is unchanged with a
larger queue; the separate native queue oracle below owns the exact overflow
rule rather than overstating what this network hash proves.
Wind/solar execute two CRT draws; final CRT state is1009360579. Zero-output wind
still draws once, ending at2745024, with zero capacity and metric100. All fixture
outputs preserve XBIT bits outside48; no08 marks remain in these particular
outputs. Neither observation is an invented normalization for arbitrary inputs.

Controls reject unsupported images, non-private output paths and direct source
aliases at the JSON/first/later XBIT outputs without modifying the supplied
executable. Independent review found no execution bug; its metric-zero, scoped
absence-of-gates and per-plant coverage qualifications are incorporated above.
The independent native references are now used by the C++ Power tests below.
M1-17 retains all session-publication, stale-flag, cadence and equivalent-input
comparison requirements.

## C++ rebuild (M1-15/16)

`RebuildPower` implements both native traversals and the original source scan.
It reads the supplied `SimulationState` weather/policy inputs without changing
metadata. `PowerResult` retains unsigned32 unboosted capacity and the native
load metric. XBIT and a private copy of the three-stream RNG state are staged;
only XBIT and the resulting CRT state publish on success. Game/feedback streams
are preserved. An encountered undefined solar divisor returns an error without
changing any supplied flags or RNG state, even after a preceding wind draw.
An invalid weather byte is not rejected when no conductive solar cell uses it.
No original asset table, year/unlock lookup or host CRT random function is used.

The `Power` test first failed against the unavailable implementation, then matched
all16 baseline native hashes. Fixtures load weather/policy through the real MISC
decoder, verify source-plane/raw-input preservation, and compare full XBIT plus
native scalar/CRT outputs. Failure after an earlier wind draw preserves the entry
state; reloading valid weather then produces the expected complete native result.
The test also confirms inactive nonconductive solar cells do not trigger rejection.

An additional field-wiring fixture is generated independently with:

```powershell
python tools/probe_win32_power.py --exe work/win95/simdemo.exe --out work/m1/power-weather-native --case weather-extremes
```

The native fixture uses wind/solar weather bytes255/255 with the same two-draw
seed as the earlier mixed source. Capacity47, metric12 and final CRT state
1009360579 produce FNV16795CF6; all eight connected cells are powered. The C++
fixture loads full saved words1234FFFF/ABCDFFFF and matches that native result,
proving the narrowed saved bytes reach the pass. The generator now defaults to
all17 fixtures; `--case` can select named fixtures without rerunning unrelated
ones. The original16 baseline files remain under `work/m1/power-native`.

## Original queue observations and mutation proof

`detail::TraversalQueue` is the actual fixed queue used by Power, with private
indices and no configurable capacity, tracing hook or exposed counters. It is
available for the native water pass that uses the same original helpers.

```powershell
python tools/probe_win32_queue.py --exe work/win95/simdemo.exe --out work/m1/queue-native
```

This probe directly executes original reset/push/pop bodies and the push thunk,
without substitutions, enforcing code/write/instruction/stack bounds. Each case
resets to(63,64), appends N deterministic tile points, drains through original
Pop, adds two pending points, then resets to(7,11). Both pending points must be
discarded. Every case ran twice identically. Hashes encode observed pop count16,
each x/y as little-endian16, drained Empty byte, post-reset Empty byte, the reset
point's x/y16, and final Empty byte. They do not inspect reconstructed indices.

| Appended points | Native drained count | Observation FNV-1a |
| --- | ---: | --- |
|0|1|0B4ED38D|
|510|511|25FC5BA6|
|511|511|3D84D8D5|
|512|511|9F0642C5|
|1026|511|C4406CE1|

A temporary1024-slot implementation originally passed every whole-network hash,
demonstrating the coverage gap. After adding these queue observations, the same
capacity mutation failed the Power test. A second mutation omitting reset's index
clear also failed after adding the reset-with-pending operation. Both mutations
were restored before final builds. The native queue helper, not an artificial
Power test hook, owns this additional proof.

Full Debug and Release builds each pass all19 CTests. The Power target also
passes without original table assets. Independent code/test review found no
correctness defect; its queue-test and reporting qualifications are incorporated
above. This completes the isolated accounting and propagation tasks M1-15/16.
It does not complete M1-17 or any live-session, multi-year or changed-city render
acceptance requirement.

The native generator additionally observes EBX at004587BD, immediately after
allocation and before the traversal epilogue. Selected single-root reruns under
`work/m1/power-budget-native` record remaining budgets19 (sufficient),148
(four-by-four source),36 (wire crossing) and39 (extreme weather). Each equals
initial working budget minus the exact powered XBLD>=70 cell count. The C++
scalar/tile comparisons and matching decrement rule preserve these residuals;
no redundant public remaining-budget counter or test-only pass hook is exposed.
The original helper discards this local budget on return.
