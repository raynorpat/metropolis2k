# M1 simulation implementation plan

> For implementers: execute one task at a time using `dev-incremental-implementation`
> and `dev-test-driven`. Use `superpowers:executing-plans` for inline execution.
> Research gates must pass before the dependent implementation begins.

**Date:** 2026-12-10
**Status:** Accepted and closed on 2026-12-12 at `c3e7767`. The [acceptance record](../../../reports/m1/acceptance.md) documents the 25 numeric phases, century replay and compatibility limits. Earlier unchecked technical items are historical work records. See the [M2 plan](2026-12-12-m2-tools-ui.md) for the next milestone.
**Task count:** 45 milestone tasks: M1-01 through M1-44 plus early funding task M1-07A. Per-task evidence and the latest completion records below track execution.
**Goal:** The supplied demo city evolves over simulated months and years with
credible population, treasury, utility service and statistics, verified headlessly
and in the existing MFC renderer.
**Architecture:** An MFC-free document-owned simulation session runs recovered
passes in original phase order over typed city state. UI and headless drivers
use the same session. Recovered scheduled frame work belongs to its transaction,
including original render-dependent random draws. Ordinary presentation repaint
does not repeat that numeric work.
**Stack:** C++17, Win32 x86, static MFC/CRT, MSVC 14.52.37025, CMake, CTest.
**Drivers:** Binary-as-specification, test-driven implementation, incremental delivery.

## 1. Scope, history and completion standard

This expands the M1 roadmap in the [reconstruction plan](2026-12-09-win32-mfc-reconstruction.md).
It covers all five requested workstreams and the financial accounting needed
to make treasury evolution meaningful. The existing [reconstruction design](../specs/2026-12-09-win32-mfc-reconstruction-design.md)
remains the program-level scope. The [clock design](../specs/2026-12-10-m1-clock-design.md)
and [live integration design](../specs/2026-12-10-m1-live-clock-design.md) describe
completed foundations, not a completed simulation.

M0 was accepted by the user on 2026-12-10. Preserve these completed changes:

| M1 ID | Completed work | Evidence |
|---|---|---|
| M1-01 | Calendar, five speeds, heartbeat coalescing, three independent random streams | `1c34429`; [Task 1 record](2026-12-10-m1-clock.md) |
| M1-02 | Document-owned live clock, timer/idle wiring, menu/accelerator routing, shared-view captions and lifecycle checks | `7118794`; [live integration record](2026-12-10-m1-live-clock.md) |

The M1 IDs below are a new milestone-wide index. They do not renumber M0 tasks
or turn the five roadmap workstreams into five implementation tasks.

### In scope

- Recover and implement the normal city-simulation phase schedule, including
  periodic work that affects later population, service, demand or finances.
- Power capacity, connectivity and powered flags; water production, connectivity
  and service state using recovered fields and rules.
- Traffic, pollution, land value, crime, police/fire coverage and population density.
- Funding, taxes, expenses, debt/interest and automatic financial rules needed
  for the loaded city to continue through annual boundaries.
- RCI demand, building occupancy, growth, abandonment and rubble transitions.
- Shared mutable state, deterministic replay, changed-map rendering and useful
  headless measurements.

### Outside M1

Full tool placement/editing UI, overlays, underground rendering, status/budget
panels, newspaper, scenario UI and disaster simulation remain M2. Audio remains
M3. Exact wall-time, animations, demo expiration and broad interaction parity
remain M4. Save-file writing is not added here. Simulation decisions that must
be resolved to continue a year are covered below; a complete budget dialog is not.

### Acceptance levels

1. **Recovered contract:** Each pass has an attributed entry point, state reads
   and writes, cadence, traversal order, integer semantics and RNG consumption.
2. **Local correctness:** Small independently derived cases match the original
   routine, including at least one adverse case for every meaningful branch.
3. **Integrated evolution:** Seeded demo runs remain internally consistent and
   show attributable utility/statistic/building/financial changes over years.
4. **Runnable behavior:** Live rendering follows committed city changes while
   pause, speed, multiple views and document lifecycle continue to work.

"Plausible" does not mean population must increase or treasury must stay positive.
A decline may be correct. M1 passes only with explained changes, conservation
checks, explicit reference comparisons and reproducible runs. Different outputs
must not be excused with a tolerance chosen after seeing the reconstruction.

## 2. Repository state when planning began

`simcity2000/data/CityFile.cpp` validates 21 known chunk formats, but currently
retains only MISC, ALTM, XTER, XBLD, XZON and XBIT in `CityModel`. The remaining
validated chunks are discarded. MISC remains raw. Live clock state is separate;
`CSimcityDoc::AdvanceSimulation()` advances its date without mutating the city.

Consequently, an implementation cannot start with a power flood and assume the
rest of the state exists. It must first establish metadata, underground data,
statistics layers, building definitions and runtime state ownership.

| State | Present now | M1 action |
|---|---|---|
| ALTM/XTER/XBLD/XZON/XBIT | Retained, renderer uses existing model | Preserve encoding; add evidence-backed accessors for simulation |
| MISC | 4,800 raw bytes | Decode required typed fields with offsets, widths, signedness and units documented |
| XUND | Validated, discarded | Retain for underground connectivity; establish actual water semantics |
| XTRF/XPLT/XVAL/XCRM | Each validates to 4,096 bytes | Retain; verify 64Ã—64 indexing and full-map mapping before using it |
| XPLC/XFIR/XPOP | Each validates to 1,024 bytes | Retain; verify 32Ã—32 indexing, scaling and interpretation |
| XROG | Validated, discarded | Attribute its simulation consumers before deciding whether to retain/use it |
| XMIC/XTHG/XGRP and other ancillary chunks | Validated, discarded | Retain those required by recovered passes; justify exclusions explicitly |
| Building definitions and occupancy | No simulation interface | Recover footprints, anchors, capacities, population/jobs and eligibility data |
| Random state | Pure core implementation exists | Own one explicit set of streams per session; recover initialization policy and call sites |

Array byte counts alone do not prove coordinate orientation, cell meaning,
interpolation or whether a layer is an input, cache, history or output.

## 3. Original dispatcher: confirmed addresses, unresolved meanings

The existing read-only decompilation of `0040EB0F` confirms that it increments
elapsed steps before dispatching `steps % 25`. There are 25 steps per month and
300 per year. The demo loads at step 9,610, January 1982, phase 10. Preserve
that nonzero phase; do not restart every loaded city at phase zero.

| Resulting phase | Observed call targets | Attribution status for remaining work |
|---|---|---|
| 0 | `004091CB`, `00463C4E`, `00463EEC`; conditional `00467A2B` / `00470B2E` | Date display confirmed; remaining side effects require recovery |
| 1 | `00458117` | Consumer/state audit required |
| 2 | `0045AD35` | Consumer/state audit required |
| 3â€“6 | `00429D26(0, 0..3)` | Arguments/order confirmed; meaning not assigned here |
| 7â€“10 | `00429D26(1, 0..3)` | Same |
| 11â€“14 | `00429D26(2, 0..3)` | Same; phase 12 also refreshes derived calendar fields |
| 15â€“18 | `00429D26(3, 0..3)` | Same |
| 19 | `00449DD0` | Consumer/state audit required |
| 20 | `00454F2E` | Consumer/state audit required |
| 21 | `00458959`, `00459429`, `0040F3DC` | Ordered calls confirmed; roles require recovery |
| 22 | Conditional technology/milestone/failure paths including `0040F806`, `0045A5E2`, `0040FE6C` | Separate simulation effects from UI/decision paths |
| 23 | `00497662`, `0040FE18`, `0040FE2D`, `0040FE42` | Audit boundary/UI work; do not label the entire phase a no-op |
| 24 | `00407FB7`, `0040FE03`, `0040FE57`, `004623EE` | Audit summaries and publication side effects |

This is a call-site inventory, not proof that every call runs unconditionally
or that a particular address is "the power pass". M1-03 establishes meanings,
guards, nested periodic work, shared globals and the complete normal-city path.
Generic BFS, guessed demand curves and familiar algorithms from other SimCity
versions are hypotheses until checked against this Windows demo.

## 4. Capability map and state contract

| Module | Responsibility | Implementation dependencies |
|---|---|---|
| city-state | Retained layers, typed metadata, definitions and coordinate mappings | File format and binary field evidence |
| reference-oracle | Original-routine input/output cases, provenance and RNG state | Attribution and safe isolated execution |
| simulation-session | Own city/state/clock/random; execute original ordered steps | city-state; completed clock core |
| power | Sources, capacity allocation, connectivity, powered-state publication | Definitions, session, network flags |
| water | Sources, capacity, pipes/coverage/service publication | Definitions, underground model, session |
| census-services | Population/jobs census, density, police/fire coverage | Occupancy, definitions, loaded funding |
| traffic-pollution | Transport demand/routes and pollution sources/spread | Census, network state, definitions |
| value-crime | Land value and crime calculations | The recovered versions of coverage, density, traffic and pollution inputs |
| finance-demand | Funding, receipts, costs, settlement and RCI demand | Typed economy state, census, statistics |
| building-evolution | Candidate evaluation, atomic footprints, abandonment/rubble | Demand, utilities, statistics, definitions |
| simulation-validation | Replay, phase traces, invariants, visual changes, acceptance | All applicable passes |

This table is a build dependency map. The simulation itself contains feedback:
growth affects census; census affects traffic and taxes; service/funding changes
feed the next pass. The original phase schedule determines which version of a
layer is read. Do not topologically reorder the game to match implementation order.

### Proposed files and ownership

All paths below are relative to the repository root. New filenames are planned
interfaces, not claims that those files already exist.

| Files | Owner/responsibility |
|---|---|
| `simcity2000/sim/CityModel.h` | Persisted tile/layer data retained by loader |
| `simcity2000/sim/SimulationState.h`, `SimulationState.cpp` | Typed mutable metadata and validated initialization |
| `simcity2000/sim/BuildingCatalog.h`, `BuildingCatalog.cpp` | Building/zone classifications, footprints and original tables |
| `simcity2000/sim/MapLayers.h`, `MapLayers.cpp` | Explicit coordinate/resolution mapping, not a general grid framework |
| `simcity2000/sim/SimulationSession.h`, `SimulationSession.cpp` | One authoritative city, metadata, clock and random owner |
| `simcity2000/sim/SimulationSchedule.h`, `SimulationSchedule.cpp` | Recovered phase dispatch and periodic guards |
| `simcity2000/sim/Power.h/.cpp`, `Water.h/.cpp` | Utility mechanics |
| `simcity2000/sim/Population.h/.cpp`, `Coverage.h/.cpp` | Census/density and service coverage |
| `simcity2000/sim/Traffic.h/.cpp`, `Pollution.h/.cpp` | Transport and pollution mechanics |
| `simcity2000/sim/LandValue.h/.cpp`, `Crime.h/.cpp` | Local desirability/statistics mechanics |
| `simcity2000/sim/Budget.h/.cpp`, `Demand.h/.cpp` | Accounting, funding and RCI rules |
| `simcity2000/sim/Funding.h/.cpp` | Loaded funding-to-service conversions shared by early consumers and later accounting policy |
| `simcity2000/sim/Growth.h/.cpp`, `BuildingMutation.h/.cpp` | Candidate selection and shared footprint mutations |
| `simcity2000/tools/Simulate.cpp` | Non-MFC headless executable using the real session |
| `simcity2000/tests/test_*.cpp` | Focused subsystem suites and integrated replay tests |
| `reports/m1/` | Checked-in evidence manifests, field tables and small numerical reference summaries |
| `work/m1/` | Ignored original memory captures, asset-derived fixtures, run reports and images |

During M1-13, `CSimcityDoc` replaces its separate `city_` and `clock_` storage with
one session. Calendar initialization uses validated load data; a bound clock is
never copied or moved. Its existing `City()` / `Clock()` views delegate to that
owner's completed calendar and live controls as described below. Do not keep
parallel mutable document and session copies. Raw MISC remains the original
load snapshot; typed runtime metadata is authoritative after initialization.
This does not imply save serialization.

### Session behavior

- `Load` validates an entire candidate model/state before replacing a running
  session. Presence of optional chunks is recorded so absent data is distinct
  from a legitimate zero layer. Initialization must match original load behavior:
  preserve, clear or recompute each field according to evidence.
- `Heartbeat`, `SetSpeed` and `TryAdvance` are the common UI/headless controls.
  A successful advance increments the existing clock once, runs the applicable
  ordered work for that resulting phase, then publishes a step result.
- Results distinguish advanced, not due, paused, clock limit, decision required
  and calculation failure. Results identify calendar changes and committed map
  changes. A tick counts as completed only after every applicable call for its
  phase completes and its state is published.
- Establish a correct staging baseline before optimizing: retain the step-entry
  semantic state and perform phase mutations in a private candidate. City/state,
  completed simulation time, counters and RNG changes become committed together.
  Rendering and reports do not read a partially executed candidate.
- Keep exactly one authoritative live `SimulationClock` for pacing. Every
  heartbeat and speed command, including while blocked, goes to that clock once.
  A candidate never owns a copied clock. At tick start, its existing `TryStep`
  advances provisional simulation time once; remember a time-only checkpoint.
  During suspension, only the candidate observes that provisional tick. Public
  calendar snapshots report the last completed time, while public speed state
  reflects current live controls. M1-13 adapts the document's read-only Clock
  access to that distinction rather than exposing a provisional calendar.
- A required decision retains that candidate and a continuation cursor at the
  interrupted operation. Resolving it resumes the remaining work in the same
  tick without another clock increment, repeated debits or duplicate random
  calls. Repeated attempts without a decision do nothing. Timer/speed inputs
  received while blocked retain the existing coalescing behavior; they do not
  create a catch-up queue or restart the phase.
- Resolving a decision queues its answer once. `TryAdvance` resumes the retained
  candidate without another `TryStep`; if the current live speed is Pause, it
  stays suspended until a running speed is selected. Completion updates committed
  time but never assigns a copied clock, preserving speed, heartbeat phase and
  one coalesced future step. Subsequent ticks use the live clock normally.
- A calculation failure discards the candidate, restores the step-entry semantic
  state including simulation time and RNG, and marks the session terminally
  failed. Later idle calls cannot retry it. Report the attempted tick, phase,
  call and reason separately from completed steps; keep rendering the last
  committed city. Recovery requires an explicit reload. This rollback is
  reconstruction error handling, not a claimed original game mechanic.
  Optimize copies only after equivalent behavior is proven.
- Time rollback uses a session-owned time-only checkpoint/restore operation on
  the live clock; it cannot reset or copy pacing fields. Incoming control inputs
  are not rolled back. No arbitrary test-only clock setter is exposed. An
  authentic recovered game-ending condition is a separate terminal outcome:
  commit its valid final effects as recovered, then stop; do not treat it as
  a calculation failure or roll its effects back.
- Headless unpaced runs select Swallow, supply its initial heartbeat, then call
  the same `TryAdvance` path for the requested number of steps. No second
  monthly-update implementation or test-only state setter is introduced.
- Scratch buffers, counters and RNG state belong to the session or explicitly
  scoped pass context. Tile scan order and original RNG call counts are part
  of the contract. UI paints, menu updates and additional map views consume no
  accidental simulation RNG values. M1-03 found deliberate RNG draws inside
  scheduled budget/UI wrappers and advisory/event paths. Preserve required
  compatibility draws at the model/event boundary even when presentation/audio
  is deferred. Original environment guards (such as iconic state suppressing
  budget presentation) are explicit recorded inputs/policy, not invisible reasons
  to compare different random histories. Phase23 registered-view order, receiver
  zoom and global active-view context likewise affect scheduled frame draws.
  Replay invariance assumes equal policy and equal recorded view environments.
- Passes use the recovered signedness, narrowing, saturation and wrap behavior.
  Wider intermediates may prevent host-language undefined behavior but must
  reproduce original results. Preserve original in-place versus buffered updates.

### Decisions, disasters and deferred UI

Research must identify auto-budget, loans, debt maturity, bankruptcy, technology
unlocks and other callbacks reachable from normal city progression. Their state
effects are M1 work even when their full dialogs are M2. A deferred dialog is
not permission to skip a financial debit or prerequisite update.

For a required choice, the core returns a typed pending decision and stops
advancing until it is resolved. The headless runner accepts an explicit recorded
decision script; the live adapter may use a minimal existing-message-box choice
where necessary. Automatic behavior follows loaded options and recovered rules.
No hidden auto-loan, unlimited funds or forced positive growth is allowed.

Primary demo replays keep loaded settings unless a declared script changes them.
If a long run requires decisions, every choice and its tick are part of the run
input, and original comparisons use the same choices. Separate synthetic runs
exercise manual-policy stopping and automatic-policy continuation. Disaster and
scenario branches may be disabled only in explicitly named baseline scenarios;
normal-city dependencies cannot be reclassified as M2 to make a test pass. Each
run manifest identifies the applicable M1 branch policy. Coverage claims concern
that declared normal-city policy; deferred disasters are not presented as supported.

## 5. Evidence, tests and commands

### Evidence required before a pass implementation

Each research task writes a small contract under `reports/m1/` containing:

1. Binary hash, function/call-site addresses and attribution confidence.
2. Every consumed/published field: offset, width, signedness, units, coordinates,
   lifetime, initial value provenance and whether the field is a cache.
3. Phase/cadence/guards, scan order, neighbor order, table constants, capacity
   allocation order, boundary behavior and numeric conversion rules.
4. Random streams read, seed/state before and after, call order and output masks.
5. Independent small reference cases and how to reproduce them, including
   adverse inputs and original pass input/output summaries.
6. UI/event/decision effects, required state dependencies and any excluded path.

Prefer isolated emulation of the original arithmetic/pass with captured inputs.
Use bounded original-runtime observation where emulation cannot represent the
required environment. Record adapter/stub effects explicitly. A stub that supplies
the behavior being tested is not an oracle. Existing `tools/probe_win32_random.py`
is a pattern for bounded original execution and binary identity checks, not a
ready-made whole-city simulator.

Do not invent output constants in this plan. The research tasks are executable
work with named outputs; a dependent task starts only when its constants and
fixtures are recorded. If recovery changes scope or dependencies, amend the
affected tasks before writing implementation. This avoids a detailed-looking
plan filled with unsupported formulas.
If domain research uncovers additional required fields, add a separate typed
state/loader extension subtask before that pass, with its own input reference
and initialization tests. Do not hide new state initialization inside an
algorithm or quietly treat a discarded field as zero.

Before the complete engine exists, original comparisons use an equivalent-input
boundary immediately before the compared pass: the same captured city,
metadata, relevant prior layers and random state. Equal seeds and an equal city
file do not make partially implemented and original month-long runs equivalent.
Early demo-cycle checks therefore compare aligned pass invocations or a proven
input-stability scenario; standalone partial-engine month runs establish
invariants only. Full trajectory comparisons begin after the applicable passes
and decision inputs are implemented.

### Test ownership

- Existing core tests own calendar, RNG arithmetic and file-format behavior.
- New pass tests own original input/output cases at the cheapest headless boundary.
  Use asymmetric maps, boundary tiles and multi-tile buildings to expose indexing.
- Integration tests own schedule order, initialization, prior-phase data visibility,
  RNG consumption, feedback and session isolation.
- Existing MFC startup checks own timer/menu/document lifecycle; extend them
  only for new session ownership and map publication risks.
- Multi-year tests own determinism and city evolution, not every individual
  pass formula. Avoid duplicating a reference case at every layer.

Synthetic fixture generators may be committed. Original city files, tables,
graphics, raw memory snapshots and asset-derived full-state fixtures stay ignored.
Commit provenance manifests and limited numerical expectations; do not publish
copied game resources to make tests self-contained.

### Commands

Existing verification, executable from the repository root:

```powershell
cmake --build build --config Debug
ctest --test-dir build -C Debug --output-on-failure
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
git diff --check
```

The existing configured build uses `simcity2000/` as its source directory.
For a new checkout, use the repository's Visual Studio Win32 configure command
with `-DSC2K_DEMO_DIR=work/win95`; do not configure against the repository root.

M1-12 provides this CLI. Create the output directory before running it.

```powershell
build/bin/Release/simcity2000_simulate.exe --city work/win95/DEMOCITY.SC2 --ticks 3000 --seed-game 1 --seed-crt 1 --seed-feedback 1 --growth-root-cost 0 --report work/m1/demo-10y.json
```

It runs 3,000 simulation steps, which is ten years, not 3,000 months. Reports
include completed steps and stop reason so a paused/decision-blocked early exit
cannot be mistaken for success. M1-12 also defines a recorded decision-script
argument and a comparison option for two canonical reports.

For tasks below, add the named CTest suite and test source when first introduced.
Use `ctest --test-dir build -C Debug -R '^SuiteName$' --output-on-failure`,
then the complete Debug and Release suites at the relevant checkpoint.
`simcity2000/CMakeLists.txt` and `simcity2000/tests/CMakeLists.txt` are build-registration
files in addition to the substantive files listed per task.

## 6. Ordered tasks

Each unchecked implementation task uses RED â†’ GREEN â†’ REFACTOR: add the named
failing case first, confirm the intended failure, implement the recorded rule,
verify the focused suite, then commit the coherent change. Research tasks verify
their evidence against the original instead of manufacturing a failing unit test.
All unchecked tasks have **Doubt: yes**; review the part that their tests cannot
prove, especially attribution, state lifetime and ordering. Most tasks affect
two to five substantive files; split a task further if evidence makes it larger.
M1-07A is an explicit early funding prerequisite added during plan review; other
numbered IDs are retained for stable references.

### M1-01 and M1-02: completed foundations

