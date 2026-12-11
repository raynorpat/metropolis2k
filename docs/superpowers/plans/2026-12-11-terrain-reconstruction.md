# Terrain reconstruction0043A199

Driver: dev-test-driven. Parent:2026-12-10-m1-simulation.md, removal callback recovery.

Implement the complete local numeric routine with an explicit call/return boundary
for mutually recursive0044A2B1. No notification-only deletion or fake removal result.

Contract:

- Begin validates signed coordinates as the native early gate. It reads and caches
  XBLD. For cached IDs above12, return a move-only continuation before any model
  mutation. The caller performs actual nested removal on its working city/state.
- Continue uses the original cached byte but current post-child city, app mode,
  water level and rules. A successful return consumes the continuation once;
  failures preserve the post-child owners and leave it retryable. Moved-from or
  completed continuations cannot run again. Outer orchestration owns rollback
  across the actual child call; this helper must not claim to undo external work.
- Nonrecursive Begin directly executes the same numeric tail transactionally.
- Tail preserves source order: optional building clear (cached byte test), live
  underground clear, eight signed-word neighbor comparisons, shape lookup,
  conditional zone clearing,50's elevation increment, signed water-level branches,
  live fire preservation and actual incremental writer bookkeeping.
- Native shape50 elevation and water encoding narrow without clamping. Shape-byte
  signedness and byte additions retain x86 bits. No RNG or redraw occurs outside
  the unresolved child call. Missing reached XUND rejects atomically.
- Original rule provider supplies offsets, masks and shape bytes from four pinned
  source segments. No payload values enter tracked files; provider availability
  follows verified supplied assets and ignores stale header existence.

Ordered slices:

1. Native reference for ordinary returns and recursive entry boundaries, executing
   the real building/underground writers. Add resumed native controls with explicit
   post-child snapshots to prove cached/live lifetimes without claiming child parity.
2. Failing C++ tests for normal packets, pending creation, resumption, move/consume
   behavior and failure/retry. Implement the numeric tail and opaque continuation.
3. Failing extractor/provider tests, then pinned rule extraction and gated provider.
4. Fresh-context semantic/provenance review, independent controls, focused asset-free
   checks, successful Debug/Release builds and full CTest checks. Update M1 recovery
   notes and commit only owned files. Whole removal and phase0 remain pending until
   the real child dispatcher/timers and parent transaction are composed.

Implementation note: the continuation also retains an opaque32-bit view token
captured at entry, matching the active-view receiver saved for the child call.
It is an identity value only, never a pointer/reference into city, state or rules.
Child dispatch uses that token; Continue receives fresh numeric environment.
