# Water recovery contract (M1-18)

Target: Win95 demo SHA-256
`4aa2e3a2c11cea2ceb0a2475042623bdcddbbc631d4fc874bf51fadb4fd58ff0`.
Native source recovery and the isolated M1-19 C++ rebuild are complete.
Live phase publication and power-loss lag integration remain M1-20.

## Calls, fields and provenance

Phase20 unconditionally calls `00454F2E`. Initial-load `004273D9` calls
`004292BA` (power, water, terrain-support accumulation), then building recount
`0042969C`. Water therefore uses
loaded counts on that first pass. Root `00454F2E..004552BA` calls traversal
`0045539D..00455B65` through `0040178A`. The shared queue reset/push/pop are
`0040F2A6/0040F2CC/0040F32C`, through `00401483/00402F13/004023EC`.
The apparent yield `0044890D` is RET, executed without substitution. No RNG is
called. These are service passes, not construction-availability checks; the
source scan has no year/unlock/funding gate.

| Field | Native role |
|---|---|
| `004B50F0` | XBLD row pointers |
| `004B3710` | XBIT row pointers; 20 connectivity, 08 traversal, 10 service/storage, 40 power |
| `004B3DD0` | XUND row pointers; not read by the rebuild |
| `004B3418` | signed16 loaded water level (MISC912) |
| `004B3FD4` | unsigned8 weather support C |
| `004B202C` | signed16 rotation |
| `004B30C8` | signed16 building tile counts; F4 entry at offset1E8 |
| `004B1FAC` | unsigned32 raw supply |
| `004B50B8` | unsigned32 credited demand, subsequently replaced by native ratio |
| `004B3FDC` | uint16 capacity predicate (MISC1043 saved field) |

Cached assembly was compared instruction by instruction with the pinned PE:
root252 instructions/908 bytes; traversal569/1992; AddPipe86/248;
UpdatePipeSprite126/421; WriteUnderground44/154; general placement341/1233;
growth placement236/860. Read-only Ghidra exports are under ignored
`work/m1/water-pipes`, `work/m1/building-footprints`, and `work/m1/dispatch`.

## Clearing and source order

Reset clears globals supply/credit. For EB tanks it clears XBIT08 while retaining
stored10. Every other tile clears both08 and10. All other flags are preserved.
Only DC pumps and FA desalination cells with power40 set and service10 clear
start traversal. The root scan does not itself require20; traversal does.
Neither tanks nor F4 cells start networks.

Rotation0 scans outer y ascending/inner x ascending;1 outer x ascending/inner y
descending;2 outer y descending/inner x descending;3 outer x descending/inner y
ascending. Other values skip sources but still clear flags and normalize fields.
Source selection is per tile, without anchor/footprint ownership validation.

## Gather, demand and storage

Only unvisited08-clear, conductive20-set cells contribute. Use the existing
`BuildingCatalog::WaterContribution` contract against current working flags:

* IDs below70 have zero demand.
* Powered DC supplies `(weatherC >> 1) + signed16(waterLevel)*5`, plus10 for
  each inclusive clipped3x3 sample where `(XBIT & 5) == 4` (fresh water).
* Powered FA supplies20 per clipped3x3 sample where `(XBIT & 5) == 5`
  (salt water); it has no weather/level baseline.
* Unpowered DC/FA contribute neither supply nor ordinary demand.
* EB contributes100 storage capacity regardless of power; old10 contributes100
  supply, then10 is cleared. F4 contributes neither supply nor demand.
* Other IDs at least70 contribute one demand unit per visited tile.

There is no elevation/pressure/radius check in this rebuild. Preserve unsigned32
wrapping for loaded negative water levels; UI ranges are not load validation.
These are native budget units, not inferred physical units.

Gather marks08 on pop, then enqueues unvisited orthogonal neighbors in order
y-1, x-1, y+1, x+1, clipped to0..127. Nonconductors can be queued then rejected.
Both passes use the original512-slot FIFO with511 usable pending entries and
drop-oldest on overflow. The separately recovered primitive queue corpus proves
this policy; network checksums alone do not distinguish every queue capacity.

For each gathered component, ordinary budget is `min(supply,demand)`; refill
tokens are `(min(supply - ordinaryBudget,storageCapacity) + 50) / 100`.
Accumulate raw supply and ordinary budget into the globals with native32-bit
arithmetic, then reset the queue to the same root for allocation.

## Allocation and final fields

Allocation visits only08-set cells, with the same queue/order, then clears08.
DC/FA/F4 set10 if powered40 even with zero supply or exhausted budget. EB sets10
only when powered40 and a refill token remains, consuming one token. An
unpowered stored tank can thus supply100 but cannot refill. An isolated tank
with no source retains old10 and contributes no network supply.

