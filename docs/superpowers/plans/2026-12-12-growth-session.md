# Growth scan Session integration

Driver: dev-test-driven, inline under the approved complete-M1 objective.
Task list target: this document. Doubt: yes for each task.
Contract: complete-growth-scan plan, native dispatcher offsets and existing Session
transaction/callback lifecycle. This plan expands the existing Session gate; it
does not waive remaining mixed-family evidence or live/multi-year acceptance.

1. [x] Own explicit growth runtime at Session load. Add optional GrowthInputs
   containing EntityCreationRuntime and the shared DirtyRedrawRuntime seed.
   Never infer frame counters from XTHG or reset them on tick publication. There
   remains one committed redraw owner shared with phases0/23. When multiple
   seeds describe that owner, reject disagreement atomically: full redraw fields
   for phase0/growth, dirty rectangle and shadow for phase23's subset. Keep metrics
   in existing phase23 storage, required lazily when reached geometry needs them.
   First failing integration test: GrowthRuntimeOwnership in SimulationSession,
   checking every vehicle field and redraw field, seed conflicts, failed-load
   preservation, input-copy isolation and Reset. Verify focused Session Debug/
   Release; asset-free load still fails at its existing original-table gate.
   Files: SimulationSession.h/.cpp and test_simulation_session.cpp.

2. [x] Add complete growth tick continuation and distinct typed callback API.
   Capture explicit registered pass receiver and original four-WORD masks once;
   map phases3..18 to ((phase-3)/4,(phase-3)%4). Pull scratch only at reached
   searches, use original providers with lazy child resources, fresh notice/tile/
   receiver snapshots at actual boundaries. Complete private scan publishes once
   through Session, preserving phase12 calendar ordering. Separate growth and
   phase0/phase22 pending queries, callback kinds and mutable borrows; common
   monotonically increasing callback IDs cannot alias reset/reload identities.
   First failing integration tests: all16 offsets, atomic late resource failure,
   no-op removal after Center, ordered special effects before scan advance.
   Pumping is permitted only at actual Center/Present/Wait/Frontend boundaries;
   computed Entry/Tail/Nested/TileEffects candidates are read-only.

3. [x] Connect the existing exclusive callback driver to growth host requests.
   Preserve its reentrancy, lifetime, failure and cleanup semantics; do not add a
   second independently reentrant dispatcher for the same Session. Bitmap key is
   (operationId,maintenanceInvocation,removalCallId). Preserve captured nested and
   return receivers and retire child keys before tail repair. First failing driver
   tests: growth Handle/claim/resolve, decline/throw, reset/reload during host calls,
   stale IDs, driver destruction, cleanup reentry and phase0/growth exclusivity.
   A headless host explicitly consumes ordered intents; no automatic acknowledgement.

   Recoverable child-return failures need a distinct non-pumping repair/retry
   path on the still-private parent after child pop. Keep Tail read-only; preserve
   retired child key, parent id/receiver/RNG and never replay child work. Test
   missing-XUND repair separately from a terminal numeric failure.
   Own reached scratch sequences inside PendingStep from pass entry, or allocate
   an attempt identity before first search with success/failure/reset cleanup.
   A callback-free pass can consume scratch and fail; it must retire that cursor.

4. [x] Prove remaining mixed callback/vehicle trajectories through Session.
   Scheduled starts and post-Load state require new native captures or proved
   canonical prefix/suffix and initialized-state equivalence. Existing direct
   starts such as (17,25) cannot retain their visit digests through Session.
   Synthetic-table owner captures do not prove original-provider Session parity.
   Add original-table, canonical-offset fixtures compatible with actual Load.
   Include both ED train and F8 ferry paths with distinct saved/frame counts and
   repeated admission sensitive to retained frame counts.
   Reuse native complete-pass evidence including nested retry/two roots, metadata,
   port/military, cached RCI/live aircraft and positive cached F7. Add missing
   Frontend and reached transport scratch cases as needed; do not infer coverage
   from callback enums. Compare final full owners and ordered selected requests.
   First failing tests: callback edits alter later tile outcomes and attempt-scoped
   input cursor retires on rejection; last-tile resource failure cannot publish.

