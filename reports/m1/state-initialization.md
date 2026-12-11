# M1 state and initialization audit

Status: M1-04 static inventory complete. Assignment bindings and the scheduled-entry
inventory passed independent review, with the scratch-provenance correction below.
This report does not establish full post-load runtime state.

## Evidence and reproduction

Target: Win95 `simdemo.exe`, SHA-256
`4aa2e3a2c11cea2ceb0a2475042623bdcddbbc631d4fc874bf51fadb4fd58ff0`.
Addresses are preferred-base virtual addresses. Names describe recovered roles,
not original symbols. [state-fields.tsv](state-fields.tsv) records 97 assignment
groups, including duplicate outputs for speed and the packed viewport.

```powershell
python tools/probe_win32_misc.py --exe work/win95/simdemo.exe --city work/win95/DEMOCITY.SC2 --out work/m1/state/misc
```

The probe executes native instructions `00428218..004289F6`, after decompression,
byte swap and version validation, before freeing the temporary buffer. It supplies
decoded words and stubs four text/menu/audio callees. It verifies destination
values, observed write widths and instruction sites for the demo, two independent
32-bit patterns, and a signed-short/viewport-sentinel boundary case. This is an
assignment oracle, not a loader or simulation-pass oracle. Private manifests
include binary and city hashes and the exact substituted calls.

Verification: all 2,395 exported instructions (8,982 bytes) from 16 selected
loader/initializer functions match the original PE bytes. All 16 were existing
functions and decompiled successfully in a read-only Ghidra project. Independent
review of the assignment probe and field bindings found no actionable errors.
The complete inventory review verified all target/call-site pairs and found one
scratch-provenance error; it is corrected here rather than assigning a zero default.

MISC has 1,200 big-endian 32-bit source words. Word 0 is version `0x122`.
The assignment block consumes words 1 through 1043; words 1044 through 1199
are not consumed here. That does not prove they are universally unused.
Native fields frequently retain only 8 or 16 bits. Word 30 sign-extends its low
16 bits into a 32-bit field. Word 1028 produces two 16-bit viewport coordinates:
low word `0xFFFF` gives `(64,128)`; otherwise x is low seven bits and y is
the signed low word shifted right eight. Loader truncation is not domain validation.

## Observed call order

The demo-open wrapper `00426A53` calls reset `00429038`, engine transition
`00426068`, then file-open wrapper `00427284`. Thus new-city defaults can be
inputs to loading; they must not be applied after the loaded MISC values.
`00427284` allocates the temporary MISC buffer through `00428DD7`, invokes
chunk reader `004273D9`, closes the file, publishes viewport state, and calls
`0045A5E2`. That routine copies 18 availability-mask entries from PE table
`004D13F0` to `004D18A0`, skipping index 5; resets `004B672C`, starts mask
`004D1D18` at 7, and applies loaded availability years, policy bits and special
area state before refreshing menus. The skipped slot requires its own provenance;
copying the table wholesale would change behavior (M1-08).

At the end of the chunk loop, `004273D9` performs this sequence:

1. Fall back to a filename-derived city name if CNAM is missing or blank.
2. `004292BA`: rebuild utility state and add contributions to existing scratch.
3. `0042969C`: recount buildings.
4. `00428D50`: derive graph display maxima.
5. Initialize absent XLAB through `00427BFC`, or normalize present labels through
   `00427B8C`.

In `004292BA`, initial power `00458117` and water `00454F2E` run **before**
the building recount. They therefore see MISC-loaded building counts.
Scratch rows behind `004B52F8` and `004B5378` receive additive signed16 updates:
the routine reads existing values before adding contributions. Their earlier
initialization is unresolved and must be recovered by M1-05/09 before assigning
an initial value. Neither allocation nor this routine proves a zero default.
XBIT bit 8 can be
set, and multiple counters are reset. The routine resets `004B3000` then sums
the signed 16-bit bond records at `004B2AF0` using count `004B50E8` (MISC word 6).
Word 6 is a record count, not debt currency. The available record array has 50
entries; an unchecked native count is not an approved input range.

`0042969C` clears all 256 native 16-bit building counts behind `004B30C8`, then
recounts XBLD tiles except those whose XZON low nibble is 7. Loaded counts and
final counts are separate snapshots. `00428D50` starts 16 graph maxima from
PE table `004CF180` and considers 52 history entries per series, sharing the
first four maxima. XGRP is 16 by 52 by 32 bits; the later history update's shorter
window must not change the retained chunk shape.

## Allocation, absence and ownership