- [x] M1-01: clock and explicit random core; retain its existing tests.
- [x] M1-02: live MFC clock integration; retain all 13 current CTests.

### Phase A: recover the state and execution contract

#### M1-03: Recover the full normal-city dispatch contract

**Depends on:** M1-01/02. **Scope:** research, small.
**Status:** Complete 2026-12-10; [structural schedule and evidence](../../../reports/m1/schedule.md).

- [x] Statically recover the dispatcher, direct scheduled entries and nested
  cadence/decision guards. Classify entries by state-changing subsystem or
  UI-only responsibility; leave internal algorithms to their named later
  recovery tasks rather than recovering the whole simulation here.
- [x] Write `reports/m1/schedule.md`: structural phase table, guards, direct
  state accesses and an indexed worklist assigning unresolved internal routines
  to later domain tasks, including entries in phases 0 and 22â€“24.
- [x] Verify static control flow for a 25-phase cycle starting at loaded phase
  10 and month/year guards. List runtime checks for M1-05. Update the attribution
  ledger only for roles already proven.

**Accept:** Every scheduled entry has an address, guard and assigned owner task;
no unresolved entry is silently excluded. This bounded structural survey does
not require every subsystem formula. It is the first remaining task.

#### M1-04: Recover persistent fields and load-time initialization

**Depends on:** M1-03. **Scope:** research, medium.

- [x] Audit `0042812B`, load/reset routines and pass consumers for MISC and
  ancillary fields: money, debt, tax/funding, demand, population/jobs, occupancy,
  utilities, counters, settings and histories used by the normal schedule.
- [x] Write `reports/m1/state-fields.tsv` and `state-initialization.md`, including
  byte order, width, signedness, units, valid range, ownership and reset policy.
- [x] Verify against decoded demo bytes and static loader/reset writes; list
  runtime post-load checks for M1-05. Classify
  every required value as loaded, derived, table-backed, transient or external;
  distinguish absent chunks from present zero data.

**Accept:** Each scheduled entry has an initialization-dependency inventory,
with unresolved domain details assigned to its later research task. No guessed
zero becomes an approved initial value. Runtime confirmation follows in M1-05.

#### M1-05: Establish reproducible original-pass reference captures

**Depends on:** M1-03/04. **Scope:** tooling/research, medium.

- [x] Add `tools/probe_win32_simulation.py` with explicit original-EXE identity,
  bounded execution, input manifest and output paths under `work/m1/`.
- [x] Prove the capture path on one integer pass and a phase-boundary case;
  identify every environment adapter and show it does not supply asserted outputs.
- [x] Capture and validate post-load state and the ordinary/month/year dispatch
  paths enumerated by M1-03/04. Keep unexecuted guards marked as static evidence.
- [x] Write `reports/m1/oracle.md` and reference-manifest format with binary hash,
  entry point, input hashes, seeds, output summaries and reproduction commands.

**Verify:** Repeat identical inputs twice for identical captured outputs and RNG
states; reject an unexpected binary or missing input. If a pass cannot run in
isolation, record a concrete bounded runtime-capture procedure for that pass.

**Accept:** Post-load state and structural dispatch evidence can be reproduced;
each reference has a bounded capture method, independent expected output and
an explicit record of unexecuted paths or environment substitutions.

### Phase B: retain and type the city state

#### M1-06: Retain the required simulation chunks

**Depends on:** M1-04/05. **Scope:** medium.

**Files:** `simcity2000/sim/CityModel.h`, `simcity2000/data/CityFile.cpp`,
`simcity2000/tests/test_city_file.cpp`.

- [x] Add failing `CityFile` cases proving XUND and required statistics/ancillary
  chunks survive decoding, using distinct nonzero bytes and missing-chunk cases.
- [x] Add fixed-size storage and presence information for the fields identified
  by M1-04. Preserve current validation and explicit initialization behavior.
- [x] Verify golden demo layer contents and transactional failure on malformed
  input. Original chunks excluded from storage have a documented reason.

**Accept:** Validated data needed by simulation is retained without changing
terrain interpretation or making every optional historical city invalid.

#### M1-07: Decode typed runtime metadata

**Depends on:** M1-04/06. **Scope:** medium.

**Files:** `simcity2000/sim/SimulationState.h/.cpp`, `simcity2000/tests/test_simulation_state.cpp`.

**Progress:** Fiscal slice implemented: signed treasury, bounded bond records and
active interest sum, accounting/history decoding, transactional load and clock
ownership. Saved settings now retain policy/option words and narrowed newspaper
selection without bool normalization. Saved population, population accumulator,
eight scan totals and the three RCI demand values are decoded independently;
derived census initialization remains open. Eleven industry records now retain
smoothed demand, percentage-point tax rates and native quantities; recovered UI
labels establish their order. Full Debug/Release builds and 14 CTests
passed those slices. Saved signed16 building tile counts and an explicit native
recount are now implemented; the recount remains separate from Load to preserve
initial utility ordering. This increment passes15 Debug/Release CTests. See
`reports/m1/runtime-state.md`. Remaining metadata and units/default contracts are
still open; this does not complete M1-07.
Saved weather bytes now have one runtime owner and feed the loaded maintenance
test through the correct support byte. Physical units, transition/index safety
and the other runtime metadata remain open; no weather progression is claimed.
XGRP now decodes all16x52 signed samples, with explicit native zero defaults when
absent and original demo snapshot verification. Table-backed graph maxima now
match loaded and absent native references; remaining derived initialization stays open.

**Table-data slice implemented:** The stdlib PE reader generates graph minima
from the hash-pinned supplied executable into ignored build output, with independent
table hash and provenance. No extracted values are committed. The MFC-free provider
is enabled only after successful current generation; missing asset configuration
exposes unavailable data even with stale headers, and unsupported input is rejected.
Graph maxima initialize after history, scanning all52 signed samples and finally
copying maximum0 to1..3. Explicit unavailable initialization preserves state.
Synthetic signed-limit/sample51/override cases and native loaded/absent hashes pass.
Debug and Release each pass15 CTests; a separate build matrix verifies assets,
no assets with retained header, and rejected unsupported input. See
`reports/m1/original-tables.md`. This foundation can serve M1-08's later tables;
all remaining M1-07 acceptance stays unchanged.

**Label slice implemented:** Runtime XLAB owns256 normalized25-byte records,
with the native23-byte length cap, terminator and preserved trailing bytes.
Absent labels use the explicit native6400-byte clear; raw input and presence
remain unchanged. Synthetic boundaries/reload/transaction tests and full native
present/absent hashes pass. Debug and Release each pass15 CTests. Remaining
metadata and derived initialization keep M1-07 open.

**Statistics-total slice implemented:** MISC10..13 retain the independent saved
land-value/crime/traffic/pollution accumulators with all32 bits preserved. They
are native map-score totals, not averages or values recomputed during Load.
Producer instruction bytes and original demo scalar values were verified;
limits, input preservation and transactional reload tests cover their decoder.
Map recalculation and consumer arithmetic remain in later domain tasks.

**Availability slice implemented:**17 signed calendar years and the special-area
byte now have a typed owner. MISC30's sign-extended low16 value is native mask
slot5, resolving its earlier provenance gap. The original base mask table is
provided through ignored hash-verified build output. Engine initialization skips
current slot5 and reproduces zero-year/policy/special-area rules, with explicit
unavailable state when tables are absent.530 original cases, repeated twice,
match all76 output bytes per case. Signed/narrowing/reload/transaction tests cover
metadata. See `reports/m1/availability.md`. Category mapping, menu effects and
scheduled announcements remain assigned to M1-08 and later domain tasks.

**Demographic metadata slice implemented:**20 interleaved population/support-total
records and three separate saved summaries have one typed owner. Loading retains
all32-bit values without rebuilding the summaries. Native consumer instructions
establish the record/summary relationship; physical support units and cohort labels
remain explicit research work. Synthetic ordering/boundary/transaction/reload
cases and all252 native demo bytes verify the decoder. This does not implement
the later demographic evolution pass or complete M1-07.

**Message-history slice implemented:** MISC916..999 now decode to six5-byte
article records and nine notices with two16-bit plus four8-bit fields. All saved
bits are retained at native widths, without struct-layout serialization or guessed
consumer units. Ordering/truncation/endpoint/transaction/reload cases and all102
native demo bytes verify the decoder. `reports/m1/metadata-remaining.md` enumerates
the remaining saved-field groups and distinguishes derived initialization; M1-07
remains open for that full remaining scope.

**Regional/neighbour slice implemented:** MISC20..23,29 and four records at438..453
retain full regional quantities, low16 controls, the previous first-sector total
and neighbour kind/quantity values. No feedback pass or label/resource lookup runs
during Load. Boundary/order/transaction/reload cases and all72 original loaded
bytes verify this owner; quantity units/control ranges remain later research.
M1-08 may proceed independently while the remaining M1-07 inputs are recovered;
building definitions are required for utilities and census, and do not depend on
completion of unrelated message/advisory metadata.

**Remaining saved-input batch implemented:** Typed ownership now covers all97
native assignment groups consuming MISC1..1043, including packed viewport,
controls/events, support/feedback values, sixteen sector counters and the five
entries beside demand.116 original load bytes match FNV2F3F07AE; boundary/order/
transaction/reload cases and the native assignment patterns pass. Unresolved
physical meanings retain explicit native-address names. This closes missing
saved-input retention, not domain-unit recovery or full initialization. See
`reports/m1/metadata-remaining.md` for the remaining M1-07 contracts.

**Post-utility terrain stage implemented:** `AccumulateTerrainSupport` matches
00429351..00429520 across four repeated full-map native references, including
signed16 wrapping, explicit scratch seeds, secondary row32 aliasing and native
XBIT08 marking at half coordinates within the128-wide tile plane. Debug/Release
each pass18 CTests and the asset-free terrain test passes. It neither invokes
utilities nor performs complete session initialization; M1-07/09 remain open.
See `reports/m1/terrain-support.md`.

**Combined initial-utility stage implemented:** `InitializeUtilityState` now
matches the complete native004292BA, including the XTXT/XBLD marker count,
three reset counters, power then water then terrain support, terminal resets
and signed bond-rate aggregate. Four repeated native full scalar/scratch/XBIT/
CRT references match independently expressed C++ fixtures; all193 initializer
instructions/674 bytes match the PE. Typed utility outputs remain unavailable
until this pass publishes, and water predicate/bond sum retain their existing
single owners. Solar failure and oversized bond count preserve city/state/
scratch/RNG. Fresh research and implementation reviews found no actionable
issues. This is still a bounded initializer slice: explicit scratch inputs,
full session ownership and remaining domain semantics keep M1-07/09/10 open.
See `reports/m1/initial-utilities.md`.

- [ ] Add `SimulationState` cases for each recovered field's signed/unsigned
  limits, loaded settings, absent-derived initialization and rejected values.
- [ ] Implement validated initialization from retained data; preserve raw MISC
  as the input snapshot and assign one authoritative runtime owner per field.
- [ ] Verify original post-load scalar summaries for the demo and prove a failed
  initialization does not replace an existing state.

**Accept:** Treasury can represent debt/negative values correctly; counts,
funding and demand have recovered units, and no padding-dependent serialization
or reinterpret-cast field layout is used.

#### M1-07A: Recover and implement effective funding inputs

**Depends on:** M1-04/05 and M1-07's implemented accounting/settings decoder.
**Scope:** medium; precedes utility/service consumers.

**Execution clarification:** Funding recovery may proceed while M1-07 remains
open. Its inputs are the already decoded accounting rate words and explicitly
identified native modifiers; it does not require unrelated histories, availability
or complete post-load utility initialization. M1-07's funding-unit acceptance
uses M1-07A's results. Keep all remaining M1-07 requirements open and complete
them before claiming a fully initialized session; this changes execution order,
not either task's acceptance criteria.

**Files:** `simcity2000/sim/Funding.h/.cpp`, `simcity2000/tests/test_funding.cpp`,
`reports/m1/funding.md`.

**Status:** Complete as the early pure funding-input contract. Native references
cover136 station conversions,54 demographic coefficients and1001 maintenance
predicates, including CRT draw counts/states. The241 encoded accounting/modifier
uses are attributed across53 functions; the utility computation audit found no
selected-rate capacity multiplier. Loaded/default/current-rate tests, signed
limits, explicit draw requests and accounting side-effect checks pass. Debug and
Release suites pass15 checks, with final focused Funding assertions also passing.
Independent implementation and acceptance review found no actionable issue.
See `reports/m1/funding.md` and `reports/m1/funding-consumers.md`.

Full coverage/demographic map updates, periodic support production, accounting
and maintenance mutations remain later tasks. M1-36/39 explicitly retain scan
eligibility, preceding feedback gates, map side effects and complete RNG order;
this task's completion does not claim those consumers are connected.

- [x] Recover the conversions from loaded funding/settings to effective service
  inputs used by utilities, police/fire or other consumers. Distinguish selected
  allocation, effective strength and accrued expense; record original read cadence.
- [x] Capture original conversion cases, then add failing `Funding` cases for
  loaded/default settings, zero/full/intermediate funding and original limits.
  Implement those conversions without performing budget settlement.
- [x] Verify reference strengths/inputs and prove repeated evaluation has no
  treasury/debt side effect. Consumers use this contract before M1-30/31 adds
  periodic accounting and policy feedback.

**Accept:** Early power/coverage implementations have verified effective funding
inputs. They do not depend on later accounting that itself consumes statistics.

#### M1-08: Recover building definitions and footprint identity

**Depends on:** M1-04/05. **Scope:** medium; split table families if recovery is large.

**Files:** `simcity2000/sim/BuildingCatalog.h/.cpp`, `simcity2000/tests/test_building_catalog.cpp`,
`reports/m1/buildings.md`.

**Progress:** Initial footprint sources audited in `reports/m1/buildings.md`.
The size helper reads only144 signed16 entries for IDs0x70..0xFF; earlier bytes
at the same apparent table base include other data such as movement vectors.
Two transport ranges have an explicit2x2 path. Rotation corner markers use
four16-bit entries per row. Four helper listings match966 native instructions.
The native query probe now repeats3880 cases: all byte IDs/rotations, controlled
footprints/zone nibbles, transport parity, malformed markers and borders. All1920
controlled interior queries normalize correctly;276 border queries trap native
out-of-grid reads and supply no invented coordinates. The read-only fixture uses
native axes, now confirmed against file/model order in the coordinate follow-up.
Catalog geometry is implemented below; classification/capacity/population/job
contracts remain open. Per-tile utility
capacity must not be silently converted to per-anchor capacity.

**Size lookup slice implemented:** `BuildingCatalog::FootprintSize` matches all256
native byte-ID size results. It rejects arguments outside the byte domain, uses
native lower-ID code branches and caches the optional verified high-ID table.
No extracted table is committed. Missing assets leave high-ID sizes unavailable,
including after reconfiguration with a stale generated header. Debug/Release each
pass16 CTests;15 extractor checks and the separate availability matrix pass.
This accessor does not classify occupancy or validate footprints. Corner/origin,
classification and capacity/population/job contracts keep M1-08 open.

**Origin-query slice implemented:** `QueryOrigin` matches3880 native cases,
including276 unsafe native reads mapped to unavailable and all1920 controlled
interiors. The original corner provider is hash-verified and ignored. Read-only
queries use checked tile coordinates and retain native ordered marker mutations;
no footprint-ownership validation or occupancy classification is implied. Those
contracts and remaining domain lookups keep M1-08 open.

**Zone-building definition slice implemented:** All86 IDs0x70..0xC5 have native
growth-class/state/base-scan-weight lookups. The growth class remains separate
from physical size; scan units and caller eligibility remain explicit. Three
original tables are hash-verified into ignored output.516 repeated native class/
weight/state-counter cases and all86 C++ definitions verify the relationship.
Debug/Release each pass17 CTests;19 extractor checks and the missing-assets matrix
pass. Facility classifications/capacities, ownership and remaining census units
keep M1-08 open; the full zone-evolution/census passes remain later tasks.

**Power contribution slice implemented:** Native per-eligible-tile plant inputs
are available through a pure catalog conversion for0xC6..0xCF.3016 repeated native
cases verify constants, altitude/weather arithmetic, CRT counts/states and the
ready-zero/missing-draw distinction. Solar bytes91..109 explicitly reject the
native zero divisor; negative nonzero divisors retain defined native behavior.
C++ matches the complete native outcome hash; Debug/Release each pass17 CTests,
including the catalog test without table assets. Network eligibility, demand,
traversal and policy totals remain M1-14/17; this is not a completed power pass.

**Station-source slice implemented:** The read-only police/fire query retains
0045AD35's interior scan, XZON80 gate,32-cell source coordinates and powered flag.
It reuses the existing funding strength contract.2688 repeated native call-input
cases match C++; populated excluded borders and signed extremes are checked.
Debug/Release each pass17 CTests and the asset-free catalog test passes.
Coverage spreading, general ownership and remaining classifications keep M1-08
open; see `reports/m1/buildings.md`.

- [ ] Recover classifications and table sources required for plants, pumps,
  stations, transport, zones and occupied buildings; identify anchors, rotations,
  per-building versus per-tile values and reserved IDs.
- [ ] Add `BuildingCatalog` cases for multi-tile footprints, edge placement,
  orientation, capacity/population/job lookup and unsupported identifiers.
- [ ] Implement evidence-backed lookups. Load original data from supplied assets
  where appropriate; do not check in an extracted resource table.

**Accept:** Utilities and census identify eligible tiles/buildings in each
consumer's recovered units. Per-tile utility contributions must not be collapsed
to one footprint anchor. Unrelated terrain, zone and building bits are preserved
by classification accessors.

#### M1-09: Define statistics-layer mapping and scratch lifetime

**Depends on:** M1-03/04/06. **Scope:** medium.

**Files:** `simcity2000/sim/MapLayers.h/.cpp`, `simcity2000/tests/test_map_layers.cpp`,
`reports/m1/layers.md`.

**Progress:** Native allocator and captured row pointers confirm tile index
x*128+y, matching the renderer without a transpose.1280 row bindings across all15
captured tile/statistics planes confirm row strides and native orientation.
`TileIndex` now checks128-tile coordinates before arithmetic; asymmetric impulses,
corners and signed out-of-range cases pass. Catalog origin queries use this
mapping and match the native fixture matrix. Checked64-/32-cell conversions now match16384 native-derived tile pairs, and
fixed views of one128x128 signed16 scratch allocation match22528 native offsets.
Secondary32 aliases physical rows32..63; it is not an independent buffer. The
scratch owner requires an explicit complete seed. Native pollution/crime loops
provide repeated buffered-versus-in-place counterexamples, with the phase
read/write ledger in `reports/m1/layers.md`. Debug/Release each pass17 CTests and
asset-free mapping/catalog checks pass. Complete pass lifecycle wiring, C++
buffered-pass references, absent-plane contracts and canonical scratch startup
policy remain open.

- [ ] Recover 128-, 64- and 32-cell mapping, orientation, rounding, edge rules
  and the source/destination/scratch relationship for each layer.
- [ ] Add `MapLayers` cases using asymmetric impulses at corners, boundaries
  and neighboring coarse cells, plus buffered-versus-in-place reference cases.
- [ ] Implement explicit conversions and fixed-size scratch ownership without
  introducing a configurable general-purpose grid framework.

**Accept:** Passes cannot accidentally sample a transposed map or overwrite
inputs that the original reads from the previous phase.

### Phase C: one shared engine for live and headless use

#### M1-10: Introduce the authoritative simulation session

**Depends on:** M1-01, M1-07/08/09. **Scope:** medium.

**Foundation execution clarification:** The completed typed-input retention,
combined004292BA initialization/recount contract, original table providers and
explicit scratch ownership permit the session owner foundation now. Remaining
M1-07/08/09 domain semantics and pass lifetimes remain required for full M1-10
completion. Load requires explicit random/scratch inputs and rejects missing
uninitialized statistics/object planes rather than assigning guessed defaults.
Move live pacing out of copied metadata; retain remembered MISC1019 separately.
A successful reload replaces the clock only after all initialization succeeds;
a failed reload preserves semantic state, live pacing and terminal status.
Const views last until successful reload/step publication or reset. Initial
advancement may dispatch only real recovered phase1 power and phase20 water;
every unsupported phase returns a terminal attempted-tick/call error and restores
time only. Such partial execution is never counted as complete M1-10/11 or a
successful city month. Decision continuation remains its explicit later gate.
Fresh plan review found no fundamental conflict after these clarifications.

**Files:** `simcity2000/sim/SimulationSession.h/.cpp`, `SimulationClock.h/.cpp`,
`simcity2000/tests/test_simulation_session.cpp`.

**Foundation implemented:** Session Load owns a private committed city/metadata/
scratch/RNG snapshot and one separate live clock. Explicit input copies,
combined utility initialization then recount, original table requirements and
unresolved missing-plane rejection are implemented. Real phases1/20 publish
power/water; every unsupported phase is a terminal attempted-tick/call error
with time-only rollback. Tests cover actual demo load at phase10, independent
RNG draws, failed reload preserving pending work, pause/limit and reload recovery.
Remembered speed now has its own typed field. This leaves decision suspension,
continuations and the remaining schedule coverage open; no full M1-10/11 box is
checked by this foundation. See `reports/m1/session.md`.

- [ ] Add `SimulationSession` tests for transactional load, independent cities,
  explicit seeds, pause/limit outcomes, retained loaded phase and staged publication.
- [ ] Own city, metadata, clock, scratch and all random streams in the session;
  define read-only access and the explicit step/decision/error result contract.
