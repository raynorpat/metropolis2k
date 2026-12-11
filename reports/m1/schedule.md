# M1-03: Win95 normal-city dispatch contract

Date: 2026-12-10. Status: structural recovery complete; algorithms, field schema
and original-runtime captures remain assigned to later M1 tasks.

Current session coverage (2026-12-11): phases1,2,19..23 are executable with their
required explicit environments and runtime owners. Phases0,3..18,24 remain gated.
The latest phase23 record is [phase23.md](phase23.md); earlier progress entries
below describe their respective increments rather than current total coverage.

`city-advice.md` now implements the004623EE prefix through004626D1, including
notice insertion and status-text assignment intents. The following status refresh
and event-selection tail are still required; phase24 is not yet enabled.

`event-selection.md` now supplies that numeric tail, including pending/location
writes and exact CRT/feedback ordering. Undefined coordinate scratch and native
divide faults reject atomically. Status-refresh/control/panel auditing and full
transactional composition still gate phase24; this is not a no-op replacement.

## Target and evidence boundary

Target: `work/win95/simdemo.exe`, PE32 image base `00400000`, SHA-256
`4AA2E3A2C11CEA2CEB0A2475042623BDCDDBBC631D4FC874BF51FADB4FD58FF0`.
The executable was read, not patched or launched for this task.

`SurveyWin32Schedule.java` surveyed 46 exact function entries in the existing
Ghidra project, exporting decompilation, instruction listings, resolved direct
calls and static data references into ignored `work/m1/dispatch/`. All 46
decompiled; none needed a transient function definition. The project was opened
read-only. This is local Ghidra/Capstone evidence, not a REA-server evidence record.

`probe_win32_dispatch.py` separately executes the original dispatcher's x86
instructions under Unicorn, with **every called function stubbed**. It checks
the original branch structure and argument/order selection for 25 consecutive
phases and 20 guard cases. It does not execute power, growth, finance, UI or any
other pass. Its results are not a whole-city simulation or runtime observation.
Only dispatcher-owned writes and control flow are observed by that probe.

Checked-in `schedule-calls.tsv` records all 48 root call sites, their raw and
resolved targets, phase/guard and assigned task. Its 30 distinct targets are
accounted for below. Raw listings, decompiled source and full traces stay ignored.

## Entry, calendar and ordering

`004763A6` calls `0040EB0F` through the existing app idle path for an active city
when speed is not pause and the pending-step flag is set. That outer pacing
behavior was recovered in M1-01/02. This report concerns one call to `0040EB0F`.

At `0040EB25`, the dispatcher increments signed 32-bit elapsed steps at
`004B3A04`. Before selecting a phase it writes:

- `004B3C1C`, signed 16-bit month: `(steps / 25) % 12`.
- `004B3FE8`, 16-bit season: `((month + 1) % 12) / 3`.
- `004B3C20`, signed 16-bit elapsed year: low 16 bits of `steps / 300`.

The binary uses signed IDIV, not floating-point calendar arithmetic. The jump
table is `0040F0BE`, indexed at `0040EBCC` by `steps % 25`; its 25 entries map
to the case blocks below. Negative/extreme elapsed steps and narrowing are
schema/clock compatibility questions for M1-04/07/11; the structural probe uses
valid positive steps and does not establish all overflow behavior.

The demo loads elapsed step 9,610 (phase 10). The next 25 calls execute phases
`11,12,13,14,15,16,17,18,19,20,21,22,23,24,0,1,2,3,4,5,6,7,8,9,10`.
The first monthly boundary is step 9,625, February 1982. A representative year
boundary is 9,899 → 9,900, January 1983, elapsed year 33 from base year 1950.

### Before the phase switch

At `0040EB7A`–`0040EBB1`, callback `0042727E` runs only when all hold:

1. Signed 32-bit `004B6B44 > 0`.
2. Sign-extended **elapsed-year short** is divisible by `004B6B44`.
3. Month is zero.
4. `steps % 25 == 0`.

