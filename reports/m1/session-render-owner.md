# One session render owner

SimulationSession now has one canonical `DirtyRedrawRuntime` in each committed
and candidate snapshot. Phase23 stores only its copied sprite metrics, creates a
temporary dirty/shadow view for the actual numeric renderer, and writes that view
back to the canonical owner only on success. The public Phase23State projection
and new optional Phase0State projection read that same storage. Other redraw
fields and the annual runtime are retained independently without being overwritten
by phase23.

Optional Phase0Inputs supplies annual/full redraw initialization for the upcoming
phase0 continuation. If phase23 initialization is also supplied, its dirty and
shadow fields must agree exactly. Conflicts reject Load before publication rather
than silently selecting one of two native-global seeds. A phase23-only caller
still initializes the shared fields from its existing seed and needs no phase0
configuration. This prerequisite does not enable session phase0 yet.

The test was written first and failed at the absent phase0-input API. The extended
session test exercises a real phase23 render, observes the same changed dirty
rectangle through both projections, and verifies that redrawWord/diagonal bounds
and annual locale survive. It rejects conflicting shadow and dirty seeds while
retaining the actual post-render committed snapshot. A late view failure retains
the original canonical owner and rolls time/maps/RNG back. A separate successful
legacy phase23-only render prevents accidentally requiring a phase0 seed.

Fresh-context Astra review caught a conflicting seed accidentally left in the
existing missing-environment fixture and requested retention of the phase23-only
success case. Both tests were corrected; the focused Debug session test passes.

Remaining session work is in2026-12-11-phase0-session.md: callback dispatch/claim
ownership, candidate context, actual non-wait removal effects, edited-time
publication, XMIC change detection, pause/resume semantics and headless/live
adapter evidence. The cross-phase23→January removal→phase23 test still belongs
to that forthcoming continuation. No whole-M1 completion is claimed here.

Verification: full Debug and Release builds pass all82 CTests (106.62s and28.26s).
Final legacy-seed assertions pass focused Debug/Release session checks. The
asset-free session build/test passes its existing missing-resource gates; the
new actual-render assertions require original assets and run in the full builds.
Whitespace checks pass. Native kernels/resources were not modified, so their
previous exact-fixture and resource evidence remains unchanged.