Allocator `00425120` explicitly zeros ALTM and the five byte planes XBLD,
XZON, XTER, XUND and XTXT. It also allocates XBIT, statistics planes and scratch
storage, but no explicit zeroing of those buffers was found in that routine.
An absent chunk therefore cannot be equated with present zero bytes without
tracing the whole reset/load path. `0047A4DE`, called before graph allocation,
walks CRT heap metadata; it is not a city-state initializer. No additional city
zeroing is attributed to it. Heap behavior is not a specified default.

In contrast, `00425120` calls graph allocator `00425A40`, which explicitly clears
all 16 by 52 XGRP entries and initializes graph maxima (mostly 1, with specific
larger entries). Thus absent XGRP has an explicit allocation default, subsequently
processed by `00428D50`; that evidence does not generalize to statistics planes.

Absent XLAB is explicitly cleared by `00427BFC`. Present labels are normalized
by `00427B8C`: length is clamped to 23, content moved past the length prefix,
and NUL termination supplied. Preserve presence separately from decoded data.

Classification for the typed state work:

| Class | Examples | Ownership / remaining recovery |
|---|---|---|
| Loaded | MISC bindings, city layers, histories, labels, object chunks | M1-06 retains bytes and presence; M1-07 supplies validated types |
| Derived | Recounted buildings, bond aggregate, utility state, graph maxima; additive scratch updates with unresolved prior values | Preserve actual initializer order; M1-05/09 recover scratch provenance and full post-load outputs |
| Table-backed | Graph minima at `004CF180`, building rules, availability tables | Recover table provenance before dependent pass implementation |
| Transient | Utility queue, scan traversal state, phase-local accumulators | Per-pass recovery establishes reset boundaries and overflow behavior |
| External | UI budget decisions, newspaper/advisory effects, RNG seeds and profile settings | Explicit session/environment policy; never silently replace with zero |

Unknown signedness, units and consumer ranges are marked unresolved in the
field table. A loader write alone does not prove them. Tax/funding account
indices, demand slots, job/occupancy semantics, utility capacities and individual
statistics consumers require the corresponding later domain research.

## Scheduled-entry initialization inventory

[state-dependencies.tsv](state-dependencies.tsv) covers all 30 distinct root
targets and all 48 call sites from the recovered schedule. Repeated residue scans
share one contract and list every call site. The dispatcher itself derives month
(`004B3C1C`, signed16), elapsed year (`004B3C20`, signed16), and season
(`004B3FE8`, signed16) from loaded 32-bit steps before choosing a phase.
Those values are derived, not extra MISC fields to initialize independently.

The inventory separates dependency families and their provenance from unresolved
domain rules. Its direct-reference column reproduces the Ghidra data references
of each root target; these include resources, table entries, pointer slots and
overlapping global aliases. They are evidence anchors, not a complete transitive
read/write set or a claim that every address is a scalar. Callee effects and
specific table dimensions belong to the listed domain recovery tasks. Unknown
native sector totals (pointer `004B3530`), advisory state and queue lifetimes must
be captured or recovered before use; allocating storage is not initialization.

Ancillary retained state has the following static contracts. In this table native
addresses are pointer/row-pointer slots unless explicitly described as inline.
All planes retain presence independently of their content. Tile/statistic units,
orientation, downsampling and domain ranges remain M1-09 and the relevant pass's
research task; bytes alone do not establish those meanings.

| State | Native slot | Decoded shape / representation | Initialization and owner |
|---|---|---|---|
| ALTM | `004B3A10` | 128×128 big-endian16 file, native16 | Explicit allocation zero; reset masks to low 10 bits before load; M1-06/09 |
| XTER / XBLD / XZON | `004B2B58` / `004B50F0` / `004B2DF0` | 128×128 bytes each | Explicit allocation zero then chunk replacement; packed semantics M1-08/09/36 |
| XUND / XTXT | `004B3DD0` / `004B3200` | 128×128 bytes each | Explicit allocation zero then chunk replacement; M1-06/18/36 |
| XBIT | `004B3710` | 128×128 bytes | No allocator clear found; chunk load then utilities/scratch can mutate; M1-14/18 |
| XTRF / XPLT / XVAL / XCRM | `004B3540` / `004B3428` / `004B3CA8` / `004B30D8` | 64×64 bytes each | No allocator clear found; retain loaded content, require presence or recovered absence policy before use; M1-09/24/27 |
| XPLC / XFIR / XPOP / XROG | `004B2030` / `004B3678` / `004B3048` / `004B3C28` | 32×32 bytes each | Same absence constraint; M1-09/21 |
| XLAB | `004B2D98` | 256 records ×25 bytes | Explicit absent clear; present normalization described above; M1-06 |
| XMIC | `004B3FEC` | 150×8-byte records; loader swaps 16-bit fields at offsets 2, 4, 6 in each record | No allocator clear found; record interpretation/ranges M1-08/36 |
| XTHG | `004B3034` | 480 bytes | No allocator clear found; record interpretation/ranges M1-24/36 |
| XGRP | `004B5070` | 16×52 big-endian signed32 history samples, native32 | Explicit allocation zero then optional chunk replacement; graph maxima derived; M1-06/30/40 |
| Scan accumulators | `004B3028` | Eight native32 entries from MISC | Phase0 clears after its financial/history work; M1-23/36/40 |
| Sector totals | `004B3530` | Allocated 12 bytes, three native32 slots used by census/history | No loaded MISC assignment; producer/reset ordering must be captured; M1-23/40 |
| Utility ring | inline records `004B4068`, head `004B5508`, tail `004B3024` | 512 records × two signed32 coordinates; native16 indices | `0040F2A6` resets both indices then enqueues initial coordinate; 512-entry wrap and collision behavior, M1-14/18 |
| Scenario countdown | inline `004B551C` | Native16 (not overlapping Ghidra32 alias) | External scenario path; ordinary-city enable state must be explicit, M1-11; M2 goals |