This is not calendar-year divisibility. `0042727E` in this demo is exactly
`MOV EAX,1; RET`; it has no state effect. Calling it an autosave implementation
would overstate the evidence. Preserve its guard in the schedule record and
classify the actual demo callback as a no-op, not as missing simulation.

## Phase table

The phase table gives executable order. Implementation order in the milestone
plan must not reorder these calls. Entry classifications describe observed
responsibilities; internal formulas and complete callback effects are separate gates.

| Phase | Case address | Ordered root work | Owner |
|---|---|---|---|
| 0 | `0040EBD3` | Date/title `004091CB`; conditional budget `00463C4E(0)`; accounting/history `00463EEC`; conditional newspaper constructor/modal/cleanup; refresh derived calendar; clear eight counters | M1-11, M1-30/34, M1-05 compatibility, M1-40 |
| 1 | `0040ECC2` | `00458117`: power rebuild/source scans, nested `00458250` propagation | M1-14–17 |
| 2 | `0040ECCC` | `0045AD35`: combined statistics refresh with multiple native resolutions and shared scratch | M1-09, M1-21/24/27 and implementations 22/23/26/28/29 |
| 3 | `0040ECD6` | `00429D26(0,0)` | M1-36–40 |
| 4 | `0040ECE7` | `00429D26(0,1)` | M1-36–40 |
| 5 | `0040ECF8` | `00429D26(0,2)` | M1-36–40 |
| 6 | `0040ED09` | `00429D26(0,3)` | M1-36–40 |
| 7 | `0040ED1A` | `00429D26(1,0)` | M1-36–40 |
| 8 | `0040ED2B` | `00429D26(1,1)` | M1-36–40 |
| 9 | `0040ED3C` | `00429D26(1,2)` | M1-36–40 |
| 10 | `0040ED4D` | `00429D26(1,3)` | M1-36–40 |
| 11 | `0040ED5E` | `00429D26(2,0)` | M1-36–40 |
| 12 | `0040ED6F` | Refresh derived month/season/year, then `00429D26(2,1)` | M1-11, M1-36–40 |
| 13 | `0040EDC6` | `00429D26(2,2)` | M1-36–40 |
| 14 | `0040EDD7` | `00429D26(2,3)` | M1-36–40 |
| 15 | `0040EDE8` | `00429D26(3,0)` | M1-36–40 |
| 16 | `0040EDF9` | `00429D26(3,1)` | M1-36–40 |
| 17 | `0040EE0A` | `00429D26(3,2)` | M1-36–40 |
| 18 | `0040EE1B` | `00429D26(3,3)` | M1-36–40 |
| 19 | `0040EE2C` | `00449DD0`: traffic-layer decay and aggregate sum | M1-24/25 |
| 20 | `0040EE36` | `00454F2E`: water-service rebuild/source scans, nested `0045539D` propagation | M1-18–20 |
| 21 | `0040EE40` | `00458959`, then `00459429`, then `0040F3DC`: census/macro/region/demand/weather/unlock/history work | M1-04, M1-23, M1-30/35, M1-08/36/40 |
| 22 | `0040EE54` | Population milestone, scenario-result and treasury-failure guards | M1-08/36, M1-30/34, M1-11 decision/terminal contract |
| 23 | `0040F05B` | `00497662(document,null,2,0)` view notification; `0040FE18`, `0040FE2D`, `0040FE42` UI refresh wrappers | M1-41; full panels remain M2 |
| 24 | `0040F08C` | `00407FB7` palette/control invalidation; `0040FE03`, `0040FE57` UI wrappers; `004623EE` advisory and automatic-event selection | M1-05/30/35/40 compatibility; disaster execution remains M2 |

### Phase 0: budget and newspaper are mixed effects

Budget call `00463C4E(0)` at `0040EBE9` is guarded by the 32-bit latch at
`004B392C != 0`. The callee further bypasses its modal path when `004B50B0 != 0`
or the main frame is iconic. Otherwise it calls feedback RNG `0046F51F(4)`
before choosing a presentation/audio-related action and invoking the budget
dialog. The selected action's presentation is deferred, but its shared RNG
consumption cannot simply disappear from an equivalent-input original comparison.

