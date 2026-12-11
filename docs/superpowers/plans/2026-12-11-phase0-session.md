# Phase0 session continuation

Parent:2026-12-11-phase0-dispatcher.md step6. Driver:dev-test-driven.

1. Give Snapshot one canonical DirtyRedrawRuntime. Internal phase23 stores metrics
   and uses a temporary dirty/shadow view of that owner; public phase23 seed stays
   compatible. Phase0 supplies annual and initial redraw inputs. Reject conflicting
   dirty/shadow seeds on Load. Red integration test: phase23→January removal→later
   phase23 shares those globals. Include XMIC/XTHG and touched city layers in
   cityChanged; red January XMIC-only publication test. Doubt:yes.
2. Add phase0 pending callback records with never-reset monotonic identity and
   explicit kind/payload. The session drives only numeric segments, actual owned
   child operations and real resource helpers. Stop at exact UI/wait boundaries;
   unresolved/repeated TryAdvance returns the same request without replay. Red
   tests cover actual January, repeated waits and one-time final effects.
   Doubt:yes.
3. Callback context exposes current candidate owner references by validated id,
   with no child Commit or stepping capability. Resolve only matching callbacks
   once. Resume source cursor and numeric work on next TryAdvance even if live
   speed became Pause; pause gates new ticks only. Reset/reload invalidates old
   identities. Preserve live heartbeat state and rollback completed time on late
   failure. Red pause, stale-id, failure and fresh environment tests. Doubt:yes.
4. Current minimized/view/removal snapshots are explicit per attempt; select
   annual view after title and use captured receiver for removal. Fresh notices
   flow through every segment. Frame effects are transient pending payloads for
   actual rendering/wait consumption, not final publication/replay. Only completed
   phase0 aggregates publish with the tick. No default successful callbacks.
   Native case/finance fixtures remain exact. Doubt:yes.
5. Fresh-context design/implementation review; focused, headless/asset-free and
   full Debug/Release checks; evidence update and owned-file commit. Then continue
   growth3..18 and full-M1 deterministic/live exit tests.

Design-review requirements for steps2..4:

- Publish callback-edited nonnegative signed steps back to the clock at success;
  reject negative edits without root publication and restore the prior completed
  time. Preserve entered phase0 attribution while result.step/calendar report
  completed time. Exercise entry75→newspaper edit300→next301 and later rollback.
- Removal acquisition/entity entry and final footprint/redraw intents need exact
  one-time consumption before the corresponding child is destroyed, as do all
  four frame waits. Graphics-only consumption adds no message-dispatch boundary.
- Host handlers claim callbacks by id before message pumping, preventing reentrant
  dispatch of an unresolved request. Nested poll retains the same identity;
  duplicate resolve/failure is rejected. A matching callback failure rolls back
  candidate edits. Successful reload/reset invalidates identities and cleans up
  host newspaper state; failed reload preserves the request. Retain existing
  phase22 pause-after-answer semantics separately.
- Choose concrete headless/live adapter entry points and compare a callback that
  changes model/RNG against the continuous native trace through the session.
  Kernel fixtures plus empty callback acknowledgements do not prove adapters.

Concrete application handoff: CSimcityDoc::AdvanceSimulation currently advances
only its private clock; it must become the Session/continuation driver, with one
live clock owner rather than retaining both clocks. Cursor/status/title and
registered-view handling belong to the document/app/view adapter.
CSimcityApp::WaitForRemovalAnimation is the existing real WM_TIMER-filtered wait
entry point, with busy OnIdle suppression. Claim the request before entering it.
The headless driver must use the same callback protocol with explicit supplied
effects and a native-comparison callback fixture; unsupported newspaper/article
numeric work must remain explicit rather than becoming an empty success policy.

Current increment: canonical render storage and initialization conflicts are
implemented and tested. Callback execution and phase0 enablement remain open;
the cross-phase January and XMIC-only publication tests are not yet satisfied.

Protocol increment completed: configured Session phase0 now auto-drives actual
numeric children and yields monotonic claimed callback identities. Entry/four
waits/tail, validated candidate access, failures/reload/reset, captured receiver,
fresh environment, edited-time publication, pause/pacing preservation and XMIC/
XUND change detection are covered by integration tests. A real phase23→phase24→
January removal→edited322→later phase23 sequence covers shared render state.
See reports/m1/phase0-session.md for scope and82-test verification. Concrete
headless/live handlers, host cleanup on cancellation and native session-trace
acceptance remain open; do not equate this protocol with finished adapters.
