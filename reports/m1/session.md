# Shared simulation session foundation (M1-10/11 in progress)

`SimulationSession` now owns the semantic city snapshot, typed metadata, scratch
and all three random streams. One separate private `SimulationClock` owns live
pacing. Phase candidates copy semantic state only, never a clock. The MFC
document has not yet migrated to this owner; that remains M1-13.

## Loading and views

Load requires `SimulationInputs`: explicit random state and the complete signed16
scratch seed. There is no scratch default or time-derived RNG initialization.
The input object and supplied city are copied, leaving caller data unchanged.
The seed is a declared reconstruction input, not a claim about native heap residue.

The loader validates calendar/version/speed, requires currently verified original
table providers, and rejects absent XTRF/XPLT/XVAL/XCRM/XPLC/XFIR/XPOP/XROG/XMIC/
XTHG whose native absence initialization remains unresolved. Known-zero XUND/
XTXT absence and explicit XGRP/XLAB defaults retain their established contracts.
Presence remains represented by the city optionals; this slice does not invent
runtime contents for uninitialized missing layers.

A private candidate receives typed Load, complete004292BA utility initialization,
then recount0042969C. Graph, label and availability conversions already performed
by typed Load read no mutated utility input and produce the same results; they
are not run twice. Only after successful initialization does reload replace the
semantic snapshot and initialize live pacing from MISC1019. Failed reload leaves
the previous snapshot, RNG, live speed/heartbeat work and terminal status intact.

`City`, `State` and `Scratch` return const references requiring a loaded session.
They remain valid until successful load/phase publication or Reset. A failed
attempt does not replace the committed snapshot. `Calendar` is a value snapshot
of completed time; `CurrentSpeed` reports the current live pacing state.
`Ready` means loaded/renderable, including after a terminal calculation failure;
it does not mean every scheduled phase is implemented.

Live clock ownership has moved out of copied SimulationState. Its loader still
validates the original calendar fields, but retains no pacing clock. The second
native MISC1019 assignment, remembered speed004B6D76, now has a separate typed
field. It does not follow every later user speed command. Existing clock tests
continue to cover the pure clock; failed-reload pending-work tests moved to the
session that now owns that work.

## Current executable phase coverage

| Resulting phase | Actual work | State publication |
|---|---|---|
|1|00458117, recovered power rebuild|XBIT, power totals, CRT state|
|2|0045AD35, complete statistics refresh|XBIT, seven statistics fields, totals, centre, scratch|
|19|00449DD0, complete traffic decay|XTRF and traffic total|
|20|00454F2E, recovered water rebuild|XBIT, water totals, capacity predicate|
|All others|Explicit unsupported-phase failure|No semantic or completed-time publication|

TryAdvance distinguishes not loaded, not due, paused, clock limit, advanced and
terminal failure. It consumes the real clock once, stages semantic changes, and
publishes only on success. Result fields identify attempted tick, phase and
native root/case address. Unsupported work is never a successful no-op tick.
Failure restores only elapsed steps using a session-private clock operation;
speed/heartbeat fields are never copied back. The candidate is discarded, RNG
and committed semantic state remain unchanged, and repeated idle attempts return
the stored terminal failure. Explicit successful reload is required to recover.

These partial phase checks do not complete M1-10/11 or demonstrate a successful
month. Required decisions/continuations, blocked candidates and pause/resume
through those decisions remain unimplemented and explicitly open in the plan.
No arbitrary callback or test-only state mutation seam substitutes for a pass.

## Verification

The first session test build failed because the API did not exist. Focused tests
now cover transactional load, explicit input ownership, initial loaded counts
before recount, independent cities and CRT draws, pause/coalescing, successful
power/water ticks, unsupported phases3/11, terminal failure and successful reload,
missing-layer rejection, invalid solar initialization, and INT_MAX clock limit.
The actual DEMOCITY.SC2 loads with explicit seeds/scratch at step9610, phase10,
January1982, retaining treasury967006 and initialized original-backed metadata.
This verifies reconstruction load consistency, not full native demo-load parity.

An asset-free build confirms missing tables reject session loading rather than
enabling stale generated headers. Independent plan and implementation reviews
found no actionable defect within this foundation. Full milestone acceptance,
MFC ownership migration and multi-year evolution remain outstanding.

All22 Debug and Release CTests pass, including existing rendering and five MFC
launch/lifecycle checks. The asset-free SimulationSession check passes by
requiring explicit table-unavailable rejection. No copyrighted inputs or native
memory captures are tracked.

Phase2 statistics is now connected and native-equivalent across37 single-pass
cases, including a raw demo-map refresh, plus two consecutive-refresh cases.
Session integration verifies one phase2 publication, changed-map reporting and
unchanged RNG; phase3 remains terminally unsupported. Full months/decisions and
MFC ownership migration remain open.

Complete traffic decay now runs at phase19, with XTRF included in cityChanged.
The session test checks actual19→20 advancement and rejects phase21 before any
partial census/history kernel is published. Census totals and graph history
have native-equivalent standalone implementations; the remaining phase21 roots
and compatibility draws still gate scheduling. See census-history.md.

## Phase21 session integration

The complete three-call phase21 numerical boundary is now routed through the
session candidate/publication path; see `phase21.md` for independent native
evidence. Supported phases are1,2,19,20 and21. The other phases still fail
explicitly, so this is not a successful full month or full M1-10/11 acceptance.