`00463EEC` is called on **every** phase 0, after the budget call. Its January
settlement is conditional on `004B392C != 0 && month == 0`: it credits the
treasury from 16 records and clears their accrual fields, resets the latch and
calls `00440A94`. Outside that branch it still copies monthly record values,
accumulates products, derives expense/inventory lines, processes policy values,
and may consume CRT randomness/update an ordinance-related bitfield. It sets
`004B392C = 1` in December. M1-30 must recover the precise accounting units and
decision consequences; this entry is never classified as a UI-only refresh.

After accounting, `004B3FD0 != 0 && (month == 3 || month == 7)` invokes
`00467A2B` (dialog resource `0xBB`), `00470B2E`, and compiler cleanup `0040ECB7`
(which delegates to `0040E5CD`). The dialog/menu wiring identifies the newspaper
path. It is presentation plus callback effects still requiring M1-05 audit,
not an assumed pure no-op. The modal wrapper temporarily changes app speed,
tracks nesting, and restores speed on return.

Finally, phase 0 recomputes derived calendar fields and clears exactly eight
32-bit elements at the pointer in `004B3028` (32 bytes, not eight bytes). The
interleaved tile routine accumulates into this table; `00458959` later consumes
it. This reset/accumulate/finalize lifetime is a schedule dependency.

### Phases 1, 2, 3–18, 19 and 20

- Power entry `00458117` scans 128×128 XBIT, clearing mask `0x48` via `&0xB7`.
  It resets totals at `004B3650`/`004B1FB0`, scans candidate XBLD IDs `0xC6..0xCF`,
  invokes `00458250` for unvisited candidates and normalizes its aggregate to a
  bounded percentage. Source interpretation, bit roles and allocation rules stay
  in M1-14. Its helper contains CRT draws, including a weather-dependent source
  capacity branch; the root has no direct RNG call but is not RNG-free.
- Statistics entry `0045AD35` touches XPLT, XVAL, XCRM, XPLC, XFIR, XPOP and XROG,
  along with scratch rows at `004B52F8` and derived totals. It calls spreading
  helper `0045BE68`, which calls `0045BE03` at weighted neighbor offsets. Native
  resolutions and in-place/buffered order belong to M1-09 and each statistics
  recovery task. These are parts of one original phase, not freely movable
  independent "once per month" operations.
- `00429D26(x,y)` increments each coordinate by four until 128. Thus each phase
  visits the residue class `(x mod 4,y mod 4)`, not one contiguous quarter-map.
  Sixteen invocations cover all 16,384 tiles once per monthly cycle. The body
  conditionally mutates building/zone/bit state, updates counters and calls CRT
  and feedback helpers. It also has event/UI paths; M1-36 must preserve their
  guards and compatibility effects when separating the model from presentation.
  This supersedes the earlier per-tile-redraw ledger hypothesis: the routine
  is a scheduled tile-simulation scan with model mutations, not a renderer.
- `00449DD0` performs a 64×64 XTRF sweep: each byte `v` becomes
  `v - (v >> 2)`, and the updated values sum into `004B52F4`. This is confirmed
  traffic decay/aggregation, not the entire traffic producer/router.
- Water entry `00454F2E` clears XBIT masks conditionally, scans source candidate
  IDs `0xDC`/`0xFA` with power-related eligibility and calls `0045539D`. Its scan
  orientation changes with `004B202C` (0–3). It computes service aggregates and
  a capacity-related predicate. Source names, exact water flags, rotation
  effects and shortage allocation remain M1-18 rather than copied from power.

Both utility helpers use queue helpers `0040F2A6`/`0040F2CC`/`0040F32C`.
The queued coordinate ring has 512 slots; head/tail wrap with `&0x1FF`, and
enqueue advances the head when it collides with the tail. An invented
unbounded BFS or an overflow exception would change that behavior. M1-14/18
must establish when this detail affects service allocation. The repeatedly
called `0044890D` is a bare RET in this demo, not a message pump.

### Phase 21: state aggregation includes supporting mechanics