- [ ] Verify two sessions cannot affect one another through globals, counters,
  scratch buffers or the host CRT's random state. A blocked candidate and a
  committed render snapshot have explicit lifetimes within the same owner.
  Time-only rollback does not overwrite newer live speed/heartbeat state.

**Accept:** There is one owner for every mutable simulation field and one route
for advancing a simulation step. No session claims to run unimplemented passes.

#### M1-11: Implement the recovered phase scheduler

**Depends on:** M1-03/05/10. **Scope:** medium.

**Files:** `simcity2000/sim/SimulationSchedule.h/.cpp`, `SimulationSession.cpp`,
`simcity2000/tests/test_simulation_schedule.cpp`.

- [ ] Add `SimulationSchedule` trace cases for loaded phase 10, month/year
  boundaries and conditional cadences. Include a decision after an earlier
  mutation/RNG call, repeated unresolved attempts, one-time continuation, and
  failure after an earlier mutation followed by attempted idle retry.
- [ ] In the blocked-decision case, deliver multiple heartbeats and a speed
  change, resolve the choice while paused, then resume. Prove current speed,
  coalesced future work and one-time tick completion survive candidate publication.
- [ ] Route actual implemented passes in the recovered order after one clock
  increment. Keep `reports/m1/schedule.md` coverage explicit as passes are added;
  no no-op stub is counted as a completed simulation pass.
- [ ] Compare order, guards and random-state transitions with the reference trace.
  Keep a bounded diagnostic trace available to the genuine headless runner.

**Accept:** No scheduler branch increments the calendar twice, reorders pass
effects for convenience or loses an error under an idle/no-change result.
Decision resumption does not repeat prior effects; failure publishes no partial
state, restores time/RNG and remains terminal until reload.

#### M1-12: Add the headless simulation runner and canonical reports

**Depends on:** M1-10/11. **Scope:** medium.

**Files:** `simcity2000/tools/Simulate.cpp`, `simcity2000/tests/test_simulation_runner.cpp`,
`simcity2000/CMakeLists.txt`.

- [x] Add `SimulationRunner` cases for an exact requested step count, invalid
  input/seed, output failure, recorded decisions and early stop detection.
- [x] Implement the CLI in section 5, an explicit decision-script option and
  report comparison. Drive Swallow through the shared `TryAdvance` path.
- [x] Emit input/config hashes, build/contract version, seeds/final RNG state,
  completed ticks, dates, phase, stop reason, scalar/layer summaries and a
  canonical semantic-state digest. Report an in-progress decision/attempted failed
  tick separately; neither counts as completed. Never hash raw C++ object memory.

**Accept:** Two fresh identical runs compare identically. Timing, pointers,
padding, UI state and elapsed wall time are excluded from the semantic digest;
those measurements may be reported separately. Early stop exits distinctly.

#### M1-13: Move the MFC document onto the shared session

**Depends on:** M1-02/10/11. **Scope:** medium; one ownership migration.

**Files:** `simcity2000/app/SimcityDoc.h/.cpp`, `SimcityApp.cpp`, `ClockSmoke.cpp`.

- [x] Extend the launch check to require document/session agreement across
  close/reload, independent documents, shared views and blocked/error outcomes.
- [x] Delegate existing City/Clock, heartbeat, speed and step handling to the
  session. Remove duplicate mutable city/clock ownership from the document.
- [x] Preserve current menu, timer, modal, pause, saturation and title behavior.
  Keep completed-calendar publication distinct from live pacing state; surface
  terminal errors once without an idle retry/report loop. Keep the calendar
  runnable as real passes are connected in subsequent tasks.

**Accept:** All existing MFC lifecycle checks pass; UI/headless advancement use
the same engine. No partial-pass checkpoint is described as completed M1.

### Phase D: utility networks

**Execution dependency clarification:** Source research uses M1-03's completed
cadence contract; it does not depend on the executable scheduler in M1-11.
Power-relevant metadata, plant conversions and tile mapping are already available,
so isolated source/propagation work may proceed while unrelated M1-07/08/09 scope
remains open. Complete the M1-14 native network gate before M1-15/16 translation.
M1-17 still requires the real scheduler/session and all original publication,
stale-flag, cadence and equivalent-input comparisons. This corrects a research
ordering cycle without counting any unimplemented initializer or pass as complete.

#### M1-14: Recover power sources, connectivity and allocation rules

**Depends on:** M1-03/05, power-relevant M1-08 lookups and verified tile mapping.
**Scope:** research, medium.

**Files:** `reports/m1/power.md`, reference manifests, `reports/win32_functions.tsv`.

**Completed:** Full source/traversal/queue contract and16 repeated complete
original-routine references, including exact shortfall service and actual ring
overflow. Original queue has511 usable entries and drops the oldest on overflow;
source cells consume allocation budget and may cause repeat root traversals.
See `reports/m1/power.md`. Only original reference generation is complete here;
this research entry does not itself claim reconstruction or session publication.
The isolated implementation is recorded under M1-15/16 below.

- [x] Attribute plant capacities/availability, transmission and building
  connectivity, powered-bit masks, demand units and publication cadence.
- [x] Establish original neighbor/traversal order, capacity exhaustion priority,
  diagonal/crossing behavior and multi-tile source accounting. Confirm BFS/flood
  rather than assuming it from the roadmap wording.
- [x] Capture sufficient, insufficient, disconnected, map-edge and two-source
  original reference cases, including unrelated XBIT bits and RNG use.

**Accept:** The power contract predicts which loads receive service under a
shortfall, not just the size of the connected component.

#### M1-15: Implement power-source accounting

**Depends on:** M1-14 and completed power-input slices of M1-07/07A/08.
**Scope:** medium.

**Files:** `simcity2000/sim/Power.h/.cpp`, `simcity2000/tests/test_power.cpp`.

**Completed:** `RebuildPower` gathers eligible source/demand inputs in the native
root/neighbor order and publishes unboosted capacity plus the native load metric.
All17 full-routine reference hashes match, including loaded weather/policy values,
per-tile multi-tile source contributions and repeat-root accounting. Undefined
solar input rolls back flags/RNG. Debug/Release each pass19 CTests and asset-free
Power passes. The function remains isolated; M1-17 session publication is open.
See `reports/m1/power.md`.

- [x] Add failing `Power` cases for original capacity/demand units, unavailable
  sources, weather/policy-dependent values and per-eligible-tile contributions
  within a multi-tile plant. These native routines do not gate on year, unlocks or funding.
- [x] Implement source inventory and capacity accounting with recovered limits
  and integer behavior, reading the recovered loaded weather/policy inputs.
  Do not invent funding/year/unlock modifiers absent from the native pass.
- [x] Verify original scalar outputs and explicit zero-source behavior.

**Accept:** Per-root capacity/load accounting reconciles with eligible visited
tiles and the native root scan, including repeated-network accounting where
late unpowered sources start another traversal.

#### M1-16: Implement power propagation and capacity allocation

**Depends on:** M1-15 and completed coordinate/storage contracts from M1-09.
**Scope:** medium.

**Files:** `Power.h/.cpp`, `simcity2000/tests/test_power.cpp`.

**Completed:** Exact served tile sets and scalar/CRT outputs match all17 native
references. The actual internal511-usable queue additionally matches five direct
native pop/reset/overflow/wrap observations. A1024-slot mutation that the network
hashes missed now fails this test, as does reset without clearing pending work.
Bounds, unrelated XBIT bits and failure staging are verified. Full Debug/Release
and asset-free Power checks pass. No session cadence or live rendering claim is
made by this task; M1-17 remains unchanged.

- [x] Add failing `Power` reference cases for disconnected components, exhausted
  capacity, neighbor order, loops/crossings and edge coordinates.
- [x] Implement the recovered traversal using bounded storage; retain original
  visit/allocation order and source-sharing rules, including the512-entry ring
  queue's overwrite-oldest overflow behavior.
- [x] Compare served loads and remaining capacity against original outputs.

**Accept:** No reconstruction-introduced wraparound or repeated-visit inflation
occurs. Native repeated-root and queue-overflow effects remain intact; a shortfall
serves the original priority set rather than an arbitrary set of equal size.

#### M1-17: Publish powered flags through the real session

**Depends on:** M1-11/16. **Scope:** medium.

**Files:** `Power.cpp`, `SimulationSchedule.cpp`, `simcity2000/tests/test_simulation_session.cpp`.

- [ ] Add `SimulationSession` cases where a previously supplied component loses
  capacity/connectivity, proving stale power flags clear at the correct phase.
- [ ] Commit recovered XBIT masks and utility totals while preserving unrelated
  bits; wire the pass at its attributed cadence.
- [ ] Run a seeded partial-engine demo month for invariants. Compare power
  invocations at captured equivalent-input boundaries with the original,
  including idempotent recomputation when inputs are unchanged.

**Accept:** Power is a live session result, not an isolated flood helper.

#### M1-18: Recover the water model

**Depends on:** M1-03/05/06 and completed water-relevant M1-08/mapping inputs.
**Scope:** research, medium.

**Files:** `reports/m1/water.md`, reference manifests, attribution ledger.

**Execution clarification:** As with power research, source recovery relies on
M1-03's established cadence rather than an executable scheduler. Isolated water
accounting may consume supplied power flags before M1-17 is complete. Full
M1-20 publication and the real power-loss phase-lag sequence explicitly retain
M1-17 and the actual session/scheduler gates. Complete this native water gate
before translation; catalog per-tile inputs alone do not prove network behavior.

- [x] Establish XUND pipe semantics, pump/source definitions, availability,
  elevation/fresh/salt-water rules, supply/demand units and power dependencies.
- [x] Locate actual service/storage fields; do not assume water is represented
  by the same XBIT mask or the same algorithm as power.
- [x] Capture dry source, unpowered pump, disconnected pipe, loop, boundary and
  capacity-shortfall cases, plus clearing and initial-load behavior.

**Accept:** Every water output and dependency has a field/cadence reference.

**Evidence:** `reports/m1/water.md`; complete native rebuild captured twice for
48 fixtures, including stored/refilled tanks, rotation, unsigned wrapping and
unpowered member sources. Input/output hashes and seven PE listings verified;
five publication rejection controls passed. Independent review corrected the
initial-load caller attribution. C++ water and live publication remain open.

#### M1-19: Implement water-source and demand accounting

**Depends on:** M1-18, completed water-input slices of M1-07/07A/08, and
supplied powered flags or the isolated M1-15/16 power output. **Scope:** medium.

**Files:** `simcity2000/sim/Water.h/.cpp`, `simcity2000/tests/test_water.cpp`.

- [x] Add failing `Water` cases for each recovered source/availability branch,
  multi-tile counting, power loss and capacity/consumption units.
- [x] Implement supply/demand calculations from typed state and catalog data.
- [x] Verify exact original outputs, including dry/no-source conditions and
  any recovered seasonal or elevation constraints.

**Accept:** Water availability follows original conditions without a guessed radius.

**Evidence:** Isolated `RebuildWater` stages working flags, uses existing catalog
contributions and the recovered shared FIFO, and returns native supply/ratio/F4
predicate. All48 native full-plane/scalar checksums match; source cases include
multiple source tiles, unpowered roots/members, tanks and dry conditions. Initial
tests failed for the missing API, then passed after implementation. All20 CTests
pass in Debug and Release; asset-free Water also passes. Fresh independent review
found no actionable issues. Heap-copy staging is the initial correctness-first
baseline; only XBIT is committed. M1-20 phase publication/lag remains open.

#### M1-20: Propagate and publish water service

**Depends on:** M1-09/11/17/19. **Scope:** medium.

**Files:** `Water.cpp`, `SimulationSchedule.cpp`, `simcity2000/tests/test_water.cpp`,
`simcity2000/tests/test_simulation_session.cpp`.

- [ ] Add failing connected/disconnected, shortfall and stale-service reference
  cases; retain asymmetric coarse/fine mapping examples.
- [ ] Implement the attributed traversal/coverage and commit its service fields
  at the correct phase with recovered buffering and bit preservation.
- [ ] Verify equivalent-input captured utility invocations and a scripted
  power-loss-to-water-loss sequence with original phase lag. Do not compare
  unmatched full-month states while other original passes are absent.

**Accept:** Utility totals, fields and service-loss behavior reconcile together.

### Phase E: city statistics and their inputs

**Combined phase2 execution clarification:** Complete native0045AD35 recovery
and equivalent-input captures can establish map formulas using explicit loaded
layers before phase21 census or traffic routing is translated. Its completed
coverage/density portion supplies the relevant M1-21 gate for M1-22 and the
phase2 portion of M1-23; pollution sources supply the relevant M1-24 gate for
M1-26. Value/crime research uses those actual native stage outputs rather than
requiring their C++ implementations first. Keep census/traffic requirements and
all unrecovered inputs open. Translate the complete phase2 order, preserve its
scratch/view and prior/current-map dependencies, then publish it through the
shared session; do not schedule its maps as independent monthly passes.
`reports/m1/statistics.md` records the full native contract and reference corpus.

**Census/history numeric slice:** Native0045896E..00458A3B integer globals,
complete phase19 decay00449DD0 and history0040F3DC can be translated from
explicit current counters/metadata before the rest of phase21 is implemented.
Use existing traffic-total ownership; derive sector/delta ownership explicitly.
Do not publish phase21 as successful until demand, macro/demographics, event,
weather and all ordered roots are present. The history kernel requires native
month/elapsed-year context and rejects zero native divisors without mutation.
M1-21/23/24/25/40 remain open beyond these bounded numeric contracts.
See `reports/m1/census-history.md`.

#### M1-21: Recover census, density and service-coverage rules

**Depends on:** M1-05/07/07A/08/09/11. **Scope:** research, medium.

**Files:** `reports/m1/census-services.md`, reference manifests, attribution ledger.

- [ ] Identify occupancy/population/jobs inputs and whether counts come from
  anchors, per-tile state, micro-simulation data or loaded aggregates.
- [ ] Recover density resolution/normalization and police/fire station effects,
  funding influence, radius/spread, overlap, smoothing and update cadence.
- [ ] Capture small station/density impulses, overlapping footprints and a
  map-edge case, including previous-layer versus fresh-layer reads.

**Accept:** Neither population nor station counts can be multiplied by footprint
area accidentally; coverage strengths and units have original references.

#### M1-22: Implement police and fire coverage

**Depends on:** Completed M1-09 coordinate/phase2-buffer contracts and M1-21 coverage research slice. **Scope:** medium.

**Files:** `simcity2000/sim/Statistics.h/.cpp`, `Coverage.h/.cpp`,
`SimulationSchedule.cpp`, `simcity2000/tests/test_statistics.cpp`.

- [x] Add failing `Coverage` cases for original single/overlapping station fields,
  funding extremes, boundary clipping and clearing removed service.
- [x] Compute and publish XPLC/XFIR using recovered normalization and buffers.
- [x] Verify full layer outputs and schedule cadence against original cases.

**Accept:** Zero funding and overlap follow evidence; there is no invented
Euclidean radius or uncontrolled accumulation between refreshes.

**Completed evidence:** Native station/policy/stencil coverage is implemented in Coverage.cpp and called within the combined phase2 publication. Zero, ordinary, extreme, overlapping, clipped and cleared fields match the complete native corpus.
37 native single-pass full outputs and two successive-refresh outputs pass.
Shared phase2 dispatch and RNG preservation are checked at the session boundary.
Research, arithmetic and integration reviews found no actionable defect. See
`reports/m1/statistics.md`. Full monthly/yearly scheduling remains later work.

#### M1-23: Implement census and population density

**Depends on:** M1-07/08/09/21. **Scope:** medium; split census/density if distinct large passes.

**Files:** `simcity2000/sim/Population.h/.cpp`, `SimulationSchedule.cpp`,
`simcity2000/tests/test_population.cpp`.

**Density slice implemented:** The complete phase2 interior per-tile density
scan, original86-byte weights, XPOP saturation and old/new XROG update now match
the native statistics corpus and are published by the shared session. Phase21
population/jobs census and authoritative scalar reconciliation remain open;
this does not complete M1-21/23.

**Census numeric finalizer implemented:** Native0045896E..00458A3B integer
outputs now have direct C++ equivalents: wrapping six-slot sum, scaled
population, unsigned increase/decrease, population accumulator and three sector
pairs. CensusPeriod is optional until derived, not a guessed zero heap default.
Fifteen complete native census outputs, including repeat and wrap cases, match.
The complete scan producer and phase21 demand/macro/weather/callback work remain
open; phase21 still fails explicitly. See `reports/m1/census-history.md`.

- [ ] Add failing `Population` cases for occupied/empty/multi-tile buildings,
  population/jobs totals, original density impulses and saturation/rounding.
- [ ] Implement the recovered census and XPOP publication, respecting loaded
  occupancy and the original phase versions of building state.
- [ ] Compare both scalar totals and density maps, then repeat on unchanged input.

**Accept:** Counts reconcile without double-counting and provide authoritative
inputs for traffic, tax and demand; initial cached values are not used forever.

#### M1-24: Recover traffic and pollution mechanics

**Depends on:** M1-05/08/09/11/23. **Scope:** research, medium.

**Files:** `reports/m1/traffic-pollution.md`, reference manifests, attribution ledger.

- [ ] Recover trip sources/destinations, transport eligibility, search bounds,
  route randomness, congestion decay and unreachable-destination behavior.
- [ ] Recover pollution sources, utility/traffic contributions, spread/decay,
  terrain effects, clamps and cadence; record reads from current/prior layers.
- [ ] Capture a connected trip, blocked trip, route fork, boundary source and
  separated pollution impulses with exact random-state transitions.

**Accept:** Generic shortest-path routing and arbitrary blur kernels are not
substituted for the recovered model.

#### M1-25: Implement traffic production, routing and decay

**Depends on:** M1-09/23/24. **Scope:** medium; split routing and publication if needed.

**Files:** `simcity2000/sim/Traffic.h/.cpp`, `SimulationSchedule.cpp`,
`simcity2000/tests/test_traffic.cpp`.

**Decay slice implemented:** Complete00449DD0 is connected at phase19, including
all-byte/corner/max/zero and successive-decay native references, raw sum ownership
and XTRF change publication. A session advances19→20 without RNG/flag changes
before rejecting unsupported21. Trip generation, route selection and full traffic
production remain open; this does not complete M1-24/25.

- [ ] Add failing `Traffic` route-fork/unreachable/decay cases with original
  outputs and RNG state, including mixed transport if the binary supports it.
- [ ] Implement bounded search/updates in original order and publish XTRF.
- [ ] Verify route allocations, congestion units, clipping and repeatability.

**Accept:** Failed trips, loops and disconnections terminate; road-network
shape and random call order can change the result exactly as recovered.

#### M1-26: Implement pollution sources and map refresh

**Depends on:** Completed M1-09 mapping/scratch and M1-24 pollution-source slice; current XTRF and utility flags/predicate supplied by the shared state. Traffic production/routing remains M1-25. **Scope:** medium.

**Files:** `simcity2000/sim/Statistics.h/.cpp`, `Coverage.h/.cpp`,
`SimulationSchedule.cpp`, `simcity2000/tests/test_statistics.cpp`.

- [x] Add failing `Pollution` cases for original source contributions, traffic
  input, overlap, edge clipping, decay and output limits.
- [x] Implement source aggregation and recovered spread/refresh semantics.
- [x] Compare complete small-case outputs and a demo pollution-cycle summary.

**Accept:** Source scratch is assigned rather than accidentally accumulated.
Signed division, native byte narrowing and wrapping totals follow the recovered
contract, without unintended conversions or extra clamps.

**Completed evidence:** Source aggregation, original table weights, traffic/prior-pollution inputs, divisor narrowing and buffered XPLT publication are implemented in Statistics.cpp. All synthetic and raw-demo-map full outputs match native references.
37 native single-pass full outputs and two successive-refresh outputs pass.
Shared phase2 dispatch and RNG preservation are checked at the session boundary.
Research, arithmetic and integration reviews found no actionable defect. See
`reports/m1/statistics.md`. Full monthly/yearly scheduling remains later work.

#### M1-27: Recover land-value and crime rules

**Depends on:** M1-05, completed M1-09 mapping/lifetime audit, and complete native phase2 stage captures. Reconstructed stage implementations are not prerequisites for source research. **Scope:** research, medium.

**Files:** `reports/m1/statistics.md`, native reference manifests and attribution ledger.

- [x] Recover terrain/location, pollution, traffic, service, density, tax and
  other inputs actually read by each pass, including saturation and units.
- [x] Establish phase order and whether crime/value feedback uses a previous
  layer rather than creating a same-step circular dependency.
- [x] Capture separated source/penalty cases and combined boundary cases so
  each input's role can be distinguished from correlations in the demo city.

**Accept:** An attractive-map heuristic cannot replace the original formulas.

**Completed evidence:** Complete phase2 source/ordering recovery and separated-input native captures establish terrain/location, prior/new layers, services, density, policies, clamps and mixed scratch views. No phase21 census or route-production behavior is claimed.
37 native single-pass full outputs and two successive-refresh outputs pass.
Shared phase2 dispatch and RNG preservation are checked at the session boundary.
Research, arithmetic and integration reviews found no actionable defect. See
`reports/m1/statistics.md`. Full monthly/yearly scheduling remains later work.

#### M1-28: Implement land-value refresh

**Depends on:** Completed M1-09 phase2 mapping/buffering and M1-27. **Scope:** medium.

**Files:** `simcity2000/sim/Statistics.h/.cpp`, `Coverage.h/.cpp`,
`SimulationSchedule.cpp`, `simcity2000/tests/test_statistics.cpp`.

- [x] Add failing `LandValue` cases for recovered bonuses/penalties, map edges,
  clamps and prior-layer dependencies.
