# Removal common redraw postlude

`UpdateRemovalRedraw` composes the contiguous0044BACF..0044BC24 tail of
`simdemo.exe`0044A2B1. It executes both leading diagonal walks and the final
positive-X, positive-Y square with the **original call coordinates**, then calls
the recovered numeric partial redraw. The resolved footprint origin belongs to
earlier mutation work and is deliberately absent from this input.

Each leading walk makes four tile-dirty calls per footprint step. Duplicates
remain calls, including their entity expansion and invalidation effects. Loop
limits use promoted signed inputs; helper arguments narrow to signed16 bits.
Size0 skips all tile calls but still runs partial redraw. Size0..4 is the retained
footprint domain; larger sizes reject before mutation.

Tile-dirty uses its real helper and candidate runtime. Redraw uses working city,
simulation-state and RNG copies. Only redraw-owned XTXT, labels, RNG and runtime
publish on success. Any reached failure preserves those owners and previous
effects, including after earlier tile calls or RNG-consuming overlay work.
Identical whole-active-window invalidations (erase=false) precede redraw's
ordered effects. No UpdateWindow, sound or timer wait is added here.

## Reference and tests

`tools/probe_win32_removal_redraw.py` pins executable SHA256
`4aa2e3a2c11cea2ceb0a2475042623bdcddbbc631d4fc874bf51fadb4fd58ff0`.
It executes the original postlude instructions and captures calls at the verified
tile-dirty/redraw thunks, treating their bodies as boundaries. It verifies the
redraw receiver and exactly one redraw call. This trace does **not** establish
whole-wrapper parity or re-prove helper bodies.

The320 profiles cover size0..4 and all pairs of eight signed-coordinate edges.
Four stack fills plus repeated execution produce identical traces;110 unique
instructions execute. Trace FNV1a is `0AEC9AD1`. Generated aggregates apply the
separately recovered tile entry gate and diagonal-bound arithmetic to the native
coordinates for the zero-height, fully visible C++ fixture. Tests compare counts
and bounds, then replay a native trace through the existing helpers under changing
aliased clip conditions to check orchestration order. Additional tests exercise
successful surface/underground/statistics draws, late tile/redraw failures,
marker cleanup and RNG publication.

Regenerate the fixture with:

```powershell
python tools/probe_win32_removal_redraw.py --exe work/win95/simdemo.exe --out work/m1/removal-redraw
```

Compare `work/m1/removal-redraw/removal_redraw_expected.h` with the tracked test
header. Only trace aggregates and coordinates enter the fixture, no asset tables.

## Remaining composition

This is the common completion path, not the complete removal wrapper. Animation
wait/timer boundaries, prefix bookkeeping, special branches and mutually recursive
terrain/removal dispatch must precede it in the actual wrapper. AnnualMicro and
phase0 remain disconnected until that orchestration is recovered and verified.

Verification: successful Debug/Release builds followed by all73 CTests passing
(90.43s Debug,23.31s Release). The focused asset-free test also passes. Native
fixture regeneration matches the tracked header; Python compilation, whitespace
checks and fresh-context implementation/provenance review pass.