`00458959` consumes the eight-entry table, updates population-related totals
and sector aggregates, computes macro quantities with x87 arithmetic, evaluates
event/advisory conditions, processes year-based availability entries, then
updates the state at `004B400C` through a season-indexed transition table
`004C38F0`. It smooths three related byte fields through tables
`004C3A70`/`004C3A80`/`004C3A90`. Those fields feed utility/weather-like behavior.
Formal field names, units and the full weather contract remain M1-04/30/35.

`00459429` then updates regional/macro quantities, arrays at `004B20B4`,
`004B20BC`, `004B3670` and demand-related values at `004B2FF4`, using CRT and
feedback randomness plus floating-point conversions. Do not reduce this entry
to "update RCI bars" before M1-30 attributes its regional/support state.

`0040F3DC` shifts 16 histories of 12 entries and publishes derived scalar
summaries, including utility deficits and sector/population-related values.
That is persistent simulation/history state, not merely repainting a graph.
Full units and history chunk correspondence are M1-04/30/40 work.

The presence of x87 calculations and adjustment helpers is direct evidence:
M1 arithmetic verification cannot assume the entire simulation is integer-only.

### Phase 22: milestones and terminal paths

At `0040EE54`, the signed-short milestone index at `004B3C10` selects an unsigned
threshold from `004CE8D4`. The block runs if the threshold is nonzero and
**strictly less** than population `004B3674`; equality is not enough.

The block changes app presentation state via `0046F3FD`, increments the milestone
index once, queues event `(3, oldIndex)` through `0046B500`, refreshes newspaper
menu state, then:

- New index `< 4`: `004353DD(newIndex-1,1)`.
- New index `== 4`: `0040F806`.
- New index `== 5`: `004353DD(3,1)`.
- Other indices: neither of those two calls.

It then calls `0045A5E2`, refreshes the menu again and restores app presentation
state. `004353DD` changes availability flags/menu state. `0045A5E2` rebuilds
availability masks from state, not just captions. `0040F806` first requests a
decision, then conditionally consumes game-LCG randomness and changes XZON,
incremental building/sector counts and special-area state, with camera requests.
It is a normal progression-triggered state mutation with
UI, assigned to M1-08/36/38 plus the session decision contract. Its full choices
and multi-tile changes were not recovered by the structural probe. Subsequent
`special-area.md` captures complete0040F806 and implements its numeric operation
with an explicit initial answer and ordered alert/camera effects. Phase22 still
needs its surrounding milestone/terminal and session decision boundary.

`milestones.md` now implements the surrounding numerical block0040EE54..0040EEF9
against928 repeated native cases, with original table data and explicit resolved
answer. It stages notice/index/maps/RNG and ordered requests together. The
scenario/bankruptcy tail and one-time session decision continuation still gate
phase22; no partial successful phase is introduced.

If `004B3944 != 0`, a separate scenario-goal block compares scalar/accounting/
building-count thresholds at `004B551E..004B554A`. On success it calls
`0040FE6C(1)`. On failure it decrements the **16-bit** countdown at `004B551C`
(instruction `0040F028`); it calls `0040FE6C(0)` only when the decrement reaches
zero. Ghidra's overlapping-global type can suggest a wider value, so M1-04 must
use the actual operand width. Additional scenario detail belongs to M2, but the
branch and shared terminal callback remain in this schedule inventory.

Finally, independently of scenario mode, signed treasury `004B3044 < -100000`
at `0040F043` calls `0040FE6C(2)`. Exactly `-100000` does not. The callback can
clear scenario state and request an app-state change, so it is a real terminal/
decision path, not a diagnostic-only message. M1-30/34 owns normal bankruptcy
behavior; M1-11 owns one-time step/terminal publication.

`terminal.md` subsequently captures complete0040FE6C and implements its raw32
runtime changes and ordered requests against256 repeated native cases. The
surrounding goal/countdown/bankruptcy predicates are now captured jointly and
implemented in `phase22-tail.md`. Full milestone/tail composition and the session
decision/terminal boundary remain open; these components alone do not enable phase22.

### Phases 23 and 24: publication versus simulation effects