- [x] Compute XVAL with the original numeric order and publish at its cadence.
- [x] Verify isolated cases and combined demo summaries against the reference.

**Accept:** Offsetting influences and clipping match original outputs; changing
one layer is not hidden by recalculating unrelated inputs in the wrong order.

**Completed evidence:** LandValue in Statistics.cpp preserves zone/diagonal selection, native centre, asymmetric industrial scratch, prior crime/density, new pollution and final state-byte halving/clamps. Synthetic isolations and full raw-demo-map output match native.
37 native single-pass full outputs and two successive-refresh outputs pass.
Shared phase2 dispatch and RNG preservation are checked at the session boundary.
Research, arithmetic and integration reviews found no actionable defect. See
`reports/m1/statistics.md`. Full monthly/yearly scheduling remains later work.

#### M1-29: Implement crime refresh

**Depends on:** Completed M1-09 phase2 mapping/buffering, M1-27 and recovered value-input ordering from M1-28. **Scope:** medium.

**Files:** `simcity2000/sim/Statistics.h/.cpp`, `Coverage.h/.cpp`,
`SimulationSchedule.cpp`, `simcity2000/tests/test_statistics.cpp`.

- [x] Add failing `Crime` cases for service response, density/value inputs,
  funding sensitivity, clipping and saturation.
- [x] Compute XCRM using original phase-versioned inputs and arithmetic.
- [x] Compare original reference maps and a complete demo statistics cycle.

**Accept:** Police strength/density are interpreted in recovered units; no
transposed or stale-until-reload layer survives the integrated cycle.

### Phase F: accounting, funding and demand

**Completed evidence:** Crime in Statistics.cpp consumes new density/value/police and policy inputs, writes buffered XCRM with signed averaging/clamps, and publishes the scalar sum. Full native cases, raw-demo-map cycle and successive-refresh outputs match.
37 native single-pass full outputs and two successive-refresh outputs pass.
Shared phase2 dispatch and RNG preservation are checked at the session boundary.
Research, arithmetic and integration reviews found no actionable defect. See
`reports/m1/statistics.md`. Full monthly/yearly scheduling remains later work.

#### M1-30: Recover budget and RCI demand contracts

**Depends on:** M1-03/04/05/23/28/29. **Scope:** research, medium; split by call family if large.

**Files:** `reports/m1/finance-demand.md`, field-table updates, reference manifests.

- [ ] Trace receipts, service expenses, infrastructure costs, debt/interest,
  annual settlement, auto-budget/loan rules and any required decisions.
- [ ] Attribute supporting macro/regional, weather-transition, availability,
  advisory/event-queue and history state reached by phases 0/21/22/24 in the
  M1-03 schedule worklist. Retain required non-UI effects. Split extra support
  implementations before growth if they exceed M1-35/40's scope; none are
  silently deferred merely because their entry also updates a window.
- [ ] Recover RCI demand inputs, caps, smoothing, tax effects and random calls;
  distinguish displayed demand from the value used for growth.
- [ ] Capture one normal period, an annual crossing, low-funds/debt cases and
  independent residential/commercial/industrial demand changes.

**Accept:** Exact timing and signed units are known. No assumption that receipts
or expenses are monthly cash movements is made merely because months exist.

**Partial evidence:** `reports/m1/finance-demand.md` and
`tools/probe_win32_demand.py` recover the census/RCI arithmetic block through
`00458D84`, including the original truncating `__ftol`.1,100 repeated native
fixtures cover two explicitly supplied x87 precision profiles, policy/tax
effects, caps and demand wrapping. Follow-up original runtime capture observes
`027F`/FDIVflag0 at nine load sites and52 dispatcher boundaries; exact internal
arithmetic-entry observation is not claimed. Hash-pinned demand table intervals
and a typed load/reset owner for `004B2FF0` are implemented, with native byte,
reload and asset-free checks. `FinalizeCensusAndDemand` now publishes the bounded
numeric block transactionally.550 original output fixtures include18 that
distinguish53-bit from64-bit precision; index, unavailable-input and rounding
rejection remain explicit. The opening music callback's numeric/RNG route now
matches675 original input combinations, with all19 selectors verified across
5,400 native environment cases (`reports/m1/music-callback.md`). Its live-speed
and playback-state inputs are explicit; integration must choose no silent audio
policy. Connection editing, callback integration,
remaining phase21 and finance-period captures remain gates. No whole task is
completed by this bounded arithmetic slice, and phase21 remains unsupported.
The regional prefix of `00459429` is now captured through `004597C0`, including
actual notice writes:115 repeated fixtures,113 defined120-byte outputs and two
native IDIV faults. `reports/m1/regional.md` records threshold, random-order,
notice-priority and cohort follow-up contracts. Priorities are supplied synthetic
inputs. Regional coefficients/factors and original DATA_USA resource1004 notice
priorities are now hash-pinned providers, with explicit optional-data missingness,
source protection and C++ byte checks. `UpdateRegionalState` now matches all113
defined outputs, preserves state/RNG for both native divide faults, and inserts
notices through explicit resource/suppression inputs. An original-priority native
profile additionally verifies the real provider-to-queue connection. Full phase
integration remains open.
The industry section through `00459B91` is now captured in
`reports/m1/industry.md`:200 repeated frame-profile cases,196 defined100-byte
outputs and four instances of the native sector-denominator fault. Repeated
within-loop modifiers, running-total timing and exact44 feedback draws are
attributed; original table provision and the isolated C++ industry translation
are implemented with49 defined native fixture checks and transactional rejection
of the zero-divisor fixture. All30 Debug/Release CTests,35 extractor checks and
asset-free Industry/SimulationState checks pass. No
additional whole task is completed by this isolated kernel.

The cohort tail `00459B91..0045A250` is now captured in `reports/m1/cohorts.md`:
260 repeated cases across four frame fills,244 defined264-byte outputs,12
instances of two zero-divisor sites and four exhausted-population instruction
limits. Native birth rounding's reuse of the pollution local, signed/unsigned
support arithmetic, reconciliation residuals and saved-summary behavior are
attributed and independently reviewed. The isolated C++ cohort kernel now matches
all61 defined native fixtures, rejects the four undefined families transactionally
and preserves unused RNG streams. Complete-boundary composition and full phase21
integration remain open; this kernel does not complete M1-30 or enable phase21.
All31 Debug/Release CTests and the asset-free cohort comparisons pass; independent
translation review found no actionable findings.

`reports/m1/demographics.md` now records complete00459429 execution through its
original RET:120 repeated joint cases,92 defined476-byte outputs,24 divide faults
and four exhausted-loop observations, with returned stack/registers/SEH checked.
`UpdateDemographicState` composes regional, industry and cohorts transactionally
against23 complete native outputs and seven rollback cases. Calendar and notice
environment remain explicit; no duplicate clock or partial phase21 success is
introduced. The remainder of00458959 and full phase21 integration remain open.
All32 Debug/Release CTests, the asset-free Demographics test and six native-probe
negative controls pass. Independent static review found no actionable issues.

The closing weather transition `00459181..004591FF` is now captured in
`reports/m1/weather.md`:1,156 repeated cases cover all48 transition rows, eight
draw buckets, three unsigned support profiles and four valid combined-row
aliases. Original transition/support tables are hash-pinned providers; the
isolated `UpdateWeather` kernel consumes one CRT draw and commits weather/RNG
together. Out-of-table rows and missing data reject without mutation. The earlier
terrain/rubble, notice/advisory and scheduled availability tail remains open;
no whole M1 task or phase21 success is claimed by this kernel.
All33 Debug/Release CTests,39 extractor checks and asset-free Weather/State checks
pass. Independent static review found no concrete issue.

`reports/m1/notice-aging.md` now captures complete00469DBA with33 repeated native
cases and implements its seven-slot aging/nested-swap contract. Resource1005 is
an explicit optional unsigned16 provider, with final-index EOF handling and
unchanged1004 compatibility. Disabled mode bypasses missing data/invalid IDs;
enabled invalid input rejects transactionally. Advisory selection, terrain and
scheduled unlock work still prevent full phase21 success and M1-30 completion.
All34 Debug/Release CTests,40 extractor checks and asset-free Notices/State checks
pass. Independent review found no actionable findings.

`reports/m1/advisories.md` now captures aging/selection `00458EBA..0045911D` with89
repeated native cases, all21 notice IDs and exact conditional CRT counts. The
isolated `UpdateAdvisories` kernel shares insertion with Regional, preserves
signed graph/share versus unsigned support comparisons and publishes messages/CRT
together. Separate suppression/resource bypasses remain explicit. Terrain,
scheduled unlocks and whole-callback integration still prevent M1-30 completion.
All35 Debug/Release CTests and asset-free Advisory/Regional/Demographics checks
pass; independent static review found no concrete finding.

`reports/m1/unlocks.md` now captures the signed-year scan and full numeric
availability refresh/setter with54 repeated native cases, all17 indices and
checked UI presentation adapters. `UpdateScheduledUnlocks` commits state/CRT/
effects together; `RefreshAvailability` includes mask5 bit4 after a signed
milestone>=6/group-count gate. Toolbar/menu requests remain explicit for live
integration. All36 Debug/Release CTests and asset-free Unlocks checks pass.
The existing State/Session Load still use the pre-setter prefix: verify and wire
the complete original open refresh/effects before claiming startup availability.
Terrain and whole00458959/phase21 composition remain open; no M1 task is closed.

`reports/m1/terrain.md` now records the remaining XBLD block and full576-byte
writer:1,040 writer and2,386 evolution cases, each repeated. Native low16 count
updates, zone7 full-word classification, cached-ID5/flag ordering and same-tile
edge writes are captured and independently reviewed. Translation and whole
callback composition remain open. Enabling XBLD mutation also requires adding
XBLD to Session's cityChanged detection; no partial phase21 success is introduced.

The writer and evolution kernels are now implemented in `BuildingEdits.cpp` and
`TerrainEvolution.cpp`, with full-word zone7 classification, explicit low16
counts, cached IDs, same-tile writes and staged city/state/CRT publication. All
1,040/2,386 cases match their11 grouped native fingerprints. All37 Debug/Release
CTests and the fully asset-free TileEvolution corpus pass. Independent static
review found no concrete defect. Whole callback/phase21 and startup/render
integration remain open; no additional whole M1 task is closed.

#### M1-31: Implement funding and service-effect state

**Depends on:** M1-07/07A/30. **Scope:** medium.

**Files:** `simcity2000/sim/Budget.h/.cpp`, `simcity2000/tests/test_budget.cpp`,
`SimulationState.h` only where the recovered contract requires extension.

- [ ] Add failing `Budget` cases for periodic policy changes, automatic/manual
  allocation decisions and their timing relative to later service refreshes.
- [ ] Implement accounting-policy transitions using the effective funding
  contract from M1-07A; do not redefine its conversion formulas.
- [ ] Verify the original lag between funding changes and the consuming pass.

**Accept:** Repeated queries do not debit funds; accounting and service strength
are separate operations with a defined phase relationship.

#### M1-32: Implement tax and other recovered receipts

**Depends on:** M1-23/28/30/31. **Scope:** medium.

**Files:** `Budget.h/.cpp`, `simcity2000/tests/test_budget.cpp`.

- [ ] Add failing `Budget` receipt cases for tax bases, rates, no-population
  periods, original rounding and any other normal-city income sources.
- [ ] Implement accrual/cash behavior at the recovered cadence, retaining
  separate ledgers where the original separates estimate and settlement.
- [ ] Compare individual receipt lines and totals with original cases.

**Accept:** Tax is neither applied twice per period nor computed from displayed
rounded values when the original uses an underlying quantity.

#### M1-33: Implement expenses and debt obligations

**Depends on:** M1-08/17/20/22/30/31. **Scope:** medium.

**Files:** `Budget.h/.cpp`, `simcity2000/tests/test_budget.cpp`.

- [ ] Add failing `Budget` cases for service/infrastructure counts, debt interest,
  maturities and insufficient-funds branches identified in M1-30.
- [ ] Implement expense accrual/cash movements and automatic rules with exact
  multi-tile counting, rate units and signed arithmetic.
- [ ] Verify original line items and treasury/debt effects independently of receipts.

**Accept:** Costs reconcile to inventory and policy; principal and interest are
not conflated, and negative treasury is handled according to original rules.

#### M1-34: Complete settlement and required financial decisions

**Depends on:** M1-11/31/32/33. **Scope:** medium.

**Files:** `Budget.cpp`, `SimulationSchedule.cpp`, `SimulationSession.cpp`,
`simcity2000/tests/test_budget.cpp`.

- [ ] Add failing year-crossing/decision cases proving exact settlement cadence,
  ledger rollover, repeated-step safety and continuation after an explicit choice.
- [ ] Publish the recovered accounting result through the session; expose pending
  decisions/errors rather than silently choosing cash injections or skipping work.
- [ ] Verify the accounting identity with original rounding/adjustment lines:
  closing treasury equals opening treasury plus actual receipts minus actual
  expenses plus separately identified financing adjustments.

**Accept:** A multi-year run can distinguish complete years from decision-blocked
ones. The live adapter handles a required choice before claiming a complete live
year; if this needs additional app files, land that adapter as a separate subtask.

#### M1-35: Implement residential, commercial and industrial demand

**Depends on:** M1-17/20/23/28/29/30/34. **Scope:** medium.

**Files:** `simcity2000/sim/Demand.h/.cpp`, `SimulationSchedule.cpp`,
`simcity2000/tests/test_demand.cpp`.

- [ ] Add failing `Demand` cases for each sector, original caps/smoothing,
  policy changes, deficits and RNG consumption if any.
- [ ] Implement and publish growth-facing and display-facing demand values
  without collapsing distinct quantities or forcing positive demand.
- [ ] Compare original sector outputs and a budget/statistics/demand cycle.

**Accept:** Negative demand, zero inputs and caps behave as recovered; the next
growth pass receives the correct phase version of each sector's demand.

### Phase G: zone and building evolution

#### M1-36: Recover growth, occupancy and decline transitions

**Depends on:** M1-05/08/11/35. **Scope:** research, medium.

**Files:** `reports/m1/growth.md`, building-catalog amendments, reference manifests.

- [ ] Recover zone encoding/density, scan partitioning, candidate eligibility,
  road/service access, utility requirements, demand/value thresholds and RNG calls.
- [ ] Recover footprint/anchor writes, occupancy/population/job changes,
  abandonment/decline/rubble rules, delays and any normal-city special-building paths.
- [ ] Recover infrastructure/underground maintenance eligibility and mutations
  in the shared staggered scan. Reuse M1-07A's captured funding predicates;
  retain preceding feedback gates, coordinate rules and conditional CRT draws.
- [ ] Capture one accepted and rejected candidate per sector, footprint-edge
  rejection, a shortage-driven decline, recovery and rubble behavior where reachable.

**Accept:** All state fields changed by a transition are listed; the operation
is not reduced to swapping an XBLD sprite ID.

#### M1-37: Implement growth candidate evaluation and selection

**Depends on:** M1-08/09/35/36. **Scope:** medium.

**Files:** `simcity2000/sim/Growth.h/.cpp`, `simcity2000/tests/test_growth.cpp`.

- [ ] Add failing `Growth` original cases for scan order, sector eligibility,
  density/service/utility gates, rejection and random-state consumption.
- [ ] Implement candidate selection and the recovered table/threshold logic.
- [ ] Verify a rejected candidate does not consume or publish state differently
  from the original, including conditionally executed RNG calls.

**Accept:** The chosen candidate matches the reference; a similar number of
successful buildings is insufficient proof of correct ordering.

#### M1-38: Commit building footprints atomically

**Depends on:** M1-08/36/37. **Scope:** medium.

**Files:** `simcity2000/sim/BuildingMutation.h/.cpp`, `Growth.cpp`,
`simcity2000/tests/test_building_mutation.cpp`.

- [ ] Add failing `BuildingMutation` cases for multi-tile anchors, orientation,
  occupied conflicts, edge rejection and all side arrays/counters touched by growth.
- [ ] Validate a complete mutation before publishing it; update XBLD/XZON and
  recovered occupancy/utility/micro-state fields together, preserving unrelated bits.
- [ ] Verify complete success and complete rejection against original cases;
  connect accepted growth at the recovered schedule location.

**Accept:** No half-written building or orphaned anchor is observable to later
passes. Population/jobs and inventory changes are accounted for exactly once.

#### M1-39: Implement abandonment, recovery and rubble transitions

**Depends on:** M1-07A/17/20/35/36/38. **Scope:** medium.

**Files:** `Growth.cpp`, `BuildingMutation.cpp`, `simcity2000/tests/test_growth.cpp`.

- [ ] Add failing `Growth` cases for shortage duration, negative demand, decline,
  recovery and rubble paths with exact original counters and RNG states.
- [ ] Implement transitions using the shared mutation rules, including occupied
  population/job changes and stale service/counter cleanup.
- [ ] Implement recovered infrastructure/underground maintenance decline using
  M1-07A's decision API, with original map side effects and complete random-state
  checks. Split a separate support implementation first if these mutations are
  too large to verify with zone decline; they cannot disappear as UI-only work.
- [ ] Verify repeated shortages do not repeatedly subtract the same occupants
  or leave impossible footprints; preserve recovered recovery delays.

**Accept:** Decline is an original state transition rather than an arbitrary
demolition heuristic. Disaster-only mutations remain explicitly outside this task.

#### M1-40: Reconcile growth feedback and cached totals

**Depends on:** M1-11/23/25/34/35/38/39. **Scope:** medium.

**Files:** `Population.cpp`, `SimulationSchedule.cpp`, `SimulationSession.cpp`,
`simcity2000/tests/test_simulation_evolution.cpp`.

**History numeric kernel implemented:** Complete0040F3DC reproduces all52
samples across16 series, native maxima groups, raw signed/unsigned arithmetic,
semiannual/five-year windows and abandoned scan share. Twenty-three defined
native outputs match; three native zero-divisor cases reject transactionally.
It is not scheduled as a substitute for missing earlier phase21 work. Full
growth/census/finance reconciliation and trajectories remain open.

- [ ] Add `SimulationEvolution` cases spanning growth/decline, subsequent census,
  utility demand, traffic, taxation and demand refresh across their actual phases.
- [ ] Connect recovered incremental counters and scheduled full refreshes; retain
  original stale-until-refresh behavior where that is part of the contract.
- [ ] Reconcile building inventory, occupancy, population/jobs and financial tax
  bases after a complete cycle; compare the integrated reference trajectory.

**Accept:** Cached totals do not drift from authoritative city state, and fixing
drift does not reorder passes or refresh a layer earlier than the original.

### Phase H: publication, long runs and milestone acceptance

#### M1-41: Publish committed city changes to all live views

**Depends on:** M1-13/38/39/40. **Scope:** medium.

**Files:** `simcity2000/app/SimcityDoc.cpp`, `SimcityView.h/.cpp`, `ClockSmoke.cpp`.

- [x] Add a real session/publication check where a deterministic committed tile
  change invalidates both shared view caches, and a calendar-only step does not.
- [x] Use a document update hint/revision for committed model changes; redraw
  changed map content after the step without exposing an in-progress footprint.
- [x] Verify visible growth/decline, pan/zoom, shared views, inactive documents
  and close/reload while simulation is running; retain existing error handling.

**Accept:** The live map represents the same committed city as headless reports.
Do not add overlays, tool palettes or a new dashboard to prove this.

#### M1-42: Establish multi-year deterministic replay tests

**Depends on:** M1-12/17/20/22/23/25/26/28/29/34/35/40. **Scope:** medium.

**Files:** `simcity2000/tests/test_simulation_evolution.cpp`, runner/report support
only as needed, `reports/m1/replay-baselines.md`.

- [x] Add `SimulationEvolution` runs for 300, 3,000 and 30,000 steps (one, ten
  and one hundred years), with explicit seeds/settings/decision scripts and
  original references or predeclared invariant expectations. One- and ten-year
  demo cases must complete their full requested step counts. Resolve supported
  routine choices through recorded scripts rather than treating them as success stops.
- [x] Verify repeated runs match canonical reports; compare semantic state after
  equal completed steps under Turtle/Llama/Cheetah/Swallow and pause/resume scripts,
  with the same explicit legacy callback/environment policy.
- [ ] Detect population/jobs/inventory inconsistency, stale utility flags,
  impossible footprints, integer overflow, stuck phase/counters and non-finite
  floating-point values only where the recovered model actually uses floats.

**Accept:** No test passes on an unexpected early stop or unchanged stub city.
The hundred-year stress case may instead reach a predeclared original terminal
condition whose cause and expected stopping point are independently evidenced;
report that as an expected terminal case, not as a completed hundred-year run.
An unhandled routine choice, timeout or reconstruction error is never such a
terminal condition. Changes may be positive or negative but must be caused by
implemented rules and reported.
Do not regenerate expected baselines from the new code to make divergence pass.

#### M1-43: Verify integrated original behavior and practical runtime

**Depends on:** M1-41/42. **Scope:** validation, medium.

**Files:** `reports/m1/acceptance.md`, reference/run manifests; code only for
specific diagnosed defects, each with its own regression before correction.

- [x] Compare original and reconstructed runs from equivalent state, settings,
  seeds and choices. Use exact pass/state comparisons where controlled inputs
  are available; otherwise record the unavailable controls and bounded claims.
- [ ] Inspect live demo evolution across monthly/annual boundaries: utilities,
  statistics, population, treasury, demand and visible building changes. Recheck
  pause, menus, views, modal decisions, empty workspace and clean shutdown.
