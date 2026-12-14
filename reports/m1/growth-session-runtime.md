# Session growth runtime ownership

Session now accepts optional GrowthInputs with explicit EntityCreationRuntime
and DirtyRedrawRuntime seeds. It owns copied vehicle counters/timer/coordinates
and one canonical redraw object. GrowthState returns a copy of those owners;
absence of growth inputs remains explicit. Counters are not inferred from XTHG.
This increment does not enable phases 3..18.

Growth and phase0 must agree on all redraw fields: dirty, traversal/raster clips,
shadow mode, redraw word, diagonal bounds and buffer-binding presence. Phase23
must agree on its dirty/shadow subset. Load rejects conflicts before constructing
or publishing the new candidate. Failed reload preserves committed owners and
time. Existing phase0/phase23-only seed behavior is unchanged.

The new black-box integration test covers growth alone, growth+phase0,
growth+phase23 without phase0, and all three seeds. Distinct sentinels verify
all nine vehicle fields and nineteen redraw values. Each shared redraw field is
changed separately to verify rejection; copied inputs/getter results cannot edit
the committed owner. A successful traffic tick preserves the frame runtime.
A phase23 tick without phase0 updates the canonical dirty rectangle visible
through GrowthState while preserving all other redraw and vehicle sentinels.
Reset removes the owner; loading without a growth seed returns explicit absence.

The test first failed to compile against the absent API. Final full Debug and
Release builds succeeded. All 109 CTests passed sequentially: Debug 259.41s,
Release 53.93s. Separate asset-free Session validation passed and requires the
existing original-table-assets failure, rather than accepting an arbitrary error.
Fresh adversarial implementation review found no production defect and prompted
that stronger asset-free assertion.

The reviewed [Session integration plan](../../docs/superpowers/plans/2026-12-12-growth-session.md)
records the remaining continuation, callback-driver, canonical native fixture
and complete-month work. Its review added explicit child-return repair/retry,
callback-free scratch cleanup, original-table scheduled fixtures, train/ferry
admission and cross-phase counter witnesses. Frame movement, live adapters and
multi-year/live M1 acceptance remain open.

Follow-up: the [Session continuation](growth-session-continuation.md) now runs
growth phases with direct headless callback consumers. Exclusive driver and live
host integration remain open.
