# Removal call stack and caller migration

Driver:dev-test-driven, inline under approved M1. Doubt:yes.

Annual XMIC calls general0044A2B1 using current owners after callbacks. Those
callbacks may replace the nominal plant root, so migration cannot assume only
plant frames or silently skip ordinary frontend/bridge child boundaries.

1. [x] Own a private vector of RemovalOperation frames in AnnualMicro::Impl,
   with a real annual/finance/session consumer in the same buildable increment.
   No public general stack abstraction is required. Root Begin owns
   private city/state/streams/dirty. Forward selected typed effects and leaf
   callback boundaries unchanged. Active call has a monotonic stack-local ID
   (root1, never reused), depth and const-only operation view via PendingPlant. Mutable game
   access delegates to the active operation's callback gates. Do not expose
   child/root Commit capabilities through PendingPlant. Host bitmap bindings belong
   to call IDs scoped by this stack, not depth. Red compile test first.
   StartNested requires active NestedRemoval, matching nonzero captured view,
   current receiver zoom/main identity and actual animated child Begin at the
   captured coordinates. No child executes automatically. Failed Begin/push
   preserves parent and next ID. FinishNested requires a completed child,
   commits it into the suspended parent, pops exactly once and resumes the
   terrain tail with fresh State/environment/rules. A failed tail leaves the
   parent's ChildReturnPending and permits only retrying that tail, with no
   pending request/child replay. Root Commit requires depth1 and Complete.
   Verify representative native recursive chain packets through actual stack,
   multiple sequential child IDs, per-call entry order, wrong stages, mismatched
   receiver, no early root commit, failed return repair, callback edits, private
   roots and single publication. Fresh code/reference review, asset-free and
   full Debug/Release checks; evidence and commit together with tasks2/3.
2. [x] Replace annual's plant-only child with this private stack. Forward all
   current boundaries, draws and required terrain resources. Preserve native
   annual row/regional cursors and late post-child record clearing. Migrate
   finance capability interfaces and focused native compositions in the same
   coherent increment; no silent callback acknowledgements.
3. [x] In that same buildable increment migrate Session phase0 callback payloads/driver to the general removal
   interfaces, explicit Present/Wait/Frontend and nested entry/return. Capture
   each requested child receiver separately from the original annual receiver.
   Preserve candidate-only ownership, callback identities, per-call bitmap
   scope, rollback, final-only effects and late resource/state snapshots. Verify
   native phase0 composition and new callback/child replacement regressions.
4. [ ] Migrate remaining growth/general consumers as reached by full maintenance;
   retain recovered scheduling/order and exact random accounting. Reconcile the
   ordinary-removal parent task after all required callers use real continuations.

This prerequisite does not complete annual migration or M1. Full growth scan,
frame movement, live integration and multi-year/live acceptance remain required.

Design refinements: the stack is private to annual and ships with its actual
finance/session consumers. Each frame stores its receiver separately from the
current active helper view. Failed child return pops once; ChildReturnPending
selects the active parent receiver before any lower frame, including at depth2.
Call IDs continue across regional root calls and are scoped by the enclosing
phase0 operation. Native three-level and sibling cases establish return topology.
Receiver snapshots resolve captured targets uniquely; no stale bitmap/raster
state is restored on pop. Tests consume actual typed events before resumes.

Execution: tasks1..3 complete in one buildable increment. All107 Debug/Release
CTests pass, as do four affected asset-free suites. Native component/topology,
unchanged full annual/finance/phase0 references and additional consumer tests
are recorded in reports/m1/annual-general-removal.md. Task4 remains open with
full growth maintenance and the staggered scan. No milestone completion claim.