5. [x] Verify complete-month Session trajectories with headless callback consumers.
   Cover phase0 through24, pause/resume, month/year boundaries and all16 growth
   offsets; preserve existing phase22 decision tests. Assert ordered phase/tick
   identities and eight counters cleared by phase0, accumulated by growth and
   consumed by phase21. Distinguish in-flight callback completion while paused
   from the existing paused-decision continuation policy. Run required full Debug and
   Release suites sequentially, focused asset-free checks and native references.
   Review, document coverage and commit each verified increment. Then continue
   frame movement, actual live adapters and multi-year/live M1 acceptance.

Risks: transport root byte remains an explicit environment input, not a fabricated
initialization. Physical graphics cannot roll back after a callback; candidate
numeric publication and operation-scoped cleanup must still be atomic. Passing
an isolated complete scan does not prove a month or the full M1 exit condition.

Task 1 validation: full 109-test Debug suite passed in 259.41s, then full 109-test
Release suite passed in 53.93s. The asset-free Session test passed and specifically
asserts the original-table-assets error. Matrix coverage includes growth alone,
growth+phase0, growth+phase23 and all three; all 19 full-redraw seed fields and all
nine vehicle fields have distinct sentinels. A phase23 tick without phase0 changes
the canonical dirty rectangle and preserves all other seeded runtime fields.
Fresh implementation review found no production defect; its asset-gate assertion
finding was fixed. At that Task 1 checkpoint growth phases remained gated; Task 2 is completed below.

Task 2 completed with typed growth continuations and direct headless consumers.
All 16 offsets, ordinary/Frontend/ordered-port effects, attempt-owned scratch,
last-tile failure, stale IDs, pause continuation and repeated constrained nested
repair pass. Original providers are used; no default scratch byte is available.
Final full 109-test Debug/Release suites pass in 259.37s/52.93s; separate asset-free
Session/phase0-driver checks pass 2/2. Review findings and the failing retry/type
regressions are documented in [evidence](../../../reports/m1/growth-session-continuation.md).
Task 3 exclusive driver dispatch/cleanup remains open. Task 4 scheduled native
comparisons and Task 5 full-month/cross-phase acceptance remain open; these direct
headless tests do not complete live or multi-year M1 acceptance.

Task 3 completed: the existing exclusive driver handles both callback families,
with explicit legacy-host decline and shared ID/claim/cancel/cleanup guards.
Headless nested/second-root keys, ordered removal payloads, repeated parent repair,
numeric-failure cleanup, handler exceptions, reset/reload, environment/cleanup
replacement and teardown reentrancy are verified. Full 109-test Debug/Release
suites pass in 265.41s/54.35s; focused asset-free checks pass 2/2.
See [evidence](../../../reports/m1/growth-callback-driver.md). Task 4 scheduled
native/provider/vehicle witnesses and Task 5 complete-month acceptance remain open,
as do physical Win32 growth callbacks, frame movement and multi-year/live M1.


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


Task4 completed: the scheduled nested/two-root native reference matches both
uninterrupted and twice-repaired Session owners and64 ordered sprite requests.
Original reached providers, actual Load entry, distinct receivers, binding keys,
private publication and final calendar/retirement checks pass. The completion
[audit](../../../reports/m1/growth-scheduled-nested.md) maps every Task4 witness
to its current evidence. Focused Debug/Release/asset-free checks and fresh review
pass; representative default chain profiles retain their old four-fill hashes.
Task5 complete-month/cross-phase proof is next. Movement, actual Win32 callbacks
and multiyear/live M1 acceptance remain open.


Task5 completed: actual Session executes two complete25-phase months across
December/January. Distinct counter vectors cover all16 offsets, all8 counters
reset/accumulate/finalize, phase21's abandoned ratio is nonzero and checked,
step/call/calendar ordering is independent, and in-flight pause behavior is
verified alongside the preserved phase22 decision tests. Full109-test Debug
and Release suites pass sequentially (256.79s/54.73s); focused asset-free checks
pass2/2. Fresh review reports no remaining material findings. See
[evidence](../../../reports/m1/growth-session-month.md). All five tasks in this
Session integration plan are complete. The milestone-wide runner, live document
migration/publication, remaining frame work and multi-year/live acceptance
remain open; this does not complete M1.