`00497662(document,null,2,0)` iterates the document's views via virtual slots and
invokes each view's update slot `+0x98`. The CSimcityView vtable at `004BCD18`
resolves that slot through thunk `00402581` to `0040AEB7`; update hint 2 takes
map redraw path `0042D4E5`. Its semantic responsibility is publication/rendering,
but this path is not RNG-free: XTXT overlay dispatch0044012B can reach
00451974 CRT draws or00442FDF feedback draws/stale-marker clearing.
`marker-sprite.md` captures and implements the former helper; traversal/visibility,
entity-marker and panel callback compatibility still gate phase23.

Wrappers `0040FE18/2D/42/03/57` call `004076FB` with selectors
`0x80/0xA0/0x98/0xF6/0x9D`, respectively. The selected helpers invalidate or
update an existing UI window/control when present. `00407FB7` delegates to
`0041D0FF` for control invalidation. These wrappers may be replaced by equivalent
M1 publication and deferred M2 panels; that does not discard the following call.

`004623EE` first computes advisory/status text and may queue events through
`0046B500`, then calls `00477406` to refresh status. Only afterward do its
`004B50D4 != 0` and `004B3020 != 0` early returns bypass automatic random-event
selection. Other guards include elapsed months, state `004B400C`, population,
map statistics and inventory. The later path consumes CRT and sometimes
feedback randomness, may choose coordinates, and writes the selected event
into `004B3020`. Disaster execution is outside M1, but disabling the entire
phase would also remove advisory state and potentially alter shared RNG history.
M1-05/30/35 must define the normal-city baseline and compatibility effects.

## Minimal field bindings for structural classification

The loader at `004273D9` compares chunk IDs through literal strings and sends
each decoded payload to the first backing row of a native row-pointer table.
The addresses below identify **row-pointer table bases**, not inline payload
arrays. This binding is enough to classify pass responsibility; a complete
schema, orientation and initialization contract remains M1-04/09.

| Chunk literal address | Chunk | Native row-pointer table |
|---|---|---|
| `004CF28C` | ALTM | `004B3A10` |
| `004CF284` | XTER | `004B2B58` |
| `004CF27C` | XBLD | `004B50F0` |
| `004CF274` | XZON | `004B2DF0` |
| `004CF26C` | XUND | `004B3DD0` |
| `004CF244` | XBIT | `004B3710` |
| `004CF23C` | XTRF | `004B3540` |
| `004CF234` | XPLT | `004B3428` |
| `004CF22C` | XVAL | `004B3CA8` |
| `004CF224` | XCRM | `004B30D8` |
| `004CF21C` | XPLC | `004B2030` |
| `004CF214` | XFIR | `004B3678` |
| `004CF20C` | XPOP | `004B3048` |
| `004CF204` | XROG | `004B3C28` |
| `004CF1FC` | XGRP | `004B5070` |

These are narrow structural findings. They do not mark M1-04 complete.

## Indexed worklist: all root targets and important nested boundaries