- [ ] Record Release run time and peak resource use for 3,000/30,000 steps,
  bounded graph searches, UI input service during Swallow and allocation stability.
  Set performance budgets from measurements before optimizing; preserve outputs.

**Accept:** There is no unexplained material divergence, unbounded pass/search,
per-step resource leak or input starvation attributable to a single long pass.
Exact wall-time matching remains M4 and is not confused with correct tick order.

#### M1-44: Reconcile documentation and present M1 for sign-off

**Depends on:** all applicable remaining tasks and M1-43. **Scope:** small.

**Files:** this plan, `docs/findings.md`, original reconstruction plan/design,
`reports/m1/acceptance.md`, attribution ledger as required.

- [x] Run full Debug/Release builds and CTests; audit tracked files for original
  assets/captures and preserve unrelated working-tree changes.
- [x] Map every applicable normal-city scheduled operation to implementation
  and verification evidence; list any accepted bounded deviation with its effect.
- [x] Present the runnable city, deterministic reports and known limits for
  human M1 review. Mark M1 accepted only after explicit user sign-off.

**Accept:** All exit criteria below are evidenced, and the M2 entry gate remains
closed until the human accepts M1.

## 7. Checkpoints and execution order

Checkpoints are technical reviews, not automatic requests for permission after
every small commit. Failures return to the relevant task; contradictory original
evidence requires updating the contract before more implementation.

| After tasks | Required review/result |
|---|---|
| 03â€“05 | Dispatch/state/oracle evidence is reproducible; no invented subsystem formulas |
| 06â€“08, including 07A | Retained/typed state, effective funding and building identity agree with original load behavior |
| 09â€“11 | Mapping and session ownership are sound; order/phase tests pass |
| 12â€“14 | Runner and MFC share engine; power contract is ready to implement |
| 15â€“17 | Live session power pass matches capacity/allocation/flag references |
| 18â€“20 | Water and power-loss dependencies match original phase lag |
| 21â€“23 | Census and service layers are correct at native resolution |
| 24â€“26 | Traffic/pollution outputs and RNG effects match original cases |
| 27â€“29 | Land value/crime integrated statistics cycle matches references |
| 30â€“32 | Financial contracts, policy/funding and receipts are independently checked |
| 33â€“35 | Costs/settlement/decisions reconcile and demand is ready for growth |
| 36â€“38 | Candidate order and atomic multi-tile growth are verified |
| 39â€“41 | Decline and feedback work; committed mutations reach every live view |
| 42â€“44 | Long replay, runtime behavior and final acceptance evidence are complete |

At each checkpoint: run focused affected suites, the complete Debug suite and
the Release build; run the complete Release suite before milestone acceptance
and after changes whose failure could depend on optimization/integer behavior.
Do not repeatedly rerun unchanged checks without a new reason.

Potential parallel work is limited to evidence recovery for independent pass
families once M1-03/04/05 fix the shared contracts. Implementations sharing
CityModel, metadata, catalog, schedule or accounting remain coordinated and
sequential. Do not parallelize algorithms by giving each worker a separate
interpretation of the same field or random stream.

## 8. Exit checklist and coverage map

| Requirement | Primary tasks/evidence |
|---|---|
| Calendar/speeds/random behavior retained | Completed 01/02; regression throughout 10â€“13/42 |
| Original normal-city dispatch and numeric order | 03/05/11; final complete coverage audit 44 |
| Required persisted/runtime state initialized | 04/06â€“10 |
| Power and water service evolve correctly | 14â€“20; integrated 40/42 |
| All requested statistics layers refresh | 21â€“29; integrated 40/42 |
| Treasury/funding/debt and RCI demand evolve | 07A, 30â€“35; year and decision cases 42/43 |
| Growth, occupancy, abandonment/rubble | 36â€“40; visible publication 41 |
| Deterministic headless multi-year runs | 12/42; provenance/original comparison 05/43 |
| Live shared-view behavior and clean lifecycle | 13/41/43; existing launch checks |
| Human-reviewed M1 exit | 44 |

- [ ] All applicable normal-city simulation operations have attributed ownership,
  phase/cadence and implemented state effects; no unexplained state-changing call
  or placeholder pass is counted as complete.
- [x] Supplied demo runs through at least ten simulated years (3,000 steps) with
  explicit seeds/settings/choices, completed-step proof and causal state changes.
- [ ] One-hundred-year headless stress run completes or reaches a predeclared,
  independently evidenced original terminal condition, without crashes, corrupt
  state or leaks. Routine unresolved decisions do not satisfy this criterion.
- [x] Replays are deterministic; speed, rendering and view count do not change
  semantic simulation outcomes after equal steps, identical decision inputs
  and the same declared legacy callback/environment policy.
- [ ] Utility, census, statistics and financial invariants hold; local reference
  cases match the original, and material integrated differences are resolved.
- [ ] The live map displays committed building evolution; pause, speed, multiple
  documents/views, modal decisions and shutdown remain usable.
- [ ] Debug/Release builds and all required tests pass; no copyrighted assets or
  memory captures are tracked; existing unrelated changes remain untouched.
- [x] User reviews the runnable M1 and accepts the documented limits before M2.

## 9. Risks and working assumptions

| Risk | Impact | Response |
|---|---|---|
| Incomplete pass attribution or hidden annual dependency | Incorrect evolution despite plausible output | M1-03/04 gate; per-domain recovery; final schedule coverage audit |
| Discarded layers or wrong post-load initialization | Bad first tick, stale data and false replay | Retain presence; compare original post-load state before adding passes |
| Wrong masks, axis order or coarse-cell interpretation | Widespread but visually subtle map errors | Asymmetric native-resolution reference fixtures and bit-preservation tests |
| Generic flood/pathfinding changes visit order | Wrong shortfall allocation or random consumption | Recover traversal, queue and scan order; test selected served loads/routes |
| Shared global RNG or extra calls from UI/diagnostics | Nondeterministic divergence | Per-session streams; snapshot before/after passes; semantic replay across UI/speed variants |
| Finance or required decisions deferred with UI | City stops at year boundary or gains artificial funds | M1 accounting and explicit decisions; full panels remain M2 |
| Incremental counters drift after multi-tile mutations | Wrong census/tax/utility demand | Atomic footprint operations and cycle-level reconciliation |
| Long pass monopolizes MFC thread | Unresponsive input, especially Swallow | Measure per-pass work; bound searches; only split work if ordering/state visibility is preserved |
| Insufficient control over original runtime | Unsupported full-city parity claim | Isolated original-pass oracles plus declared limits on integrated comparisons |
| Plan tasks grow after reverse engineering | Large speculative commits | Split the affected task before implementation; preserve IDs with suffixes and update dependencies |

### Planning review record

Two independent reviewers ran on the same model tier as the author. Their
actionable findings were incorporated: bounded structural discovery before
subsystem recovery; runtime capture bootstrap after static inventories and
before data implementation; early effective funding (M1-07A) to remove a
coverage/accounting dependency cycle; decision continuation and failed-step
publication/rollback rules; equivalent-input boundaries for early partial-engine
comparisons; and distinct completed ten-year versus authentic-terminal stress
acceptance. A further ownership check established one authoritative live pacing
clock, time-only rollback and preserved speed/heartbeat inputs during decision
suspension. Targeted rechecks found no remaining issue in the corrected areas.
These are plan corrections, not claims of implemented behavior.

Accepted design costs: the initial staged-step implementation may copy state
to make failure/decision ownership clear. M1-43 measures that cost before any
optimization. Full integrated original parity cannot be claimed from matching
seeds alone; unavailable original controls must stay explicit in the final report.

Working assumptions: M1 targets the supplied Windows demo's normal city mode;
the current static-MFC architecture and asset policy stay in place; no new
third-party runtime dependency is needed. Original runtime RNG initialization,
default automatic-finance options and exact meanings of remaining phase calls
are research questions assigned to tasks, not unanswered user-preference questions.

M1-05 capture foundation is complete; see reports/m1/oracle.md. Native load/RNG,
ordinary/month/year dispatch and adverse-load references pass independent review.
M1-06 retains all 21 recognized chunks with optional presence and passes full
Debug/Release tests; see reports/m1/chunk-retention.md. Next is M1-07 typed runtime
metadata initialization. Canonical scratch policy remains M1-09; domain arithmetic and
unexecuted guards retain their assigned later research gates.


### Further M1-07/08 progress: water inputs

Typed signed16 MISC912 water-surface level and the eligible-tile first-pass
pump/desalination/tank/demand contributions are implemented. The read-only query
returns the tank flag-clear effect for later phase-ordered application. Native
execution across3088 repeated cases matches the C++ checksum465C0A2D. Debug and
Release each pass17 tests; independent review found no correctness issues.
See `reports/m1/buildings.md` and `runtime-state.md`. M1-07/08 remain open;
network traversal, allocation and storage refill are not implemented by this slice.

### Integration prerequisite: demographic summary ownership

Before composing the complete `00458959` callback, a load-to-advisory
regression exposed reversed summary references in industry, cohorts and
advisories. Canonical owners are MISC18/4010/B and MISC19/50B4/A; the loader
and history were already correct. See `reports/m1/summary-bindings.md`.
Native fingerprints remain unchanged. Whole callback and phase21 integration
remain open.

### Complete00458959 callback composition

`reports/m1/monthly-callback.md` records137 repeated direct native callbacks
from entry through original return, including the opening music RNG, all five
following blocks, numeric availability setter and eight demo saved-input
profiles. `UpdateMonthlyCallback` matches each complete packet and stages city,
state, RNG and presentation effects together, including final-weather rejection
after an unlock. This closes the00458959 composition prerequisite. Whole phase21
still needs ordered demographics/history integration and explicit live
environment/effect handling; finance, growth and whole M1 exit gates remain open.

### Complete phase21 numerical composition

`reports/m1/phase21.md` records the actual dispatcher0040EE40/45/4A CALLs through
monthly, demographics and graph history:48 joint profiles, four stack fills,
192 repeated cases,2160 native instructions. `UpdatePhase21` matches complete
outputs and extra entry-owner fingerprints, including eight demo saved-input
profiles and January/July/five-year history cases. A late history rejection
rolls back prior monthly/demographic/RNG/presentation changes. Environment stays
explicit; schedule/session publication and full-open availability remain open,
as do finance, scans/growth, multi-year and live-render exit gates.

### Phase21 schedule/session publication

The session now derives phase21 calendar/speed from its single incremented
clock, accepts explicit per-attempt playback/notice inputs, and routes the
complete three-call boundary. Committed unlock/presentation effects return with
the step result; failed/idle attempts cannot emit candidate or stale effects.
XBLD-only changes trigger cityChanged. Integration tests cover native-style
unlock effects, playback/live-speed delivery, January/July/five-year history
and late failure with city/RNG/time rollback. The no-environment path explicitly
fails at21. Supported phases are1/2/19/20/21; full-open availability, remaining
phases, decisions, multi-year and live-render gates remain open.

### Full numeric availability at session load

`reports/m1/open-availability.md` pins actual open CALL00427364 through its return
and33 repeated native refresh/setter profiles. Session Load now applies the full
numeric refresh after initialization/recount and offers explicit committed
presentation output. The old overload discards presentation only; the metadata
decoder remains prefix-only. All33 native fingerprints match, including demo
saved state, signed milestone/mask paths, no groups and policy/special cases.
The prior missing-mask-bit regression failed before the fix. Failed reloads and
late initialization failure preserve snapshot/time/pacing/RNG and caller effects.
Frontend effect handling and the broader M1 exit gates remain open.

### Phase22 special-area decision kernel

`reports/m1/special-area.md` now captures complete0040F806 through return with
168 profiles/four frame fills,672 repeated cases and356 native instructions.
`ResolveSpecialAreaOffer` matches every packet with explicit initial answer,
Game RNG and ordered follow-up message/camera effects. Asset-free builds run
all160 synthetic comparisons. Tests distinguish origin-XUND and remembered
fallback elevation and preserve repeated count edits for overlapping sites.
Decline sets special state1 without RNG; unsupported missing-XUND acceptance
rejects transactionally. Milestone/terminal composition and one-time session
decision suspension/continuation still gate phase22, and broader M1 work remains.

### General milestone availability setter

`reports/m1/availability-setter.md` captures complete numeric004353DD against1296
repeated native cases. `SetAvailabilityFeature` preserves signed feature aliases,
raw enabled predicates, exact feature4 gating, zero/nonzero mask transitions
and frontend request order, including each request's visible mask5. Full refresh
reuses the setter without changing prior native outputs. All1296 comparisons
also run asset-free. The selected-tool reset is an explicit frontend request;
phase22 milestone/terminal composition and decision continuation remain open.

### Complete milestone progression component

`reports/m1/milestones.md` captures actual0040EE54..0040EEF9 with232 joint profiles
at four stack fills:928 repeated cases,577 native instructions. A hash-pinned
11-entry threshold provider and `UpdateMilestoneProgression` preserve strict
unsigned thresholds, one index increment, notice/setter/reservation/refresh
ordering and visible request snapshots. Whole output and entry-owner fingerprints
match; late failures roll back prior index/notice/map/RNG/effect changes. The
explicit answer is resolved before this component; scenario/bankruptcy handling
and one-time session decision suspension/continuation still gate phase22.

### Shared phase22 ending callback

`reports/m1/terminal.md` captures complete0040FE6C through return at four stack
fills:256 repeated cases,109 native instructions. `ApplyTerminalCallback` matches
all64 outcome/runtime profiles with raw32 owner preservation, modal lifetime,
pre-clear sound/text/dialog snapshots and a new-stop flag distinct from incoming
cityActive. Original sound-disabled wrapper and CString lifetime execute in the
oracle; text/dialog roots are explicit frontend adapters. The surrounding goal
predicates/countdown/treasury guard and session publication remain open.

### Scenario and bankruptcy tail component

`reports/m1/phase22-tail.md` captures actual0040EEF9..0040F059 with real terminal
callbacks:152 profiles at four memory fills,608 repeated cases and199 distinct
instructions. `UpdatePhase22Tail` preserves mixed signed/unsigned goal tests,
raw bond-count subtraction, word countdown wrap and an independent strict
bankruptcy guard. Both scenario0/1 followed by bankruptcy2 remain ordered.
Runtime goals are explicit inputs; no scenario-file decoding is added.
Full milestone/tail composition and one-time session decision/terminal handling
still gate phase22. Finance phases0/24, growth scans and whole-M1 validation remain open.

### Complete numeric phase22 composition

`reports/m1/phase22.md` captures uninterrupted0040EE54..0040F059 through the common
dispatcher break:64 joint profiles,256 repeated cases,745 native instructions.
`UpdatePhase22` composes milestone/reservation mutations and the scenario/ending
tail against the same owners, with ordered effects and transactional rejection.
Native comparisons prove changed counts reach scenario goals in the same call,
including both double-callback paths and nonzero-countdown bankruptcy. Session
decision suspension/continuation, one-time terminal publication and scheduler
routing remain next; phase22 is not yet a completed session step.

### Resumable milestone boundary

`reports/m1/milestone-continuation.md` records172 original offer-entry checkpoints
inside the232-profile milestone corpus. Begin stages index/notice/menu changes
and suspends before reservation; Resume consumes a noncopyable, candidate-bound
token once. Prefix and complete native fingerprints match. The existing
resolved-answer wrapper stays transactional and retains its allocation-free
threshold-miss path. Session pending ownership, current pacing preservation,
paused resolution and one-time terminal/effect publication remain next.

### Phase22 session decisions and terminal publication

`reports/m1/session.md` now records shared-session phase22 dispatch using explicit
initial scenario/terminal runtime plus notice inputs. A retained private candidate
and original-boundary continuation wait for a typed choice; an ID-matched answer
queues once, remains suspended while paused and resumes without another tick.
Current speed, heartbeat phase and coalesced future work survive publication.
Valid ending ticks commit ordered effects and stop; later attempts have no
effects and completed=false. Calculation failures roll back time/owners and
latch. XZON participates in redraw detection. Session tests cover blocked pacing,
zero answers, stale/reloaded choices, late failure, and resumed/direct double
endings. M1-11 remains open for other phases, finance choices and full trace gates;
phases0/3..18/23/24, headless multi-year and live MFC integration remain open.

### Phase23 redraw RNG compatibility dependency

`reports/m1/marker-sprite.md` establishes that the scheduled view redraw can
reach shared CRT and feedback streams via XTXT overlay dispatch. Phase23 cannot
be counted as a no-op publication phase. Complete numeric00451974 special-marker
selection now matches180 profiles at four fills:720 repeated native cases,
142 instructions. The MFC-free helper preserves frame/flip draw order, raw water
bit tests, signed16 positions and dirty rectangles with explicit sprite metrics.
Full view traversal/visibility, entity-marker compatibility, panel callbacks and
scheduled publication remain open; phase23 is not enabled by this component.

### Entity overlay compatibility component

`reports/m1/entity-sprite.md` captures complete00442FDF and every reached numeric
sprite helper:333 profiles,1332 repeated native cases,924 instructions. The
component interprets only the selected retained XTHG record, preserves stale
XTXT clearing and train exemptions, both random streams, articulated shadow/
sprite ordering and defined word arithmetic. Synthetic explicit graphics inputs
allow every comparison to run asset-free; original table/metric sourcing,
view traversal/visibility and scheduled publication remain open. This does not
advance entities, execute disasters or enable phase23. Broader M1 work remains.

### Original entity-overlay rule provider

`reports/m1/entity-sprite-tables.md` records22 bounded original source intervals,
319 packed bytes, generated-only values and per-segment hash provenance.
OriginalEntitySpriteTables returns the typed data only for verified asset builds.
A second333-profile native corpus retains original PE rules throughout each
call:1332 repeated cases,921 instructions, FNV D6A10FFD. C++ checks every actual
rule-entry/output fingerprint; synthetic edge cases remain independent. Actual
sprite-metric sourcing, view traversal and phase23 publication remain open.

### Original sprite metadata bridge

`reports/m1/sprite-metrics.md` captures original00429982..00429A1B metadata import
with real memcpy/endian helpers and actual sprite banks. A staged bridge builds
the fresh1500-slot table in SPECIAL/LARGE/SMALLMED order, preserves overwrite
precedence and distinguishes1448 known slots from52 unknown ones. Marker/entity
lookups reject unknown reached dimensions without committing RNG/effects.
Eight profiles including32767 records match32 repeated native captures and93
instructions. Original rules and dimensions are now sourced; viewport traversal,
remaining callbacks and phase23 publication remain open. Other M1 gates remain.

### Surface viewport traversal evidence

`reports/m1/viewport-walk.md` and the native probe capture the three original
surface outer walks:108 repeated cases,236 instructions, FNVE676986D. Full-map
cases prove16384 unique visits in diagonal order; strict horizontal clipping
and word-sized callback coordinates are retained. Tile-level visibility gates,
underground/statistics paths and scheduled publication remain open before23.

### Surface traversal and initial tile culling

The MFC-free surface walk now matches27 native profile fingerprints, including
word-coordinate and32-bit clip overflow. The initial tile wall/top prefix matches
96 profile fingerprints from384 repeated native cases,333 instructions,
FNV5C68E6A1. It retains ordered wall requests across partial culling, lazy known
metrics and output preservation on failure. All52 tests pass Debug/Release;
the two new tests also pass without assets. See `surface-tile-prefix.md` for
boundaries. Terrain drawing, other view paths, callbacks and publication still
gate23; other M1 requirements remain open.

### Continuous surface overlay composition

`reports/m1/surface-sprites.md` records the draw-path audit and composes the
surface walk, visibility and numeric XTXT dispatch. Original native traversal,
tile bodies, dispatcher and sprite helpers execute continuously in48 repeated
reference cases,1495 instructions, FNV8BAF77A1. C++ checks all12 input/output
fingerprints, including within-diagonal RNG sharing and off-center stale clears.
Late failures preserve all owners; a valid retry matches the reference. All53
tests pass Debug/Release, and the new test passes without assets. Other view
paths, label side-effect auditing, panel callbacks and scheduled publication
remain before23 can be enabled. Other M1 requirements remain open.

### Original redraw path selection

`reports/m1/view-selection.md` recovers0042D4E5 resource/init gating and path
priority. A minimized window falls back from statistics to underground/surface;
statistics mode and zoom retain original word width. The structural native
oracle explicitly stubs all callees:2048 repeated cases,120 instructions,
FNV977609C5. C++ checks all512 input/result profiles. The statistics draw-path
audit finds no city/XTXT/RNG mutation under valid rendering state. All54 tests
pass Debug/Release; the new test also passes without assets. Underground numeric
composition, label auditing, remaining callbacks and publication still gate23.
Other M1 requirements remain open.

### Underground numeric sprite composition

`reports/m1/underground-sprites.md` recovers0042ED02/0042EE48 traversal and
visibility with continuous entity/special dispatch. All39 input/traversal/state
fingerprints match156 repeated native cases,679 instructions,FNV58B2B9D1.
Coverage includes full-width horizontal clipping, word projection, promoted top
comparison, boundary equality, clip overflow and atomic rollback. Surface native
output remains8BAF77A1 after shared code changes. All55 tests pass Debug/Release;
the three focused tests pass without assets. Labels, surrounding callbacks and
publication still gate23; normalized neighbor-label record250 mutation is the
next state boundary to recover. Broader M1 work remains open.

### Runtime map-label preparation

`reports/m1/map-label.md` recovers normalized neighbor record250 formatting and
ordinary label text preparation through0044033C. All196 input/output profiles
match784 serialized native cases with exact repeats,192 instructions,
FNV1D32EF49. Border precedence, rotation,20-byte cap, raw bytes, retained tails
and lazy inputs are covered; interior neighbor markers reject native undefined
segment reads. All56 tests pass Debug/Release; the new test passes without assets.
Label input sourcing and transaction composition, surrounding callbacks and
session publication still gate23. Broader M1 requirements remain open.