The typed loader must reject missing required simulation inputs or implement a
recovered absence policy. It must not substitute zero for an uninitialized native
buffer. Current demo inputs are present, but that does not settle malformed or
partial city behavior. M1-05's post-load snapshot is the next evidence gate.

## Required M1-05 captures

- Snapshot immediately after MISC assignments, before initial utilities, after
  utility/scratch initialization, after building recount, and after the file-open
  wrapper returns. Compare differing counters instead of conflating snapshots.
- Capture reset/profile inputs and all RNG states before initial utilities.
- Exercise absent versus present-zero ancillary chunks with controlled allocation
  contents; do not use allocator coincidence as expected output.
- Verify bond count zero and valid nonzero records, signed narrowing, label
  normalization, graph minima and packed viewport sentinel behavior.
- Capture an ordinary phase and December/January boundaries with the UI decision
  policy recorded, including budget/history RNG effects listed in schedule.md.

M1-04 gate: the dependency inventory covers all scheduled root targets, initializer
instruction bytes match the PE, assignment bindings pass native execution, and
independent review findings are reconciled. Runtime confirmation is explicitly
deferred to M1-05. Unresolved domain rules remain assigned in the inventory;
this static gate does not approve initial values for unresolved scratch state.

M1-05 runtime follow-up: two successful baseline load captures now confirm that
the allocated scratch buffer contains heap residue, including cells read by the
additive initializer. The expanded capture verifies loaded chunks, MISC
assignments, recount, graph maxima and labels against independent expected data.
See [oracle.md](oracle.md) for scope and reproduction. Modeling that native
undefined startup dependency remains M1-09; zero is still not an approved default.

M1-07 availability follow-up resolves the skipped mask slot's provenance:
MISC30 sign-extends its low16 bits into004D18B4, exactly mask slot5. Native
0045A5E2 preserves that current runtime value while copying the other17 slots
from its original table. `availability.md` records the typed inputs, table identity,
530 repeated native cases and the engine-only initializer boundary. The earlier
unresolved-slot observation above is historical, not a remaining default to guess.

M1-09 layout follow-up:004B5378 is entry32 of the004B52F8 scratch row-pointer
table, not a separate allocation. `StatisticsScratch` now preserves this overlap
in one explicit-seed owner. The combined refresh overwrites selected scratch
regions in phase order; its buffered pollution/crime loops leave source scratch
unchanged. See `layers.md` for the native references and dependency ledger.
These layout results do not approve a zero seed or complete runtime initialization.

M1-07/09 terrain-stage implementation: `AccumulateTerrainSupport` now matches
00429351..00429520 against four repeated full-map original references. It retains
signed16 wrapping, both shared scratch views and the native XBIT08 destination
at half coordinates within the128-wide tile plane. `terrain-support.md` records
the complete contract and reference hashes. It requires an explicit seed and
already rebuilt utility flags; it does not run utilities or perform complete
session initialization. Full Debug/Release verification now passes18 CTests.

## Combined004292BA reconstruction follow-up

`initial-utilities.md` now records four repeated full native captures and the
transactional C++ combined stage. Power, water, terrain accumulation, XTXT marker
count, native reset counters and the signed bond aggregate have explicit owners
and match the complete pass outputs. This resolves that function's translation,
not canonical scratch startup, optional statistics-plane absence, full session
initialization or later domain semantics. Recount remains explicitly subsequent.