| Entry/family | Confirmed classification | Assigned recovery/implementation |
|---|---|---|
| `0042727E` | Guarded demo stub returns 1 | M1-11 preserves schedule classification; no missing algorithm |
| `004091CB` | Document/date/title formatting | Existing M1-02; M1-41 publication |
| `00463C4E` | Budget dialog, temporary UI state, feedback-RNG side effect | M1-05/30/34; full dialog M2 |
| `00463EEC` | Periodic accounting/history, conditional cash settlement, policy/CRT side effects | M1-30–34 |
| `00467A2B`, `00470B2E`, `0040ECB7` → `0040E5CD` | Newspaper construction, modal control and cleanup boundary | M1-05 side-effect audit; presentation M2 |
| `00458117` → `00458250` | Power rebuild and component traversal | M1-14–17 |
| `0045AD35` → `0045BE68` → `0045BE03` | Combined statistics/scratch and spreading helpers | M1-09, M1-21–29 |
| `00429D26` | Residue-class tile simulation, counters, multiple RNG/event paths | M1-36–40, traffic producer investigation M1-24 |
| `0042B083/1FD/630/8C7/F8F`, `0042C393` | Nested tile/footprint mutations reached by that tile pass | M1-08/36–39 |
| `004348FC`, `00435488`, `00435840` | Nested tile mutation/drawing-related boundaries | M1-08/36/38; transitive effects M1-05 |
| `004448E9`, `00444C3E`, `00444D8A`, `004453D9`, `004455C4`, `00448D3D`, `00448E20`, `0044A2B1` | Internal per-tile state/thing callbacks; not yet individually attributed | M1-36 inventory/classification, M1-24 traffic consumers; M2-only exclusions require evidence |
| `00449DD0` | XTRF decay and updated total | M1-24/25 |
| `00454F2E` → `0045539D` | Water rebuild, source scan and traversal | M1-18–20 |
| `0040F2A6`, `0040F2CC`, `0040F32C` | Shared 512-entry coordinate ring helpers | M1-14/18 traversal contract |
| `0044890D` | Empty demo callback | Keep no-op classification; do not invent message pumping |
| `00458959` | Population/sector aggregation plus macro, availability, advisory and weather-support writes | M1-04/23/30/35/40, M1-08/36 availability |
| `00459429` | Regional/macro/demand-related mutable state, floating-point and RNG paths | M1-04/30/35/40; names/formulas unresolved |
| `0040F3DC` | History shift and scalar summaries | M1-04/30/40 |
| `0046F3FD` | App presentation/status state wrapper | M1-05 compatibility; M2 presentation |
| `0046B500` | Priority event queue mutation plus conditional newspaper path | M1-04/05/30/35; queue effects must survive M2 UI deferral |
| `004771C6` | Newspaper/menu reconstruction from state | M1-05 compatibility; presentation M2 |
| `004353DD`, `0045A5E2` | Availability/mask updates plus menus | M1-08/30/36; menu rendering M2 |
| `0040F806` | Conditional decision and game-LCG-driven map mutation on milestone | M1-08/36/38, M1-11 decision contract |
| `0040FE6C` | Scenario/treasury terminal-state callback plus presentation | M1-11/30/34; scenario-specific decisions M2 |
| `00497662` → virtual `0040AEB7` → `0042D4E5` | View publication and map redraw | M1-41; callback/RNG audit M1-05 |
| `0040FE18`, `0040FE2D`, `0040FE42`, `0040FE03`, `0040FE57` → `004076FB` | Selected auxiliary-window refresh | M1-41 equivalent publication; full panels M2 |
| `00407FB7` → `0041D0FF` | Palette/control invalidation | M1-41; original tool window M2 |
| `004623EE` | Advisory/status state followed by guarded random-event selection | M1-05/30/35/40; selected disaster execution M2 |
| `00479D15`, `0046F4DD`, `0046F51F/582/668` | CRT, game LCG and shared feedback stream helpers | Existing M1-01; exact call order M1-05 and owning pass research |

Framework allocation, CString, modal/painting and x87 runtime-adjustment helpers
are visible in exported call lists. They are not additional simulation passes.
This worklist assigns unresolved game internals rather than guessing their
algorithms. It does not certify transitive UI callbacks as effect-free.

## Verification and reproduction

Existing Ghidra 12.1.2 project and JDK 21, repository-root PowerShell:

```powershell
$env:JAVA_HOME = 'C:\Program Files\Java\jdk-21.0.12'
& D:\ghidra\support\analyzeHeadless.bat D:\github\simcity2k\work\ghidra\win32 SimcityWin32 -process simdemo.exe -readOnly -noanalysis -scriptPath D:\github\simcity2k\ghidra_scripts -postScript SurveyWin32Schedule.java D:\github\simcity2k\work\m1\dispatch
python tools/probe_win32_dispatch.py --exe work/win95/simdemo.exe --out work/m1/dispatch/control-flow.json
```

The probe checks the nonzero loaded-phase cycle, tile-pass arguments, 32-byte
counter clear with an untouched sentinel, positive/nondividing/zero/negative
periodic interval, budget latch, April/August newspaper inclusion, March/disabled
exclusion, strict treasury threshold, goal success/countdown, and milestone
equality/first/fourth/fifth branches. Callee-pop adjustments only reproduce
argument-stack cleanup; no callee results or state transitions are asserted.
It asserts month, season and elapsed-year values against fixed calendar cases,
including February and January transitions. An eligible annual interval must
still reject a February boundary and a January tick outside phase 0.