Other IDs set10 while ordinary budget remains; only IDs at least70 decrement
that budget. A pipe-only network may leave every ordinary pipe dry despite
positive source supply. Do not interpret bit10 identically for tanks, special
sources and ordinary cells. Source scan tests current10, rather than assuming
each connected component runs exactly once.

Before replacing credit with the ratio, capacity predicate is
`credit <= uint32((signed16(count[F4]) / 4) * 2000)`, using signed division
truncated toward zero. Negative products convert to unsigned for comparison.
The native ratio is100 when raw supply is0, otherwise the unsigned low32
product `credit * 100` divided by raw supply. It is not capped at100: the
negative-cancel fixture produces200. No reconstructed plausibility clamp belongs
in these native calculations.

## Underground semantics

`0043E1DE` AddPipe maps XUND0 to10,1 to1F,2 to20 through `00435840`, ORs
XBIT20, then updates self/neighbor shapes through `0043E314`. Existing pipe
families10..1E/1F/20 return without repairing inconsistent flags; unsupported
types are not generalized into pipes. `0043E314` chooses sprite variants, not
water service. `00435840` writes XUND and maintains a separate counter for some
transport/hybrid IDs. A nonzero underground byte does not imply connectivity.
General building placement `004342F7` clears high flags then ORs E0 normally
(20 for D5/0D); growth placement `0042B1FD` ORs E0. Thus20 can exist without an
underground sprite. Loaded XUND and XBIT must remain distinct state.

## Native references and reproduction

`tools/probe_win32_water.py` executes the original complete rebuild, helper and
queue twice per selected fixture. It checks the whole-EXE hash, call bindings,
instruction/write bounds and balanced stack. XUND table/plane reads trap.
There are no substituted calls, outputs, RNG or OS adaptations. Synthetic inputs
isolate behavior; they are not a captured multi-year demo-city evolution.

```powershell
python tools/probe_win32_water.py --exe work/win95/simdemo.exe --out work/m1/water-native
```

The original45-case capture is in `work/m1/water-native`; the final three are in
`work/m1/water-members-native` (repeat `--case` for their names below). Default
execution now produces all48. Each `.xbit.bin` is16384 bytes. JSON scalars packed
as little-endian `<IIH>` followed by the entire XBIT plane form the16394-byte
FNV-1a32 checksum input. Input SHA-256 covers XBLD, initial XBIT, XUND and
`<hBHh>` level/weather/rotation/F4 count. All48 published input identities,
binary lengths, hashes, preserved bits outside18, and zero remaining08 counts
were independently recomputed. Zero remaining08 is an observation of this corpus.

The table below records actual native outputs. Queue drops are observed counts,
not a claim that these fixtures uniquely prove the queue implementation.

