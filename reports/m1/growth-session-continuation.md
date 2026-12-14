# Growth continuation through SimulationSession

Session now runs phases 3..18 through GrowthScanOperation with the original
staggered offsets ((phase-3)/4,(phase-3)%4). Callers supply explicit growth frame
runtime and a nonzero captured pass receiver. Original providers supply admission,
placement, RCI, transport, geometry and mutation rules. The candidate city, state,
random streams, vehicles and shared redraw publish once after the full scan.
A rejected tick restores committed time and numeric owners.

Growth has separate PendingGrowthCall, claim/resolve/fail and candidate-borrow
APIs. It cannot appear as a phase0 callback or a phase22 decision. Callback IDs
share the monotonic Session allocator and remain stale after reload/reset.
Entry, TileEffects, Nested and Tail expose read-only candidates and consume
ordered intents without dispatch. Center, Present, Wait and Frontend allow their
actual host calls. In-flight growth completes while paused; the next tick pauses.

Scratch descriptors require coordinates and an explicit byte at construction.
A pass owns a copied binding sequence and cursor from entry, including passes
that never emit callbacks. Only actual reached searches consume matching inputs.
Claimed mutable host boundaries may append copied future bindings; resumption
never replaces or rewinds the cursor from a fresh environment. Failure/reset
retires the attempt's sequence. No unresolved native byte defaults to zero.

Nested calls retain distinct captured receivers and scope physical bindings by
(operationId,maintenanceInvocation,removalCallId). A child's Tail precedes its
pop. Missing XUND may suspend a non-pumping Repair on the retained parent without
replaying the child. Repair permits only restoration of absent XUND; all ordinary
mutable borrows and scratch appends are denied. Receiver/terrain validation errors
reject the tick and cannot masquerade as resource repair. A repeated genuine
missing-XUND failure preserves parent ID, receiver and all three random streams.

New Session integration cases cover:

- All sixteen scheduled offsets with Center, actual no-op child Entry/Tail,
  single final publication, callback-kind exclusivity and monotonic IDs.
- Callback-free scratch consumed before a last-tile (127,127) failure, rollback,
  fresh reload with unequal bytes, append/copy isolation across a suspension,
  and no cursor rewind from changed live inputs.
- Four ordinary Present/Wait pairs, fresh invalidation inputs, a callback-installed
  downstream metadata update, private vehicle mutation and completion while paused.
- Positive Frontend before a reached missing-metric error, rollback, and successful
  completion with metrics. Unused geometry is not an unconditional phase23 gate.
- Nested original-helper execution with distinct receivers, Entry IDs 1/2 and Tail
  IDs 2/1, two XUND repair attempts without child replay, and terminal rollback when
  the receiver disappears on the first retry.
- Two ordered port invalidations before scan advancement, read-only effect
  candidates, callback decline, null receiver rejection, reset and stale answers.

The API first failed its new compile/integration tests. Review found and corrected
an eager metrics gate, null receiver acceptance, excessive repair mutation rights
and receiver-error retry classification. The last issue has a failing-before-fix
regression. An additional compile-time test rejected default scratch construction
before the explicit-byte constructor was added. Fresh review reports no remaining
material findings for the continuation.

Final full builds and all 109 CTests pass sequentially: Debug 259.37s,
Release 52.93s. Separate asset-free Session/phase0-driver checks pass 2/2; Session
still requires its verified original-table assets. No original table data is added.

These tests use direct headless callback consumers. Task 3 must connect the existing
exclusive callback driver, including reentrancy, cancellation and physical resource
cleanup. Scheduled original-table native trajectories, train/ferry coverage,
complete-month/cross-phase witnesses, live adapters, frame movement and multi-year
acceptance remain open. Existing direct-start/synthetic-table native packets are
not presented as through-Session golden references.

Follow-up: the [shared callback driver](growth-callback-driver.md) now dispatches
growth with the same exclusive lifecycle and verified cleanup. Scheduled native
comparisons, complete-month acceptance and physical live hosting remain open.