The phase-0 calendar refresh after callbacks is real, but callbacks that modify
state are stubbed in this probe. Thus it does not establish calendar stability
across an actual modal dialog or the cash/RNG effects of a real budget year.

### Required M1-05 original-runtime/pass captures

1. Post-load state, including optional-layer presence and the field schema.
2. Original nonzero-phase full cycle, phase 12 refresh and all phase-boundary
   input/output snapshots, with actual passes enabled.
3. December latch → January budget/settlement, including automatic budget,
   iconic-window, explicit decisions and exact feedback/CRT states.
4. Newspaper-triggered versus suppressed paths and event-queue state, preserving
   RNG consequences independently of future UI/audio rendering.
5. Milestone choices and map effects, scenario countdown/result and ordinary
   treasury terminal paths; separate caller guards from callback effects.
6. Advisory update with automatic events disabled versus enabled; recover the
   branch policy before comparing integrated random-state histories.
7. View notifications and auxiliary refresh callbacks, including transitive
   effects of actual paint/update paths when views are present or absent.

No full simulation or runtime parity claim follows from the structural checks.

## Review and verification record

The independent reviewer ran on the same model tier as the author and identified
missing explicit calendar assertions and annual-guard negative controls. The
probe now checks fixed month/season/year values, eligible-year February rejection
and eligible-year January non-phase-0 rejection. All 25 phases and 20 guard cases
passed twice. The two JSON reports were byte-identical, SHA-256
`b70819efbd65f6520ca98d10b182c576ed993ae8dd92efae1b044c022e0195b8`.
A nonmatching input file was rejected before any output was created.

Ghidra survey completed with 46/46 entries decompiled and no transient
definitions. All 9,233 exported instructions (32,488 bytes) matched bytes read
directly from the original PE, independently of Ghidra project hash metadata.
Root call-site coverage is 48/48, with 30/30 distinct targets
assigned an owner or an explicit framework/demo-stub classification. Application
simulation code was not changed by this research task.

## Executable reconstruction coverage follow-up

The initial SimulationSchedule supports actual power phase1 and water phase20
through the shared SimulationSession candidate/publication path. All other
phases currently report unsupported work, including native root/case and attempted
tick, and terminally fail without publishing semantic changes or completed time.
The original structural inventory above remains required work, not a list of
implemented passes. No successful full month or blocked-decision continuation
is claimed. See `session.md`; M1-10/11/17/20 integration gates remain open.

Complete0045AD35 statistics is now executable at phase2 between power1 and
the first residue scan3. All seven statistic maps, flags, three totals, centre
and scratch publish through the same candidate. See statistics.md for complete
native references. Other unsupported phases still fail explicitly; structural
schedule completion and decision gates remain open.

Phase19 traffic decay is executable with exact source semantics and new scalar
sum; session checks19→20 and terminal rejection at21. Census integer outputs
and complete history0040F3DC are implemented as separate kernels, not a success
substitute for the missing phase21 demand/macro/weather work. The first callback
0041E9FA can consume CRT draws and must be modeled before enabling phase21.

Subsequent recovery now composes complete00458959, including that opening
callback, against137 direct native outputs; see `monthly-callback.md`.
Complete00459429 and0040F3DC are separate recovered kernels. The schedule still
requires their joint phase21 boundary, live environment and staged publication
before returning success for that phase.

`phase21.md` subsequently captures the actual three dispatcher CALLs with48
joint input profiles and four stack fills each. The transactional `UpdatePhase21`
matches all complete outputs and added input-owner fingerprints. Schedule/session
wiring remains the next gate; this boundary alone does not change the currently
supported phase set.

Session integration now invokes complete phase21 when a `SimulationEnvironment`
is supplied. Clock inputs come from the one incremented live clock; committed
unlock effects return in `AdvanceResult`, and XBLD-only changes report
`cityChanged`. The no-environment path fails explicitly at21. Current supported
phases are1/2/19/20/21; all remaining phases still reject. See `session.md`.