### Transactional label-enabled numeric frames

`reports/m1/labelled-view.md` connects normalized label preparation to both
numeric view compositions. Labels, XTXT, streams, shadow, dirty bounds and all
ordered text/primitive intents commit together; late failures preserve owners.
All24 input/output profiles match96 serialized native cases with exact repeats,
1881 instructions,FNVBEC838B5. Earlier text snapshots survive record250 reuse.
The57-test Debug/Release suite passes, and final lazy-input coverage passes in
both configurations and without assets. Disabled-view native baselines remain
unchanged. Runtime name sourcing, enclosing callbacks and session publication
remain before23 can be enabled. Other M1 requirements remain open.

### Load-time neighbor names

`reports/m1/neighbour-names.md` records the typed four-slot name builder from
0042812B/00423A44. It consumes resolved ANSI resource results, preserves tails,
handles signed kind IDs and empty loads, and rejects overflow atomically.
Resource extraction/resolution and session ownership remain unfinished;
this core operation alone does not enable phase23 or complete a plan task.

### Original neighbor-name resource source

`reports/m1/neighbour-resources.md` supplies the verified English/CP1252 resource
map through the existing successful-generation gate. All65536 signed-kind
requests match host Windows LoadStringA;1048 nonempty records have packed SHA256
3f7594b02ff4f8e7ff9adbc4370638d241c6e151435d085fb88ffd3355d890b6.
All45 extractor/resource tests pass, and complete C++ map serialization is
checked alongside the existing label corpus. Assets remain ignored. The
session's load/reload name ownership and enclosing callbacks still gate23.

### Session-owned runtime neighbor names

`reports/m1/neighbour-session.md` connects verified name initialization to saved
city loading. The session owns the native application buffer, retains suffixes
across reload/unload, and publishes only after all open calculations succeed.
Distinct-side resource bytes, shorter-name tails and late-name failure rollback
are covered. DEMOCITY continues to load. The enclosing redraw/panel callbacks
and phase23 transaction publication remain open; no task count changes here.

### Phase23 enclosing callback bindings and side effects

`reports/m1/phase23-callbacks.md` records actual MFC DDX/paint bindings, immediate
dialog-state effects and the main view's backing-bitmap repaint. The deferred
F6 minimap paint writes global statistics mode004B3004, so callback ordering must
survive publication. A persistent PE binding audit and negative control pass.
The source audit also exposes a receiver/global-active-view distinction that
must be represented for unequal registered views. Phase23 composition and
session publication remain open; no task is newly marked complete.

### Phase23 document transactions and session publication

`reports/m1/phase23.md` enables phase23 with explicit initial render runtime,
copied sprite metrics and a live registered-view environment. Receiver-selected
surface roots are independent of active-view helper zoom. All90 input/output
profiles match360 serialized native cases with exact repeats; altitude-boundary
cases distinguish10 from14 CRT draws. The document's XTXT, normalized labels,
streams, shadow/dirty state and ordered view/panel intents publish together.
Late-view failures roll back the attempted clock and every candidate owner.
The session refuses absent runtime/environment rather than choosing an empty
headless document. Ordinary paints must consume intents without rerunning the
numeric helpers. Phase24, phase0 finance, growth3..18, long runs and live MFC
migration remain open. No full-month or full-M1 completion is claimed.

### Phase24 city-advice prefix

`reports/m1/city-advice.md` supplies004623EE through004626D1, including notice
insertion and explicit status-resource/clear intents. All128 input/output
profiles match512 serialized native cases with exact repeats,259 instructions,
FNV8E8D909D. Signed/unsigned comparisons, account wrapping, one-draw choices and
late-failure rollback are covered. Original resource IDs use the verified table
provider. All60 CTests and47 extractor/resource tests pass. Status refresh, event
selection/location, callbacks and session composition still gate24; no task
count or whole-M1 completion changes here.

### Phase24 random-event selection

`reports/m1/event-selection.md` supplies004626DD through the common epilogue,
including post-epilogue switch handlers, original draw order, pending events and
coordinate ownership. All122 profiles match:114 defined output fingerprints,
three native divide faults and five detected uninitialized-coordinate reads.
The488 repeated cases reach283 instructions, FNV5D3B7651. New-city evidence
establishes one-based difficulties1..3 and a four-entry divisor table including
index0. The pollution no-acceptance path remains an explicit calculation failure,
not guessed coordinates. Phase24 callbacks/status refresh and session composition
remain open; no whole-M1 task is newly marked complete.

### Phase24 enclosing callbacks and status refresh

`reports/m1/phase24-callbacks.md` records toolbar/F6 deferred invalidation,
the9D neighboring-city immediate paint binding and the status refresh between
advice and event selection. Status refresh can replace the global selected-tool
CString buffer; its status snapshot must precede the event tail. No numeric
simulation or PRNG mutation was found in the inspected normal callbacks.
The persistent PE binding audit, changed-handler negative control, Python
compilation and whitespace checks pass. Transactional phase24 composition and
session publication remain open; no task count changes here.

### Phase24 transaction and session publication

`reports/m1/phase24.md` connects advice and event selection with explicit
session-owned event coordinates and ordered presentation intents. Status inputs
are captured before the event tail. Late failures roll back notice history,
random streams, coordinates and calendar and clear effect packets. Focused
composition/session tests, asset-free tests and fresh-context review pass.
All62 CTests pass in Debug and Release after successful builds.
Phase24 is enabled in the session; phase0 finance, growth3..18, deterministic
long runs and the live MFC adapter remain open. No full-month or whole-M1
completion is claimed.

### Phase0 monthly ledger and policy tail

`reports/m1/monthly-ledger.md` supplies00463FAC..00464303 after the conditional
January prefix. All324 profiles match1296 native serialized cases with exact
repeats,397 instructions and FNVE13C08FD. Monthly history/accrual precedes
inventory replacement; policy selection retains strict treasury comparison,
zero-to-three CRT draws and actual notice insertion. Late failure rolls back
every owner. Mutation controls and fresh-context re-review pass. Phase0 remains
gated on its budget/settlement/XMIC/newspaper/counter-reset composition; no
whole-M1 task is newly marked complete.
All63 CTests pass in Debug and Release after successful builds; the asset-free
ledger test, Python compilation and whitespace checks also pass.

### January XMIC native reference

`reports/m1/annual-micro.md` captures the actual00440A94 producer and its
integer/RNG/notice helpers.203 profiles produce812 repeated cases:191 normal
profiles, three plant-removal boundaries, six mass-removal boundaries, two
native D8 divide faults and one notice-newspaper boundary. The764 normal packets
have combined FNVA35DF505; the complete observed instruction set has1118 entries.
Slot149 and six-bit feedback mutation controls pass.
The audit identifies raw/file XMIC endian conversion, old/new scalar lifetimes,
all three streams, mutable locale and the separate F3 runtime input. C++
translation and real map-removal effects remain open; phase0 is still gated.
Review also established the explicit newspaper-extra option and its resource/
suppression bypasses. Final re-capture, Python compilation, output rejection
controls and whitespace checks pass. No C++ behavior changed in this increment.

### January XMIC numeric translation

`UpdateAnnualMicro` now matches all203 native inputs and191 normal outputs from
`reports/m1/annual-micro.md`. All12 removal/newspaper/fault cases reject with
the expected reason and complete record/scalar/notice/stream/runtime rollback.
XMIC words retain file byte order; old/new support lifetimes, all three streams,
ASCII locale mutation and explicit F3 input are preserved. The verified price/
index provider supports reached renewal without committing original payloads.
Late missing resources, non-ASCII conversion and lazy XTXT/cost cases pass, as
do50 Python extractor/resource tests and fresh-context review. Phase0 remains
gated on real removals, newspaper callbacks and settlement/budget composition;
no whole-M1 task is newly marked complete.


### Real timer dispatch during removal waits

`reports/m1/removal-timer-wait.md` implements complete0044C72D protocol and its
actual Win32/MFC wait service, including raw app-lifetime busy save/restore,
mandatory first Peek, unsigned absolute-deadline quirks and mutable MSG flow.
The app retains framework idle work but gates normal city advancement while
busy. The MFC smoke check fails without that guard and passes with it, including
nested dispatch and post-wait idle resumption.88 native profiles match352 traces
plus repeats,47 instructions,FNV71EE1AB1. Actual queue tests cover filtering,
registered TimerProc, generated timers, non-timer retention, WM_QUIT and cross-
thread sent-message delivery during Peek. This is real wait dispatch through
current MFC filtering, not original input bookkeeping or a completed native
heartbeat/presentation adapter. Plant effect consumption, AnnualMicro/phase0
and the remaining full-M1 exit condition remain open.
Verification: all79 CTests pass after successful Debug/Release full builds;
both asset-free wait tests, exact native fixture comparison, Python compilation,
whitespace checks and fresh-context design/implementation review pass.
Verification for this translation: all64 CTests pass in Debug/Release; final
focused producer checks pass with/without assets, including provider gating
with a stale generated header. All50 Python tests and whitespace checks pass.

### Shared footprint-removal mutation loop

`reports/m1/footprint-removal.md` implements0044B2FE..0044B4AA with the original
tile writer and metadata cleanup. All592 inputs/outputs match2368 serialized
native cases with exact repeats,247 instructions, FNV092D3375. It preserves
clipped traversal, rubble draws, both count channels, metadata thresholds and
wrapping FA counters. A late failure preserves every owned map/metadata/count/
stream/effect field. Mutation controls and fresh-context re-review pass.
This is not the full0044A2B1 wrapper: animation/timer callbacks, special branches,
dirty walks and numeric redraw remain open. Annual removal and phase0 stay gated;
no whole-M1 task is newly marked complete.
Verification for footprint removal: all65 CTests pass in Debug/Release after
successful builds. Asset-free tests, input/output rejection controls, Python
compilation and whitespace checks pass.

### Removal callback audit and partial redraw selection

`reports/m1/removal-callbacks-redraw.md` records the timer transport, static
message-map bindings, idle busy gate and demo-event side effects. Timer waits
can consume randomness and mutate event/option state, so they are not pure
pacing boundaries. `SelectDirtyRedrawPath` matches all 528 native structural
profiles (2112 serialized packets with exact repeats, 182 instructions,
FNV CE2B10F9), including separate traversal/raster clips and native top adjustment.
Numeric drawing, cleanup/reset/invalidation and timer reentrancy composition
remain open. Annual removal and phase 0 remain gated; no whole-M1 task is newly
marked complete.
Verification: all 66 CTests pass in Debug/Release after successful builds;
asset-free selection, negative controls, Python compilation and fresh-context
review pass.

### Partial-redraw numeric composition

`UpdateDirtyRedraw` now composes numeric surface/underground overlays with
0042DCFB cleanup state and ordered graphics intents, publishing model/labels/
streams/runtime/effects transactionally. The actual special receiver aliases
view clip and dirty storage; drawing also adjusts the persistent traversal clip.
Statistics prefix arithmetic preserves signed-word wrapping. Rejected clipping
retains the buffer binding and redraw word, unlike a successful draw. The
invalidation snapshot precedes dirty sentinel reset and includes numeric sprite
changes. The probe now executes real draw prefixes and cleanup in lifecycle
mode; numeric walk/body tails remain boundaries. Surrounding removal animation,
timers, special removal branches and phase0 integration remain open. No whole
M1 task is newly marked complete by this composition.
Lifecycle reference matches all 528 profiles / 2112 repeated serialized packets,
287 instructions, FNV24384AA9. Real marker mutation/invalidation, signed-word
statistics, brush selection and complete late-failure rollback pass, as does
fresh-context source review.
Composition verification: all67 CTests pass after successful Debug/Release
builds; both asset-free redraw tests, Python compilation, lifecycle rejection
controls and whitespace checks pass.

### Generic removal explosion frame

`reports/m1/removal-explosion.md` records numeric0044B0E2..0044B23E and the
real0044C28C dirty helper. `UpdateRemovalExplosionFrame` matches all192 native
profiles /768 serialized cases with exact repeats,147 instructions,
FNV4CC86865. It preserves signed geometry, two CRT draws per sprite, active-view
dirty width, raw sound/automatic flags and ordered graphics/audio/wait intents.
Each frame publishes transactionally, then the caller must consume timer/audio
state changes before resuming the next frame with current random streams.
Preparation rejection still reaches drawing as in the original. Late failure
rolls back every owned output; resume, mutation and fresh-context provenance
checks pass. The entire removal wrapper and annual/phase0 paths remain gated
on origin/special cases, dirty walks, actual timer handling and integration.
No whole-M1 task is newly marked complete.
Verification: all68 CTests pass after successful Debug/Release builds; the
asset-free frame test, native controls, Python compilation, whitespace checks
and fresh-context review pass.

### Entity dirty-region prerequisite

`reports/m1/entity-dirty.md` implements complete00443C05 before the enclosing
0042E439 tile walk. All544 native input/output profiles match2176 serialized
cases with exact repeats,237 instructions,FNV2F75467D. Signed-word bounds,
wrapped clip subtraction, type3 post-visibility extension, dirty sentinel/Union
semantics and repeated type5/6 length subtraction are preserved. Stateful native
controls establish22,15,8 minimum-sum values after1/2/3 calls with length7.
The85-byte original table provider is pinned and asset-gated; the manifest now
contains32 tables with DATA_USA. All53 Python extractor/resource tests pass,
including changed/truncated segment rollback. Fresh-context source/provenance
review passes. Tile metric geometry/composition and unowned high-XTXT entity
accesses remain open, along with the surrounding removal wrapper, timer
handling and phase0 integration. No whole-M1 task is newly marked complete.
Verification: all69 CTests pass after successful Debug/Release builds; asset-free
provider gating with a valid stale header, all53 Python extractor/resource
tests, stateful/native mutation controls, compilation and whitespace checks pass.

### Tile dirty-walk composition

`reports/m1/tile-dirty.md` implements complete0042E439 with actual entity dirty
expansion. All1600 native inputs/outputs match6400 serialized cases with exact
repeats,526 instructions,FNV55C211B5. The corpus covers all256 building bytes at
three zooms in both surface/underground modes and64 coordinate edges. Separate
native controls verify the promoted underground bottom/height-step fallback
and visible slot39 expansion with two invalidations. Early bounds, signed-word
geometry, unscaled pipe metrics, lazy owners and late-failure rollback are
preserved. OriginalTileDirtyTables supplies296 pinned rule bytes; the manifest
now contains33 tables with DATA_USA. All56 Python extractor/resource tests pass;
fresh-context review finds no actionable mismatch. The component is ready for
the enclosing removal wrapper; binding the existing origin query, special
cases, connection callbacks,
timers and phase0 integration remain open. No whole-M1 task is newly marked
complete by this increment.
A late native alias control exposed stale clip snapshots across nested entity
expansion. Explicit dirtyAliasesClip now resolves each helper's current dirty
owner; a failing regression was fixed and both native snapshot/alias controls
pass. Live constructor reachability of the special004B3818 storage is unproven
and is not claimed. Fresh-context alias review passes; normal corpus defaults
remain unchanged.
Final verification after alias correction: all70 CTests pass after successful
Debug/Release builds; both asset-free dirty tests, all56 Python extractor/
resource tests, independent/alias native controls, compilation and whitespace
checks pass. No original table payloads are tracked.

### Underground writer for removal callbacks

`reports/m1/underground-writer.md` recovers complete00435840. The helper matches
all1088 native input/output profiles /4352 repeated serialized cases,
44 instructions,FNVE70A4B8D. It preserves low-byte storage, full-signed-word
replacement classification, zone7 bypass and raw16 support-count wrapping.
Independent native controls cover overflow, underflow and same-byte negative
replacement; unsafe coordinates/missing XUND reject atomically. Fresh-context
review recomputed the native digest and independently passed the focused C++
executable. Terrain callback0043A199 still needs elevation/slope mutation and
recursive removal; the new writer supplies its underground-clear operation.
No whole-M1 task is newly marked complete; wrapper/timers/phase0 remain open.
Verification: all71 CTests pass after successful Debug/Release builds; the
asset-free writer test, native controls, compilation, whitespace checks and
fresh-context review pass. Resource extraction remains unchanged.

### Terrain reconstruction and nested-call protocol

`reports/m1/terrain-reconstruction.md` recovers numeric0043A199 using actual
building/underground writers and an opaque move-only continuation for recursive
removal. Begin returns NeedsRemoval without mutation; Continue retains original
XBLD but reads fresh post-child owners/environment, consumes once on success,
and remains retryable after atomic failure. It stores no borrowed model/table
pointers. All832 main native profiles match (589 returns,243 child boundaries),
3328 serialized cases with repeats,367 instructions,FNV3FA1AE45. Eight explicit
post-child native snapshots also match32 packets,FNVC787D955; they establish
parent-tail parity without claiming actual child-removal parity. Cached/live
fire tests, source writer/zoning order, shape50 bit5 carry, signed water/masks,
owner replacement and move/failure/retry semantics pass. The296-byte provider is
pinned and gated; manifest count is34 with DATA_USA. All59 Python extractor/
resource tests and fresh-context design/implementation review pass. The actual
child dispatcher, removal/timer composition and phase0 remain open; no whole-M1
task is newly marked complete.
Verification: all72 CTests pass after successful Debug/Release builds; the
asset-free provider/protocol check, all59 Python extractor/resource tests,
native guards, compilation and whitespace checks pass. Original payloads remain
ignored; actual nested removal and whole-wrapper/phase0 integration stay open.

### Common removal completion path

`reports/m1/removal-redraw.md` composes0044BACF..0044BC24: both leading
diagonal walks, the positive-Y final square using original call coordinates,
and actual numeric partial redraw. Duplicate calls and signed-word narrowing
remain intact. Reached tile/redraw failures retain city markers, labels, RNG,
runtime and previous effects. The320 native coordinate traces span size0..4
and signed edges with four stack fills plus repeat;110 instructions, trace
FNV0AEC9AD1. Aggregate bounds/counts derive from those coordinates and the
separately verified tile helper, not from executing native helper bodies in
this trace. Alias-order replay, successful surface/underground/statistics work
and late failure rollback pass. Whole-wrapper animation/timer orchestration,
special branches and phase0 remain open; no whole-M1 task is newly complete.
Verification: all73 CTests pass after successful Debug/Release builds, plus the
focused asset-free test, exact regenerated fixture comparison, Python compilation,
whitespace checks and fresh-context implementation/provenance review.

### Staged plant removal route

`reports/m1/plant-removal.md` composes the actual C9..CF size4 removal route:
origin query, retained-index entity dirty, cached receiver geometry, four real
frame/wait boundaries, footprint mutation and numeric common postlude. Candidate
owners accept dispatched timer changes; root publication is single-use after
completion. No live timer adapter or whole-removal parity is claimed.84 native
profiles cover seven plants, three zooms, animation on/off and ground/water,
four stack fills plus repeats,722 instructions. Sprite packets, frame dirty/CRT,
final map, sound and draw counts agree under explicit post-wait snapshots.
Active nonzero entity prefix, changed-origin water choice, unanimated resource
reachability, callback dirty/state retention, sealed owners and late failure
rollback are tested. The live wait dispatcher, unsupported removal branches,
AnnualMicro/phase0 and remaining full-M1 work remain open.
Verification: all74 CTests pass after successful Debug/Release builds, plus the
focused asset-free test, exact regenerated native fixture comparison, Python
compilation, whitespace checks and fresh-context design/implementation review.

### Demo timer event generation during removal waits

`reports/m1/demo-timer-events.md` recovers complete00462F5B with real retry,
CRT/feedback and coordinate semantics. The demo generator replaces pending and
clears suppression even when both were already set; normal phase24 gates do not
apply. Pollution resets only X, retains that reset across retries, and discards
an earlier valid candidate when a later accepted peak is invalid.127 profiles
match all508 serialized native packets across four stack fills plus repeat,
164 instructions,FNV12B53BBD. Independent controls cover locationless success
after pollution rejection, invalid final candidate replacing earlier valid one,
and missing-owner rollback after retry draws. The live countdown/heartbeat,
modal/palette/audio callbacks and actual WM_TIMER wait adapter remain open;
this helper alone does not enable AnnualMicro/phase0 or complete the M1 goal.
Verification: all75 CTests pass after successful Debug/Release builds, plus the
asset-free generator test, exact regenerated fixture comparison, Python compilation,
whitespace checks and fresh-context design/implementation/provenance review.

### Reentrant heartbeat numeric wrapper

`reports/m1/heartbeat.md` composes complete numeric00407ADC with the actual demo
generator and explicit external notice/reset/status/palette/audio boundaries.
Per-invocation control flow retains the native cached mode word while callbacks
and nested timer invocations use current shared owners. Notice contexts require
distinct RAII adapter tokens; callback resume is an uninterrupted numeric segment.
Unsigned countdown/tick wrap, exact-one palette gates, postcallback flag clears,
expiration bypass and mode2 alternate-beat throttling match560 native profiles,
2240 traces plus repeats,266 instructions,FNVBBD7C5E1. Native nesting preserves
separate stack/register/SEH/string contexts with shared model globals. Late
missing-owner retry does not replay callbacks or increment ticks again. Actual
resource/UI/reset/palette/audio execution, WM_TIMER delivery and reconciliation
with the sole live SimulationClock remain required; AnnualMicro/phase0 and full
M1 completion remain open.
Verification: all76 CTests pass after successful Debug/Release full builds. The
final AudioTransition naming correction passes focused Debug/Release and asset-
free tests; exact fixture regeneration, Python compilation, whitespace checks and
fresh-context design/implementation/provenance review pass.