`TryAdvance(const SimulationEnvironment&)` supplies the per-attempt playback
DWORD and notice resource/suppression inputs. The session derives live speed,
base year, elapsed-year low16, month and season from its single clock after the
step increment. It does not reload remembered speed or accept a second clock.
The existing no-argument path remains usable for earlier phases and reports a
terminal missing-runtime-environment error when it reaches21. As with other
terminal failures, recovery requires successful reload.

`AdvanceResult::unlockEffects` belongs only to that successful committed step.
Idle/paused/failed/repeated-terminal attempts return no stale or candidate
effects. Consumers must mark toolbar5 before the requested menu refreshes.
No GUI object or callback is stored in engine state. XBLD joins city-change
detection, enabling redraw notification for terrain evolution even when no
other city plane changes. The immutable views keep their established lifetime.

Integration tests exercise a real phase21 step with XBLD-only map changes and
an index12 unlock that requests toolbar5 then two menu refreshes; subsequent idle
attempts emit no effect. Playback state changes the stream position. A seed
that distinguishes live speed3/5 verifies that remembered MISC1019 is not used.
January/July at elapsed-year35 verify base+elapsed exactly once and the correct
short/medium/long graph windows. A zero history divisor after earlier mutations
retains city/snapshot identity, RNG and time, emits no effects and preserves a
later live speed change through repeated terminal attempts.

The load path now performs complete numeric availability refresh after
initialization/recount, with an optional explicit effect-output overload. The
metadata decoder remains prefix-only. `open-availability.md` records33 direct
native open-call references and the load regression. MFC session ownership,
render publication and frontend effect consumption remain later integration work.

All39 Debug and Release CTests pass after phase21 integration, including the
new session paths and native boundary comparisons. Asset-free SimulationSession
rejection passes. Fresh-context review on the same tier found no correctness
or ownership issue in this increment.

## Phase22 decisions and committed terminal outcomes

The session now owns optional explicit `SimulationInputs::phase22` initial
runtime: scenario countdown/goals and the five raw terminal/application fields.
A successful load copies these values; it does not invent normal/scenario or
application-state policy. `Phase22State()` exposes the committed optional owner.
Phase22 requires both that initial runtime and an explicit notice environment.
Missing inputs fail the attempted tick transactionally and latch until reload.
Scenario-file decoding and live application-state initialization remain outside
this input contract. The stateless schedule overloads reject22 rather than
choosing a reward answer; the session owns its resumable dispatch.

At phase22 the live clock increments once, then a private snapshot executes
BeginMilestoneProgression. On NeedsDecision the candidate and its noncopyable
continuation stay at stable addresses. The public calendar/city/state/RNG remain
at the last completed tick. PendingChoice and the result identify a typed
SpecialAreaOffer with a monotonically increasing ID and attempted tick. IDs
survive reset/reload as a generation counter, so a canceled choice cannot answer
a later one. Repeated unresolved attempts only report NeedsDecision and return
no staged presentation effects.

ResolveDecision queues a matching raw answer once, including zero. TryAdvance
resumes without TryStep or another notice insertion. If live speed is Pause,
the answer stays queued and the result is Paused until running speed is selected.
All incoming heartbeats/speed commands continue to reach the one live clock;
completion never restores a copied pacing object. The staged runtime then runs
the full goal/bankruptcy tail before all semantic owners and time publish
together. XZON joins map-change detection for reserved reward sites.

AdvanceResult.completed distinguishes a completed tick from an idle, suspended,
failed or later stopped attempt. A valid ending commits its final state and
returns Stopped with completed=true, stopCode and the ordered milestone/terminal
requests. Later attempts return Stopped with completed=false and the retained
stopCode, with no effects or time increment. Scenario success alone remains
Advanced. Both0 then2 and1 then2 ending invocations remain in original order.
Calculation failure instead discards the candidate, restores only provisional
time, emits no effects and latches Failed. Live speed and coalesced work are not
rolled back. Failed reload preserves a pending choice or terminal state;
successful reload/reset cancels them. Repeated or stale answers are rejected.

Integration coverage includes an accepted raw-zero offer whose completed city,
counts, notices, all RNG streams and ordered requests match the independently
native-verified resolved component. Multiple blocked heartbeats, speed changes,
a queued answer while paused and continuation at a speed different from entry
preserve one future coalesced tick. Decline without intervening heartbeats
produces no invented next step. A missing-XUND continuation fails after the
staged index/notice without publishing them. Reload cancellation and stale IDs,
a resumed reservation followed by failure0/bankruptcy2, direct double endings,
scenario success, and missing runtime/environment are exercised. No original
numeric formula or RNG stream was changed by this session integration.

Phase22 is now supported through the shared session with explicit inputs.
Finance phases0/24, growth scans3..18 and phase23 remain unsupported; no complete
multi-year runner, MFC ownership or live dialog/effect adapter is claimed here.

All46 Debug and Release CTests pass after phase22 session integration. Focused
asset-free SimulationSession, MilestoneContinuation and Phase22 checks pass.
Fresh-context review on the same tier requested coverage of a resumed offer
with a live terminal tail and clarification of provisional step diagnostics.
Both were addressed; reconciliation found no remaining issue.