| Case | Supply | Ratio | Predicate | Water tiles | Full tanks | Drops | FNV-1a32 |
|---|---:|---:|---:|---:|---:|---:|---|
| no-source | 0 | 100 | 1 | 0 | 0 | 0 | 62CC7C21 |
| no-source-tank | 0 | 100 | 1 | 1 | 1 | 0 | 2F7383AE |
| dry-pump | 0 | 100 | 1 | 1 | 0 | 0 | 120BB3CD |
| unpowered-pump | 0 | 100 | 1 | 0 | 0 | 0 | EBDB617D |
| no-pipe-source | 0 | 100 | 1 | 0 | 0 | 0 | D6C6379D |
| sufficient | 27 | 74 | 0 | 21 | 0 | 0 | 7A004141 |
| shortfall | 2 | 100 | 0 | 3 | 0 | 0 | E57AE67E |
| fresh-source | 30 | 66 | 0 | 21 | 0 | 0 | C661A6B5 |
| salt-pump | 0 | 100 | 1 | 1 | 0 | 0 | B3338C41 |
| desal-salt | 60 | 33 | 0 | 21 | 0 | 0 | 39DD8629 |
| desal-fresh | 0 | 100 | 1 | 1 | 0 | 0 | A181B8D4 |
| desal-dry | 0 | 100 | 1 | 1 | 0 | 0 | 120BB3CD |
| disconnected | 27 | 44 | 0 | 13 | 0 | 0 | 6AF0AAE7 |
| xbit-only | 27 | 74 | 0 | 21 | 0 | 0 | 7A004141 |
| xund-only | 0 | 100 | 1 | 0 | 0 | 0 | D7930C1D |
| water-not-power | 27 | 74 | 0 | 21 | 0 | 0 | 17368141 |
| pipe-only | 27 | 0 | 1 | 1 | 0 | 0 | 98798220 |
| pipe-tail | 27 | 3 | 0 | 4 | 0 | 0 | BB62C46E |
| rotation-0 | 4 | 100 | 0 | 8 | 0 | 0 | 52E24BCD |
| rotation-1 | 4 | 100 | 0 | 8 | 0 | 0 | 53A86D8D |
| rotation-2 | 4 | 100 | 0 | 8 | 0 | 0 | 596EC6CD |
| rotation-3 | 4 | 100 | 0 | 8 | 0 | 0 | 1B070B8D |
| invalid-rotation | 0 | 100 | 1 | 0 | 0 | 0 | E7D895A0 |
| tank-stored | 100 | 100 | 0 | 101 | 0 | 0 | 85129F6D |
| tank-unpowered | 100 | 100 | 0 | 101 | 0 | 0 | 2316C02D |
| tank-isolated | 27 | 74 | 0 | 22 | 1 | 0 | E9B83750 |
| refill-49 | 49 | 0 | 1 | 1 | 0 | 0 | 75666517 |
| refill-50 | 50 | 0 | 1 | 2 | 1 | 0 | 1B70A93C |
| refill-unpowered | 50 | 0 | 1 | 1 | 0 | 0 | 068B622C |
| multi-tank | 247 | 0 | 1 | 3 | 2 | 0 | 794BF58D |
| multi-source | 2 | 100 | 0 | 4 | 0 | 0 | 6DA43FC2 |
| loop | 27 | 55 | 0 | 16 | 0 | 0 | FF055B00 |
| edges | 27 | 100 | 0 | 28 | 0 | 0 | FD7C920D |
| f4-powered | 0 | 100 | 1 | 5 | 0 | 0 | E0A75563 |
| f4-unpowered | 0 | 100 | 1 | 1 | 0 | 0 | CC67A5E3 |
| count-f4-3 | 27 | 74 | 0 | 21 | 0 | 0 | 7A004141 |
| count-f4-4 | 27 | 74 | 1 | 21 | 0 | 0 | F1F954C8 |
| count-f4-minus3 | 27 | 74 | 0 | 21 | 0 | 0 | 7A004141 |
| count-f4-minus4 | 27 | 74 | 1 | 21 | 0 | 0 | F1F954C8 |
| count-f4-min | 27 | 74 | 1 | 21 | 0 | 0 | F1F954C8 |
| level-negative | 4294967291 | 0 | 0 | 21 | 0 | 0 | 28874E70 |
| level-minimum | 4294803456 | 0 | 0 | 21 | 0 | 0 | D3D60420 |
| negative-cancel | 15 | 200 | 0 | 32 | 0 | 0 | 59CFF81C |
| dense-ring | 27 | 100 | 0 | 28 | 0 | 0 | 4B60C96A |
| sparse-wall-ring | 27 | 100 | 0 | 28 | 0 | 803 | FD5C110A |
| unpowered-member-pump | 27 | 70 | 0 | 20 | 0 | 0 | 4C61EE35 |
| unpowered-member-desal | 27 | 70 | 0 | 20 | 0 | 0 | 8CD13529 |
| no-pipe-member | 27 | 37 | 0 | 11 | 0 | 0 | 19208EA6 |

Rotation fixtures select first roots (40,30), (40,70), (60,70), (60,30). The no-pipe-member fixture attempts roots (64,64) then (64,65); the latter fails connectivity despite its XUND pipe sprite. Unpowered member DC/FA cells receive no service or contribution. Initial-load call ordering is established by the dispatch/load audit, rather than by claiming these synthetic rebuild inputs execute full loading. Live power-loss lag and city publication remain integration tests for M1-20.

Publication controls rejected an unsupported executable, output outside work/m1, and direct executable aliases at JSON, first-binary and later-binary targets before capture. Each source remained byte-identical. Native binaries and extracted assets remain ignored local evidence.

## Isolated reconstruction verification (M1-19)

`sim/Water.cpp` stages a heap copy so catalog queries see current tank flags,
then commits only XBIT and returns raw supply, native ratio and capacity predicate.
It uses loaded typed state and the shared traversal queue, without RNG or recount.
`tests/test_water.cpp` independently expresses all48 native fixtures and compares
the complete scalar/plane hashes above; no original assets are needed at test time.
It also checks untouched source planes and preserved flag bits. The first build
failed because the Water API did not exist. After implementation, all20 Debug and
Release CTests pass, including existing render/launch smoke checks; Water also
passes in the asset-free configuration. Independent implementation review found
no actionable issues. Session ownership, native field publication, and original
power-loss-to-water-loss phase lag are still unimplemented M1-20 requirements.