### Shared live pacing and calendar binding

`reports/m1/clock-heartbeat-binding.md` removes duplicate speed/tick/pending
storage: SimulationClock binds a stable external HeartbeatRuntime and cannot be
copied or moved. Full HeartbeatInvocation and the legacy pacing-only route share
the original numeric calculations. Opaque validated load data permits atomic
Session/document publication without replacing the bound clock/runtime. Reset
preserves independent countdown/modal/status/palette/audio state, retaining the
established clock lifecycle policy rather than claiming native app-reset parity.
Full-heartbeat→TryStep, pending callback speed changes, mixed successive routes
and reset/reload continuity are tested; all560 native wrapper traces remain
unchanged. All77 CTests pass in Debug/Release, including MFC smoke checks, plus
three asset-free tests and fresh-context review. Runtime destruction/application
ownership policy, actual callback execution and WM_TIMER dispatch remain open;
no whole-M1 task is newly marked complete.

### Annual XMIC and actual plant-removal composition

`reports/m1/annual-removal-composition.md` records a staged annual kernel owning
the actual animated plant-removal operation. Newspaper and Center are explicit
callback ports; roots remain private until annual Commit. Child frames/waits,
current-owner reacquisition and the annual post-return XMIC clear are composed
without replaying previous rows. D7 and the cap helper read live regional counts;
FB..FE retains the entry cache. Two continuous native profiles across four stack
fills plus repeats match entry/return/final packets (1138 instructions), with
callback controls for cached police count and population versus live inputs.
All80 CTests pass after Debug/Release full builds; final focused and asset-free
checks pass. Regional FE mass removal and annual/phase0 integration remain open.
Full presentation timing/audio/newspaper panels retain the parent milestone
deferrals; no whole-M1 completion is claimed.

### Annual regional-removal continuation

`reports/m1/annual-regional-removal.md` completes the numeric FE size4 route and
annual message211/scan/credit/message212 continuation. The shipped switch entry
00441681 increments an FE-row counter omitted by Ghidra; current treasury gets
that cached count*100000 after scanning, independent of actual removed tiles.
Actual child operations preserve X-major scanning and current candidate edits;
optional owners remain lazy after messages. Native evidence expands to96 removal
profiles and five continuous annual profiles (1244 instructions), including
opposing X/Y scan-order controls and record replacement during a wait.
All80 CTests pass after full Debug/Release builds, with final focused/asset-free,
exact fixture regeneration, Python compilation and fresh-context review checks.
Annual/phase0 integration remains next; full M1 completion remains open.

### Complete monthly finance composition

`reports/m1/monthly-finance.md` records complete numeric00463EEC around the
actual owned annual child and existing monthly ledger. Verified settlement
factors are asset-gated; signed division, zero-factor skip/clear and wrapping
cash precede title and actual annual execution. Fresh low-funds state selects
menu-disable→clear automaticBudget→hint0 view refresh→message124, then the ledger
reads the current transaction-owned month and notice inputs. A const annual
view with staged forwarding prevents early child publication. Ten continuous
native profiles across four stack fills and repeats reach1433 original
instructions, including overflow, postannual predicate inversion, changed
receiver/month and real policy41 insertion with fresh resources. Full Debug/
Release builds pass81 CTests; asset-free, all60 resource tests, exact native
regeneration and fresh-context review checks pass. Outer phase0 budget,
subscription newspaper, calendar refresh and census reset remain next.

### Selected phase0 case kernel

`reports/m1/phase0.md` records source-ordered title, conditional budget numeric
wrapper, actual monthly child, subscription newspaper, late calendar refresh and
eight scan-total clears. Budget entry/exit are cursor/status ports; actual
Feedback(4) and all four music IDs remain numeric. Signed newspaper selection is
read after construction. A nonpublishing monthly execution capability prevents
early child Commit. Nine continuous native profiles across four stack fills and
repeats reach1540 instructions, including parent edits during an actual annual
plant wait that enable the fresh newspaper gate and retain scan totals until tail.
All82 CTests pass after Debug/Release full builds, plus asset-free, exact new and
unchanged prior native fixtures, Python compilation and fresh-context review.
Session integration remains step6 of2026-12-11-phase0-dispatcher.md: explicit
callback suspension, shared phase23 dirty/shadow owners, XMIC change detection,
stable live pacing and single final tick publication. Phase0 is not yet enabled
in SimulationSession; M1 remains open.

### Canonical session render owner

`reports/m1/session-render-owner.md` consolidates session dirty/shadow globals in
one DirtyRedrawRuntime. Phase23 stores metrics only and commits a temporary
subset view back to that owner; optional Phase0State reads the same storage while
retaining other removal/annual fields. Conflicting phase0/phase23 initialization
is rejected atomically. Tests prove shared post-render state, both conflict
paths, late-view rollback and independent legacy phase23 initialization. Full
Debug/Release builds pass82 CTests, with final focused and asset-free checks.
The continuation protocol in2026-12-11-phase0-session.md remains next, including
edited-time publication, one-time non-wait effects, reentrant callback claims,
XMic change detection and concrete adapter/native trace evidence. Phase0 is
still gated in the session; this is its shared-owner prerequisite.

### Phase0 session callback continuation

`reports/m1/phase0-session.md` records configured phase0 execution through actual
owned kernels, monotonically identified claimed callbacks and one final tick
publication. Entry/frame-wait/tail payloads are consumed separately; no default
callback success exists. Current candidate views validate the claimed identity;
captured annual receiver and fresh active helper inputs remain distinct. Tests
cover edited75→300→next301 time, retained live beats/pause, late rollback, reload/
reset identities, complete CityModel change detection and phase23→January plant
removal→later phase23. All82 Debug/Release CTests pass, with final focused and
asset-free checks. Concrete headless/MFC handlers and end-to-end native session
trace evidence remain next, followed by growth3..18 and full-M1 exit tests.

### Phase0 callback driver and native headless host

`reports/m1/phase0-callback-driver.md` records the required-host production driver,
exclusive operation ownership, deferred cleanup, reload/cancellation protection
and teardown handling. A concrete headless host drives actual Session kernels and
matches98 original state/sprite/argument boundaries across nine profiles using
stock settlement factors. Initial callback fixture normalization does not prove
native loading; entry/tail presence checks do not prove complete graphics intent
delivery. Live MFC migration is next, followed by growth3..18 and full-M1 exit tests.

### Growth access prerequisites and live migration dependency

Inspection of the live startup path shows the demo's next tick is growth phase11,
which Session correctly rejects today. Complete growth3..18 before switching the
live document's sole clock; skipping those phases would bypass city evolution.
`reports/m1/growth.md` records the recovered scan topology and complete native
power/proximity helpers0042B083/00448D3D. They match8788 power and38150 transport
cases, with actual native offset initialization and phase-exclusive code guards.
All85 Debug/Release CTests pass; the new access tests also pass asset-free.
Actual transport traversal00448E20, selection and mutations remain next, then live
host migration and full-M1 evolution acceptance. M1-36/37 remain open as a whole.

### Growth transport traversal

`reports/m1/growth-transport.md` records complete00448E20 gameplay outputs,
including14 modes, path backtracking, CRT order, traffic saturation and three
transit usage counters. A verified36th table supplies its rules.404 native profiles
cover all224 zone-mask combinations, signed loads/limits, explicit root scratch,
positive transit completion and backtracking after ring eviction; six profiles
require atomic rejection before native depth513 stack corruption. The native root
cost byte remains an explicit required input, with actual caller policy unresolved.
All86 Debug/Release CTests and61 resource tests pass, with asset-free rejection
controls and exact native fixture regeneration.
Candidate weighting/selection, footprint changes, decline and maintenance remain
before full growth/live enablement. M1-36/37 and overall M1 acceptance remain open.

### Growth renewal, abandonment and F7 mutation

`reports/m1/growth-building-mutation.md` records actual0042B1FD/0042BF8F/0042B630
through the count-aware tile writer, including native edge/draw order, raw split
words, complete footprint/anchor/flag changes and atomic validation rejection.
The37th original table supplies the overlapping base/variant arrays.1112 native
profiles across four stack fills compare complete tile planes, counters and CRT;
nonuniform land values and extra seeds distinguish spatial lookup and subdivision
order. The asset-enabled matrix cannot silently skip missing providers, and15
validation/resource controls run asset-free. These primitives remain unscheduled:
promotion/expansion0042B8C7, selection, maintenance and full scan composition must
follow before growth3..18/live enablement and full-M1 evolution acceptance.
Full87-test Debug/Release suites and62 resource tests pass, with final focused
checks in both configurations and asset-free validation controls.

### Growth expansion and candidate selection

`reports/m1/growth-expansion.md` records full0042C26A/0042C151/0042B8C7: exact
candidate fields/exclusions, anchor/road priority, live perimeter splitting and
source renewal.1104 pure cases and1096 mutation profiles repeat across four
stack fills, with literal native packet equality, all anchor ties, composed
threshold boundaries, every cleanup slot and observable split ordering.17 API
controls and all pure cases run asset-free. These complete the expansion
primitives; scan weights/accounting, maintenance and complete RCI composition
remain before growth/live scheduling and full-M1 acceptance.
All88 Debug/Release CTests pass, with asset-free pure/control checks and exact
native fixture regeneration. The original37-table resource provider is unchanged.

### RCI tile decisions and scan accounting

`reports/m1/rci-tile-decisions.md` records the reached RCI branch of00429D26:
vacant/anchor admission, actual power/transport, signed demand weighting, wrapping
scan totals, decline, construction renewal/F7, abandoned recovery and promotion.
The context retains pass-entry corner/F7 values and explicit transport root cost;
whole-tile validation failures roll back traffic, counters and CRT together.
The918-profile native matrix starts at the original parent entry and repeats
selected one/two-tile paths over four fills with literal gameplay-packet/trace
equality. It includes positive vacant growth, construction fallthrough, actual
class3 split/expansion, XVAL threshold pairs and cached F7/signed-count controls.
All89 Debug/Release CTests and16 asset-free controls pass; original37-table
resource extraction is unchanged. Non-RCI maintenance, special-zone placement,
full staggered scan, live Session/MFC migration and long-run M1 acceptance remain.
M1-36/37/39/40 and overall M1 are still open as a whole.

### Road, rail and small-bridge maintenance wear

`reports/m1/growth-transport-wear.md` records complete zone0 paths of00429D26
for69 road/rail/small-bridge IDs, with original Feedback(128) admission, selected
accounts10/13/11, exact funding/parity checks and count-aware mutations. Road
classification takes precedence over overlapping rail IDs. Ordinary decline
clears only XBIT80; bridge decline preserves flags and follows conditional draws
for four ordered tiles, retaining neighbour zone7 counting. The restricted API
rejects unsupported routes; it is not a generic whole-scan substitute.
The1248-profile native parent-entry matrix repeats over four stack fills with
literal packet equality, ordered writer arguments and per-stream counts. It
also runs entirely asset-free, alongside15 API controls. All90 Debug/Release
CTests pass; the original37-table provider is unchanged. Full growth scheduling
still requires highway removal, other non-RCI callbacks, special-zone placement
and complete scan composition. Live migration and overall M1 acceptance remain.

### Special-zone placement

`reports/m1/special-zone-placement.md` records complete0042C393, preclear0042D336
and the reached special-building paths of004342F7 with actual count/underground
writers and tile/entity dirty geometry. Runways count live cells, piers retain
direction priority and parent writes, and2x2 child refusal preserves source
preclear/postfix changes. F9 retains its exact search and ordered3x3 building/
pipe writes. Unknown IDs and raw zone/power behavior match the native parent.
Validation errors instead reject atomically, including late geometry/pipe errors.
Two verified rule blocks bring the provider to39 tables. Entity rules become
necessary only for reached active records, preserving existing dirty APIs.
The1472-profile native matrix repeats over four fills with literal gameplay/
runtime packets, selected ordered-child arguments and register/adapter guards.
All profiles and17 API controls also pass asset-free. All91 Debug/Release CTests
and72 resource checks pass. Remaining non-RCI callbacks, highway/removal and
underground maintenance, full staggered scan, live Session/MFC migration and
multi-year M1 acceptance are still open; the new helper is not yet scheduled.

### Military-zone scan composition

`reports/m1/military-growth.md` records complete00429D26 zone7 decisions through
the next tile, composing actual special-zone placement. A production selector
retains signed sector sums/doubles/divisions and source priority; the executor
owns CRT admission, native0-only fallback and mode5 existing-F9 suppression.
API errors roll back city/state/CRT/runtime/effects, including late pipe/corner
failure. Different accepted-but-unbuilt choices are verified against native
selected IDs rather than inferred from identical final maps.
The824-profile native parent-entry corpus repeats over four fills with literal
native packets, child IDs/returns and guarded stack/adapters. C++ packet hashes
and streams match, including a signed asymmetric/raw-zone discriminator. All
profiles and13 API controls pass asset-free; standalone1472-profile placement
regeneration remains identical. All92 Debug/Release CTests pass with no change
to the39 original tables. Other zone0/entity/zone8/9/underground branches,
full staggered scan, live Session/MFC migration and multi-year M1 acceptance
remain open. This completes the military branch, not the whole growth pass.

### Entity creation primitives

`reports/m1/entity-creation-primitives.md` records complete00442CAD slot selection
and0044389C heading arithmetic, dependencies for airport/seaport creation. The
allocator neither reserves nor clears records; heading retains signed16 overflow
and native half-distance comparisons. All2688 native cases repeat across four
stack/register fills, and the C++ slot results/heading hashes match. Mixed
occupied kinds, exhausted owners and joint INT16_MIN overflow are explicit.
All93 Debug/Release CTests pass. Actual creation callbacks, their runtime owner,
the other remaining growth branches, full scan/live migration and M1 acceptance
remain open; the39-table provider and scheduled phases are unchanged.

### Aircraft and ship creation callbacks

`reports/m1/airport-seaport-creation.md` records complete4448E9 airplane,444C3E
helicopter and444D8A ship creation using actual allocator/heading/CRT/dirty helpers.
Explicit runtime words preserve source counter/suppression behavior; missing
reached owners reject atomically. Inbound planes preserve occupied edge-marker
overwrite semantics, while ship selection retains the last exact0x10 water tile.
The normal sound0x205 request is captured after record/coordinates and before
counter/marker; no gameplay reentry requires suspension. All816 native profiles
repeat over four fills, with full native packets and independent C++ packet hashes
and stream/effect checks. API controls and the full corpus also pass asset-free.
All94 Debug/Release CTests pass with no new original table or scheduled phase.
Parent zone8/9 composition, train/ferry and other remaining growth branches,
frame runtime/movement, full staggered scan, live Session/MFC migration and
multi-year M1 acceptance remain open.

### Airport/seaport growth composition

`reports/m1/port-growth.md` records complete selected zone8/9 branches of00429D26
through the next tile with actual special-zone placement and aircraft/ship
creation. A production selector uses widened signed normal building counts,
distinct from military sectors. Placement/creation admission, local-versus-nearby
power, cached buildings, rotation/mask0x02 orientation and native0-only fallback
retain source behavior. Accepted-but-unbuilt placements suppress fallback;
E3-to-E3 duplicate refusals and successful E0/F0/F2 fallbacks are captured.
All786 parent profiles repeat over four native fills, including complete
placement/creation arguments, child returns, full published packets and sound
ordering guards. C++ packet hashes, selector choices, streams and effects match.
The18 ownership/rollback controls and full corpus pass asset-free; all95 Debug/
Release CTests pass. Shared824-profile military and1472-profile standalone native
regeneration is unchanged. No scheduled phase or original table was added.
Train/ferry, remaining zone0/underground maintenance, complete staggered scan,
frame runtime/movement, live Session/MFC migration and multi-year M1 acceptance
remain open.

### Train/ferry creation and route helpers

`reports/m1/train-ferry-creation.md` records complete4476CA/447AE8 eligibility and
direction search plus4454AB/4453D9 ferry and445634/4455C4 train creation. Native
Game/Feedback draw order, signed counters, neighbor ordering and unchecked train
slot0 writes are preserved. Ferry exhaustion skips later owners, its neighbor
count gate runs only once, and train neighbors stop at first native-created1.
Validation failure restores earlier tentative draws and public output sentinels;
only owned entity/marker maps and counters are committed.
Two pinned caller-supplied blocks bring the original provider to41 tables. No
extracted lookup values are embedded in tracked source/tests; synthetic inputs
distinguish every table array, word-coordinate wrapping and byte targets.
All1908 native profiles repeat over four fills with no numeric adapters and
match C++ packet hashes, results and stream states. Asset-free coverage runs1012
table-free/synthetic profiles and the15 API/identity controls. All96 Debug/Release
CTests and78 table/name checks pass. Parent train/ferry growth admission, other
zone0/underground maintenance, complete staggered scan, frame runtime/movement,
live Session/MFC migration and multi-year M1 acceptance remain open.

### Growth train/ferry admission

`reports/m1/growth-vehicle-admission.md` records complete selected zone0 ED/F8
admission through next-tile0042AC67 with actual train/ferry callbacks. The initial
Feedback(128) result rejoins the vehicle suffix regardless of value; only center
power reaches the second Feedback(4) gate. Signed ED/4 and F8/9 quotas are read
after that gate and retain exact truncated values, including signed extremes.
Parent and child draws roll back on missing reached owners; normal child caps
retain their distinct table/marker access rules. No first draw may be duplicated
by the future full scan dispatcher.
All1040 native profiles repeat across four fills with exact quota scalars and
child coordinate bindings. C++ packet hashes, quotas, streams and readonly owner
checks match. Added alternate/edge coordinates, unrelated XBIT flags, nearby-only
power and late child failure controls catch errors hidden by final-state no-ops.
All520 synthetic profiles and22 API/domain controls pass asset-free. All97 Debug/
Release CTests pass. No table or scheduled phase was added. FB..FE metadata,
highway/tunnel removal, other underground work, complete staggered scan, frame
runtime/movement, live Session/MFC migration and multi-year M1 acceptance remain
open.

### Special-building metadata maintenance

`reports/m1/growth-metadata.md` records the complete selected zone0 FB..FE
branch through next-tile0042AC67. One Feedback(128) draw is retained regardless
of its result. Eligible anchors update only XMIC byte1 from coarse land value,
crime and pollution, with sequential power/water halves before clamping0..12.
Lazy owner failures preserve city and all random streams. All2896 native
profiles repeat across four fills; all profiles and37 public controls pass
without original assets. Independent design/code/reference reviews pass.
All98 Debug/Release CTests pass. No table or scheduled phase was added.
Highway/tunnel/general removal, remaining underground maintenance, the complete
staggered growth scan, frame runtime/movement, live Session/MFC migration and
multi-year M1 acceptance remain open.

### Bridge segment query for general removal

`reports/m1/bridge-segment-query.md` records complete numeric004546C0 for owned
native reads, required by the size2 bridge-chain route of0044A2B1. Signed AX,
corner priority and road/water/fallback distinctions match3520 native cases
across four fills. Reached unsafe neighbors return unavailable, preserving
early edge successes and preventing row aliases. Fourteen public controls and
all3520 results pass without original assets. Independent design/code/reference
reviews pass; all173 native instructions are observed. All99 Debug/Release
CTests pass. No table, random draw or scheduled phase was added. Bridge-chain
mutation/animation/terrain continuations, tunnel removal, port clusters and
remaining ordinary wrapper branches still precede complete growth maintenance
and staggered scan. Frame runtime/movement, live Session/MFC migration and
multi-year M1 acceptance remain open.

### Bridge removal span composition

`reports/m1/bridge-removal-span.md` records complete0044A706..exclusive0044AAA4
with actual tile/entity dirty helpers, building/count writes, CRT and sprite
dirty geometry. Size2 classifier13/14 dirties four corners;15/16 dirties only
the root while removing all four. One sprite choice is reused for all four
draws; the root write lies between the first and remaining sprites. Cached
receiver scales, current origins, root water-height sample and live active
dirty width retain their distinct native roles. Whole-state/count/event packets
match770 native profiles across four fills, including all sprite selectors,
flips, asymmetric elevation and live entity kinds1..16. Error rollback retains
prior effects and unrelated owner identities. All profiles pass asset-free.
All100 Debug/Release CTests pass; independent code/reference reviews complete.
No table or scheduled phase was added. Parent backward/forward traversal,
endpoint terrain continuations, prepare/cleanup/sound/wait/common redraw still
need composition before complete bridge-chain removal. Tunnel/port/ordinary
removal branches, full growth scan, frame movement, live migration and multi-year
M1 acceptance remain open.

### Selected bridge-chain lifecycle

`reports/m1/bridge-chain-removal.md` records selected size1/size2 chain routes
through0044A2B1 return. Entry/origin/direction caching, both walks, asymmetric
endpoint repairs, real terrain continuations, span composition, one parent
animation wait and current-context common redraw are implemented. Ordinary
catalog size2 admission includes safe raw origins such as y128 without changing
other callers' bounded origin contract. Mutable owners are sealed during Ready;
failed terrain returns expose an explicit post-child retry state.
All188 whole-state/count/RNG/graphics-intent packets match original runs over
four fills, including actual leading/trailing C9/FE removals, zero-span and
post-child spans, both mixed-ID walks and the south edge. The full corpus and
public lifecycle/owner controls pass asset-free. No table or scheduled phase
was added. All101 Debug/Release CTests pass; independent code/reference review
is complete. Child execution, bitmap ownership and real timer dispatch remain
explicit caller preconditions; live MFC adapter wiring is still required.
Tunnel, port-cluster and ordinary fallback removals, remaining growth maintenance,
full staggered scan, frame movement, live migration and multi-year M1 acceptance
remain open.

