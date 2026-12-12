# Shared phase0 and growth callback driver

The existing exclusive Phase0CallbackDriver now dispatches both typed Session
callback families. Its historical name remains for source compatibility. Pending
operation lookup, constructor handoff rejection, destructor cancellation and
cleanup use the current phase0 or growth identity. Growth requests invoke
HandleGrowth; legacy hosts explicitly decline that method rather than silently
acknowledging or routing growth through Handle(PendingPhase0Call).

Claim, host dispatch, current-ID validation, resolution/failure and synchronization
share one guarded path. Reentrant Advance/Dispatch calls remain blocked. Reset or
successful reload during a host call cancels the stale request without resolving
a replacement. Cleanup may replace the root; stale success/failure results are
withheld. Destructor cleanup also blocks a newly loaded root from advancing until
the old driver detaches. Physical operation resources release exactly once.

New driver tests exercise:

- Growth success, explicit typed routing, duplicate/manual-continuation handoff
  rejection, claimed-request reentrancy and cleanup reentrancy.
- Handler decline, standard/unknown exceptions after acquisition, numeric and
  frame-runtime rollback, speed-command persistence and one cleanup.
- Reset during handling, failed reload preserving the claim, successful replacement
  of growth with a phase0 continuation, and rejection of stale candidate borrows.
- Root replacement during environment capture or cleanup, stale-result suppression,
  destruction with an acquired bitmap and teardown-time stepping guards.
- A legacy host receiving Center and failing explicitly with zero phase0 dispatches.
- Nested bridge/ordinary work followed by a second root. Acquisition keys are
  (operation,1,1), (operation,1,2), (operation,2,1); retirement keys are child,
  parent, second root. Two XUND repair attempts retain the parent and never replay
  the child. A numeric receiver failure after child retirement releases the still-
  acquired parent exactly once and rolls back committed state/time.

The headless bridge/ordinary fixture validates payload presence, active bitmap
key, frame boundaries and ordered sprite indexes, then records ordered requests
using ChainTrace. It consumes Tail before retiring that binding. Four ordinary
frames each contain 16 sprites; the combined fixture records five Present and
five Wait intents. Unsupported test-host routes decline explicitly. This is
ordered intent/lifecycle evidence, not painted-pixel or live timer parity.

The new override first failed to compile against the absent API. Focused tests
then passed, followed by fresh adversarial review. Review identified legacy-host,
ordered-payload and outstanding-parent cleanup test gaps; all were added, and the
final review reported no remaining material findings.

Final full builds succeed. All 109 CTests pass sequentially: Debug 265.41s and
Release 54.35s. Separate asset-free Session/driver checks pass 2/2. An initial full
Debug build returned nonzero with truncated diagnostics; an unchanged-source
full diagnostic retry succeeded before the full Debug tests were run. No engine
algorithm or original lookup-table data changed in this increment.

Task 3 of the [Session plan](../../docs/superpowers/plans/2026-12-12-growth-session.md)
is complete. Remaining work includes original-provider scheduled native captures,
train/ferry integration witnesses, complete-month/cross-phase tests, Win32 growth
host execution, frame movement and multi-year/live M1 acceptance. The default
legacy host method does not implement that live growth UI.