`phase22.md` now captures and implements the complete numeric0040EE54..0040F059
composition against256 repeated joint native cases. Reservation mutations feed
the same-call scenario predicates, including ordered double ending callbacks.
One-time session decision suspension/continuation and terminal publication still
gate scheduler phase22; the numeric API requires an explicitly resolved answer.

Phase22 now dispatches through the shared session with explicit initial runtime
and notice inputs. `session.md` records suspended candidate ownership, queued
choice/resume under live pacing, complete goal/ending tail and one-time committed
requests. A valid ending commits then stops; a calculation failure rolls back
and latches. Stateless overloads still require the session owner for22. Phases
0,3..18,23,24 remain unsupported; no whole-scheduler or multi-year claim is made.

`entity-sprite.md` now captures and implements00442FDF with every reached
numeric sprite helper against1332 repeated native cases. It preserves stale
XTXT clearing, train exemptions, feedback/CRT draws, raw shadow state and ordered
requests. Original graphics-table sourcing, view traversal/visibility and
publication integration still gate23; no scheduler phase is newly enabled.

`entity-sprite-tables.md` now supplies hash-verified original entity rule inputs
and compares all333 profiles against a second native corpus using original
rules. Sprite dimensions remain explicit synthetic data in that capture. Actual
metric sourcing and scheduled view traversal/publication still gate23.

`sprite-metrics.md` now builds the original1500-slot metadata table from decoded
banks in startup order, retaining1448 known entries and52 unknown slots. Native
metadata import and endian/copy helpers match32 repeated captures, including
32767 records. Original dimensions and rules are available; view traversal,
remaining callbacks and scheduled publication still gate23.

`viewport-walk.md` records the surface outer traversal boundary:108 repeated
native cases across all three zooms match fill variants, including strict
horizontal clipping and signed-word screen arguments. Tile callbacks have
additional early returns before marker dispatch; this oracle does not yet
establish visibility/RNG parity or enable23.

`surface-tile-prefix.md` now implements that walk and the ordered edge-wall/top
culling prefix. The latter matches384 repeated native cases and333 instructions,
including partial wall output before culling. Reached terrain drawing, remaining
view paths/callbacks and scheduled publication still gate23.

`surface-sprites.md` now composes surface visibility and numeric XTXT dispatch
through the entity/special helpers, with one staged commit for all owners.
A continuous native walk/tile/dispatcher capture matches48 repeated cases,
1495 instructions, FNV8BAF77A1. Surface mode with disabled labels is explicit;
other view paths, label auditing, panel callbacks and publication still gate23.

`view-selection.md` now recovers resource/init gating and original redraw-path
priority, including minimized statistics fallback and word-sized selectors.
Its2048 repeated structural cases match120 instructions, FNV977609C5; every
callee is explicitly stubbed. The statistics draw graph has no city/XTXT/RNG
side effect under valid rendering state. Underground composition, labels,
surrounding callbacks and scheduled publication still gate23.

`underground-sprites.md` now supplies the underground numeric composition and
different visibility gates, with raw underground state and shared staged owners.
All39 input/traversal/state fingerprints match156 repeated native cases,
679 instructions, FNV58B2B9D1; surface reference output is unchanged. Labels,
surrounding callbacks and scheduled publication still gate23. Neighbor-label
formatting mutates normalized runtime record250 and needs explicit handling.

`map-label.md` now recovers that normalized record250 mutation and ordinary
label text preparation. All196 input/output fingerprints match784 serialized
native cases with exact repeats,192 instructions,FNV1D32EF49. Interior neighbor
markers expose an uninitialized native segment and are explicitly rejected.
Label input sourcing/composition, surrounding callbacks and publication remain
before23 can be enabled.

`labelled-view.md` now integrates normalized labels into surface/underground
transactions and preserves interleaved text/primitive request snapshots. All24
input/output profiles match96 serialized native cases with exact repeats,
1881 instructions,FNVBEC838B5. Late failures roll back all owners; disabled-view
baselines remain unchanged. Runtime name sourcing, enclosing callbacks and
session publication still gate23.