### Tunnel removal lifecycle and renderer scratch

`reports/m1/tunnel-removal.md` records the3F..42 route through0044A2B1 return.
Both endpoint explosions/four CRT calls and presentation are unconditional;
animation gates only sound and the100ms filtered pump. Explicit Presenting and
Waiting returns preserve real callback/dispatch ordering before current-context
numeric redraw at the terminal coordinate. The scan retains interior structures
while clearing elevation high bits and stops at any portal ID. Exact Prepare
snapshots handle the special receiver's dirty-rectangle alias.
All194 native packet digests match over four literal-repeat fills, including
an underground witness separating both portal height-update orderings. Public
controls exercise late/post-callback failure and successful numeric surface
redraw with changed metadata/random. Plant and bridge wrappers also now empty
rasterClip at Cleanup and capture their early Prepare rectangles; regressions
failed before both corrections. All three affected owner suites pass asset-free.
All102 Debug/Release CTests pass; independent code/reference reviews complete.
No table or scheduled phase was added. Actual presentation/paint and timer work
remain explicit caller preconditions pending live adapter wiring. Port clusters,
ordinary fallback removal, remaining growth maintenance/full scan, frame movement,
live migration and multi-year M1 acceptance remain open.

### Port-cluster removal lifecycle

`reports/m1/port-cluster-removal.md` records the DD/DE and DF/E0 routes through
0044A2B1 return. The original bounded LIFO ring retains duplicate pops and drops
its oldest pending entry on overflow. Airport rubble randomness is consumed on
every pop; seaport replacement consumes none. Native mask/order, asymmetric
water/ground sprite heights, cached/live scales and the south X-vs-Y guard are
preserved. Traversal and common redraw use the original click despite moved
origins; the signed size2 bridge classifier and cached size remain distinct.
Animation has explicit presentation and timer returns before fresh-context
redraw. Ready owners are read-only, failures seal private state and publication
is single-use. Size1 origin does not prematurely validate unused rotation.
All98 native packet digests match across four literal-repeat fills; independent
reference review additionally matched all14,464,958 bytes and26,666 pop records,
including12,452 duplicate pops and432 dropped entries. All53,332 counter writes
were checked individually. Six profiles were independently replayed at four
fills. Public controls cover unsafe reads, callback edits/failure and successful
numeric redraw. All103 Debug/Release CTests pass, and the new suite passes
asset-free. No table or scheduled phase was added. Actual graphics binding,
presentation/paint and timer dispatch remain host preconditions pending live
adapter wiring. Ordinary fallback removal, remaining growth maintenance/full
staggered scan, frame movement, live migration and multi-year M1 acceptance
remain open.

### Ordinary removal prefix

`reports/m1/ordinary-removal-prefix.md` records0044B256..exclusive0044B2FE after
animation and before footprint mutation. Cached F3/D0/DB/FF re-enable features
0/1/2/3 with actual setter requests; cached D7 reads current origin metadata and
performs wrapping sector-mask subtraction, including reserved records51..60 and
zero-delta writes for shifted counts16..31. Only reached optional owners and
coordinates are required, successful no-op clears effects, and failures retain
prior state/events. Native code/data-read/write/frame guards and four fills
prove2,336 cases over67,744 packet bytes; independent arithmetic/evidence review
and176 bounded native replays confirm the reference. Asymmetric and second-origin
controls distinguish input coordinates, cached types, metadata fields and failed
event preservation. All104 Debug/Release CTests pass; the new suite passes
asset-free. No table or scheduled phase was added. The ordinary wrapper's
animation/frontend returns, footprint/terrain/redraw composition and full removal
dispatcher remain open under2026-12-11-ordinary-removal.md. Remaining growth/full
scan, frame movement, live migration and multi-year M1 acceptance still follow.

### Removal origin early returns

`reports/m1/origin-fast-paths.md` records a prerequisite found during ordinary
removal review. Native table sizes outside2..4 preserve the click immediately;
size0 no longer enters marker normalization or requires absent corners. Raw
removal queries ignore rotation on native singleton/aligned/fast-size exits,
while bounded QueryOrigin retains its valid-rotation and bounded-result policy.
Reached marker reads and owned input bounds still reject unsafe cases. The
size0 edge regression failed first, then passed. Four synthetic matrices cover
1,024 byte-ID/rotation cases, including144 distinct signed table results and
exact transport writes. Independent strict emulation replayed all4,096 fill
variants and matched6,144 packet bytes. All104 Debug/Release CTests pass and
the catalog suite passes asset-free. No table or random draw was added.
Ordinary-wrapper composition remains open. Its terrain tail's targets are
provably just-cleared footprint cells(XBLD<=4); no unreachable child-return API
is required. The existing bridge endpoint continuation remains necessary.
Remaining growth/full scan, movement, live migration and multi-year/live M1
acceptance remain open.

### Ordinary removal lifecycle

`reports/m1/ordinary-removal.md` records the complete ordinary route through
0044A2B1 return. Cached original click, origin/size/type/projection/receiver scale
compose with current callback owners, metrics and view data. Explicit Present,
first-frame sound, per-frame waits and frontend returns precede footprint/tail
work. Mode/water/rotation derive from private State. The terrain tail visits
exactly just-cleared cells(XBLD<=4), including four ordered transport corners;
its recursive removal path is unreachable for native-acquired footprints.
Every C++ packet byte matches224 native profiles/four fills over31,517,314 bytes.
Independent arithmetic verifies1,918 sprites,226 frames,4,385 CRT calls,209
terrain targets,61 Menu calls and2,804 counter writes. Additional stack-fill
replays and initializer guards cover terminal resource failure. Successful
numeric redraw controls verify graphics order, fresh overlay randomness and
callback state; stale water/mode/rotation regressions fail before correction.
All105 Debug/Release CTests pass, and the complete new suite passes asset-free.
No table or scheduled phase was added. Actual graphics binding, frontend and
filtered-timer execution remain host preconditions pending live migration.
Unified removal selection and growth/annual caller migration are next. Full
growth scan, frame movement, live integration and multi-year/live M1 acceptance
remain open.

### Unified removal dispatch

`reports/m1/removal-dispatch.md` records the complete selection facade over
Noop/Bridge/Tunnel/Port/Ordinary. Native precedence and one entry prefix match
6,400 original selections/four fills. Typed effects preserve callback and child
return boundaries; private State owns current mode/water/rotation. Actual unified
children retain representative bridge packets and failed-tail retry semantics.
Port size0 now matches four additional full native profiles. Ready failures seal
private owners; no-op roots0..5 skip unused metadata/resources and commit once.
All106 Debug/Release tests and both affected asset-free suites pass. No table or
scheduled phase was added. Growth/annual caller migration is next; full growth
scan, frame movement, live integration and multi-year/live acceptance remain open.

### Annual and Session general-removal callers

`reports/m1/annual-general-removal.md` records private recursive removal frames
in annual XMIC and general route/callback forwarding through finance and Session
phase0. Per-call IDs/receivers survive nested returns and continue across regional
roots. Actual Present/Wait/Frontend boundaries, child entry/tail consumption,
current global owners and final-only publication are preserved. Native three-level
and sibling call captures plus the unchanged annual/finance/phase0 expectations
verify composition. Failed returns repair the active parent's tail without child
replay. Internal CRT/feedback accounting excludes external callback draws.
All107 Debug/Release tests and four affected asset-free suites pass. No table or scheduled
phase was added. Growth maintenance/general consumers, complete staggered scan,
frame movement, live adapters and multi-year/live M1 acceptance remain open.

### Remaining maintenance admission research

`reports/m1/growth-maintenance-admission.md` closes the first recovery gate for
zone0 highway and decoded A..F underground maintenance. Original feedback/CRT
and underground writes match2196 cases, four fills twice, with guarded first
Center/general-removal boundaries. Actual child/Center returns are not faked.
Comparison-straddling and nonzero-admitted feedback cases detect wrong modulus,
raw-CRT, whole-state gating and byte-addition alternatives; all weather bytes
reach both thresholds. Post-child notice39/cached-view order is static PE
evidence pending continuous composition. No C++ pass or scheduled phase was
added. Owned growth-maintenance/general-removal continuation and the complete
staggered scan are next; movement, live adapters and multi-year/live acceptance
remain open.

### Owned remaining growth maintenance

`reports/m1/growth-maintenance-operation.md` records the selected highway,
otherwise-unhandled zone0 and decoded A..F underground tile continuation. All2196
admission/writer cases and512 original ownership routes match. Five continuous
original caller/general-child captures verify cached receiver/fresh zoom, real
nested return, late notice inputs, surviving callback ED target and unanimated
tunnel presentation. Annual and growth share the verified private recursive
RemovalCalls owner; failed tails repair without child replay. Published counters
exclude external callback draws. All108 Debug/Release tests and four affected
asset-free suites pass. No new table or scheduled phase was added. Complete
staggered traversal/caller composition is next; frame movement, live adapters
and multi-year/live M1 acceptance remain open.

### Complete growth traversal recovery

`reports/m1/growth-scan-traversal.md` records87 complete original00429D26
profiles through actual cdecl return, with numeric maintenance children, all16
scheduled offsets, empty/noncanonical starts and a shared16-pass city sweep.
Actual loaded branch inputs, cached prologue fields and exactly ordered footer
stores are checked. The sweep observes32 earlier-pass surface changes. Independent
funding and signed/unsigned threshold witnesses reject wrong account/compare
models. No C++ scan or scheduled phase was added by this research gate. The
complete owned pass and Session consumer composition are next; frame movement,
live adapters and multi-year/live M1 acceptance remain open.

### Owned staggered growth pass

`reports/m1/growth-scan-owner.md` records the private whole-pass owner and actual
tile-helper dispatch. All87 numeric whole-pass projections and five complete
removal passes match, including674 later positions after each removal tile.
Callback owners, final-only publication, late failure rollback, invocation-scoped
removal identities, cached mask and per-search scratch binding are covered.
Initializer, actual Present suspension and typed resource-init/receiver receipts
have explicit native/C++ guards. Both full configurations pass109 tests; the
affected scan/RCI suites also pass without original assets. No phase was enabled.
Broader positive mixed-family and combined multi-root/retry evidence precedes
Session integration. Frame movement, live adapters and multi-year/live M1
acceptance remain open.

### Cross-tile removal and metadata evidence

The owned growth corpus now includes nested-tail repair followed by a second
callback-installed root, then a downstream FB metadata update. Seven complete
native profiles match; the original five digests remain unchanged. Active and
retired frame keys, captured receivers, no-op-only empty steps and the exact
metadata write boundary have explicit guards. GrowthScan passes focused Debug,
Release and asset-free checks. Production C++ is unchanged in this follow-up.
Positive port/military intents, remaining mixed-family/cached-context evidence,
Session integration, frame movement, live adapters and multi-year/live M1
acceptance remain open.

### Whole-pass port and military evidence

Nine complete native passes now match the portable owner, including ordered
port invalidations, aircraft and ship creation, retained ship quota, fallback
placement and two positive F9 footprints. Military emits no UI intents in these
captures. All mutable owners remain private through effect consumption and
unchanged vehicle sentinels are checked. Focused Debug/Release checks pass;
see [evidence](../../../reports/m1/growth-scan-special.md). This closes the
positive port/military numeric-effects portion of the composition gate. Mixed
callback/family and cached-context evidence, Session integration and subsequent
frame/live/multi-year acceptance remain open.

### Callback-installed RCI and aircraft composition

An asset-free owned-pass case now reaches Center, changes rotation0 to1, changes
F7 population/count inputs and installs later airport and RCI tiles. The created
plane records orientation2 from live rotation. Exact boundaries at the two RCI
tiles prove admission under the cached80 mask and rejection under live20; a final
aggregate alone would not distinguish those paths. The cached F7 flag is checked,
but this case does not exercise positive F7 conversion. Candidate city/entity,
RNG and census data remain private and are compared after the single commit.
GrowthScan passes Debug, Release and the separate asset-free Debug build. Fresh
review found and resolved an aggregate-total false positive and missing
publication assertions, then reported no remaining material findings.

This is owned composition evidence, not a new native combined callback capture.
Native mixed-family/cached-context evidence and positive F7 conversion remain
open, followed by Session integration and frame/live/multi-year acceptance.

### Native callback-context composition

The combined Center-to-aircraft/RCI path now has a complete728-visit native
reference and matching asset-free owner replay. Exact RCI boundaries distinguish
cached mask80 from updated rotation1, while aircraft receives live orientation2.
The actual no-op general child and suppressed notice39 run continuously. Four
literal fills, existing-probe compatibility and focused Debug/Release/asset-free
checks pass. See [evidence](../../../reports/m1/growth-scan-context.md). Positive
cached F7 conversion, remaining mixed trajectories, Session integration and
subsequent frame/live/multi-year acceptance remain open.

### Positive cached F7 conversion completed

The follow-up complete native pass now proves positive F7 conversion after
Center makes the live predicate false. Actual helper entry and four ordered
writers, boundary maps/counts, cached admission and live placement corners match
the portable asset-free owner replay. The live-gate negative control fails the
required conversion witness. Four fills and focused Debug/Release/asset-free
checks pass; the prior profile hash is preserved. See
[evidence](../../../reports/m1/growth-scan-f7.md). This supersedes the earlier
pending-F7 notes. Other mixed trajectories, Session integration, frame movement,
live adapters and multi-year/live M1 acceptance remain open.

### Growth Session runtime ownership

The first [Session integration task](2026-12-12-growth-session.md) is complete.
Explicit copied frame vehicle runtime shares one canonical redraw object with
phases0/23, and conflicting seeds fail atomically. Pairwise ownership, isolation,
phase23 publication without phase0 and asset-free error provenance are covered.
Full109-test Debug and Release suites pass. Growth scheduling and callback
continuations remain gated pending the subsequent integration tasks; full M1
acceptance is unchanged. See [evidence](../../../reports/m1/growth-session-runtime.md).

### Growth Session continuation completed

Session now runs all 16 growth offsets transactionally with separate typed growth
callbacks, attempt-owned explicit scratch inputs and constrained nested return
repair. Headless tests cover actual child/effect ordering, callback edits affecting
later tiles, last-tile rollback, pause and stale IDs. Full 109-test Debug/Release
suites and focused asset-free checks pass. See
[evidence](../../../reports/m1/growth-session-continuation.md). Exclusive callback
driver dispatch/cleanup, scheduled native trajectories, complete-month tests,
frame movement, live adapters and multi-year/live M1 acceptance remain open.

### Shared growth callback dispatch and cleanup completed

The existing exclusive driver now dispatches typed phase0 and growth requests,
with one cancellation and cleanup path. Nested child/parent/second-root binding
keys, ordered intent consumption, repeated resource repair, numeric-failure
cleanup, stale replacement and teardown reentrancy are verified. All 109 CTests
pass in Debug and Release; focused asset-free checks pass 2/2. See
[evidence](../../../reports/m1/growth-callback-driver.md). Scheduled native
trajectories, train/ferry witnesses, complete-month tests, actual live callbacks,
frame movement and multi-year/live M1 acceptance remain open.


Scheduled train/ferry increment: native canonical phase3 and Session post-Load
entry/exit owner hashes agree for ED saved8/frame1, F8 saved36/frame3, and F8
saved18/frame1 with one first-terminal water candidate. Actual utility init,
1024-tile native returns, updated-count negative controls, four literal fills,
and unchanged prior utility corpus are verified. Focused Session Debug/Release
and asset-free tests pass. See [evidence](../../../reports/m1/growth-scheduled-vehicles.md). This closes
the repeated ED/F8 admission witness only. Remaining Task4 mixed scheduled
callback/provider comparisons, Task5 complete-month/cross-phase proof, frame
movement, physical Win32 growth callbacks and multiyear/live acceptance stay open.


Scheduled callback/metadata increment: canonical phase3 native and Session
entry/exit projected owner hashes agree after actual utility initialization.
Center edits feed a later FB metadata update, with ordered Center/Entry/Tail,
explicit maintenance notice count, private publication, four literal native
fills and omitted-edit negative control. Original shared-harness lookup bytes
are restored from the supplied PE. Focused Debug/Release/asset-free Session
checks pass. See [evidence](../../../reports/m1/growth-scheduled-callback.md).
This covers no-op removal and later metadata only; Task4 remains open for other
mixed scheduled callback/provider witnesses, followed by Task5 full-month proof
and the remaining live/multiyear M1 acceptance.


Scheduled RCI/aircraft context increment: canonical phase3 native and Session
projected entry/exit owner hashes agree with original providers and actual Load
initialization. Center changes rotation/population/random and installs later DD
and abandoned RCI. The RCI contribution retains the cached entry mask; aircraft
orientation observes live rotation. Four native literal fills and separate
mask/rotation negative controls pass. Public packet/calendar stay unchanged
after claimed Center edits, after resolve, and at later boundaries. Targeted
Debug/Release/asset-free Session checks and final review pass. See
[evidence](../../../reports/m1/growth-scheduled-context.md). Positive original-
provider F7, other scheduled mixed child trajectories and Task5 complete-month
proof remain open, along with movement and live/multiyear acceptance.


Scheduled positive F7 increment: canonical phase3 with original providers and
actual Load initialization matches native entry/exit projected owners. Center
makes the live F7 predicate false; the later construction still uses the cached
true gate to convert four cells, with live rotation1 corner markers and counts
104/-4. Mixed aircraft and abandoned-RCI witnesses remain present. Four literal
native fills, an exact-boundary live-gate negative control, targeted Session
Debug/Release/asset-free checks and fresh review pass. See
[evidence](../../../reports/m1/growth-scheduled-f7.md). This closes positive
original-provider scheduled F7 evidence only. Other mixed scheduled children,
Task5 complete-month/cross-phase proof, movement, Win32 callbacks and
multiyear/live M1 acceptance remain open.


Scheduled powered RCI transport increment: canonical phase3 native and Session
projected entry/exit owners agree with actual utility and radius initialization,
original providers, and root0 read during backtracking. A whole-pass rootA5
control changes the native owner hash. Session copies appended input across
Center despite live caller/environment mutation; missing input fails at exact
(4,12), after Center/Entry/Tail, with public owners/all calendar fields unchanged
and continuation identities retired. Targeted Debug/Release/asset-free checks
pass. See [evidence](../../../reports/m1/growth-scheduled-transport.md).
Other Task4 mixed scheduled children and Task5 complete-month/cross-phase proof
remain open, as do movement, physical callbacks and multiyear/live acceptance.


Scheduled port/military increment: two canonical phase3 native/Session
entry/exit projected owner comparisons pass with actual utility initialization,
original providers and explicit shared metrics. Port E1 then EA proves updated
building-count selection and ordered TileEffects consumption before publication.
Two military F9 footprints write18 building/underground cells and transfer18
sector counts without normal-count leakage. Four literal native fills, unchanged
four-profile utility defaults, targeted Debug/Release/asset-free Session checks,
full Session calendar/continuation checks and fresh review pass. See
[evidence](../../../reports/m1/growth-scheduled-special.md). Task4 remains open
for scheduled nested/Frontend trajectories; Task5 complete-month/cross-phase,
movement, physical callbacks and multiyear/live acceptance remain open.


Scheduled Frontend increment: native/Session canonical phase3 entry/exit
projected owners agree for real underground-maintenance F3 removal, ordered
Mark5/Menu masks, callback treasury/later-FB edits and metadata processing.
Four native fills and omitted-edit control pass. Session verifies private
publication, full calendar, success/failure identity retirement and lazy
missing-metric rollback after Frontend. Targeted Debug/Release/asset-free checks
and fresh review pass. See [evidence](../../../reports/m1/growth-scheduled-frontend.md).
Scheduled nested retry/two-root evidence remains for Task4; Task5 complete-month/
cross-phase, movement, physical callbacks and multiyear/live acceptance stay open.


Growth Session Task4 is complete: scheduled nested retry/two-root ownership and
ordered sprites now match original-provider native reference, completing the
[Task4 evidence audit](../../../reports/m1/growth-scheduled-nested.md). Targeted
Debug/Release/asset-free checks and review pass. Task5 complete-month/cross-phase
proof is next; M1 remains open for that work, movement, physical callbacks and
multiyear/live acceptance.


Growth Session Task5 and its five-task integration plan are complete. Two actual
25-phase months cross a year boundary with distinct offset counter trajectories,
phase0 reset/growth accumulation/phase21 consumption, independent tick/call/
calendar checks and in-flight pause semantics. The phase22 paused-decision tests
remain in the suite. Full109-test Debug/Release suites pass (256.79s/54.73s),
asset-free checks pass2/2 and review has no remaining material findings. See
[completion evidence](../../../reports/m1/growth-session-month.md). Continue the
milestone-wide headless runner, live session migration/publication, remaining
frame work and multi-year/live acceptance. M1 remains open.

### Integrated M1 review build, 2026-12-12

The [headless runner](2026-12-12-headless-runner.md) is complete. The
[acceptance record](../../../reports/m1/acceptance.md) supersedes earlier
progress notes on the CLI, document migration, live publication and replay.
M1-13 and M1-41 now use a session per document and update all attached maps
when the committed renderer inputs change. The first live year matches the
CLI digest under the same logical policy. The [replay record](../../../reports/m1/replay-baselines.md)
covers the M1-42 runs and M1-43 performance samples. Remaining open checks
include full desktop callback and entity movement equivalence, integrated
long-run invariant coverage beyond the measured checkpoints, and direct
interactive review. The user subsequently accepted this build on 2026-12-12
and requested M2. The original desktop differences remain recorded above.
