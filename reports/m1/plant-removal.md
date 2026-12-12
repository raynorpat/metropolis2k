# Staged plant removal

Follow-up: the tunnel-removal verification also corrected this wrapper's numeric
raster cleanup and early Prepare rectangle snapshots. See
[tunnel-removal.md](tunnel-removal.md) for the native scratch/alias evidence and
regressions. The historical checks below precede that correction.

`PlantRemovalOperation` composes the C9..CF size4 path through0044A2B1 using the
recovered origin query, entity dirty prefix, explosion frames, footprint mutation
and common numeric redraw. Other branches reject explicitly. This is the plant
route needed by annual expiration, not the complete general removal wrapper.

The operation owns working city/state/RNG/redraw runtime. Root owners remain
unchanged until a single successful Commit. All callbacks during the operation
must use the working owners; the root owners must not be edited concurrently.
The live SimulationClock remains outside SimulationState and is never replaced.
Working references expire across Advance/Commit calls; completed, failed and
committed operations reject accessor use. Numeric failure prevents publication,
but already-presented graphics and external callback effects are not reversible.

Begin reads the actual retained native004B341C entity index, resolves the native
footprint, and captures receiver identity/zoom. Animated screen geometry uses
XBIT at the original input tile to select ground/water height at the resolved
origin. Base point and receiver geometry remain cached across waits. Unanimated
removal skips animation geometry/zoom validation and explosion metrics.

Each Advance produces exactly one complete explosion frame and enters Waiting.
All ordered intents, including the real100ms timer-dispatch wait, must execute
before ResumeAfterWait. The fourth frame also waits before tile mutation. Fresh
working dirty/RNG and active helper environment feed every frame; cached geometry
and wrapper-local sound state remain stable. The operation emits sound504 once.
After the final resume, actual footprint mutation and common redraw execute.
The postlude receives original input coordinates, not the resolved origin.

The two active-view environment snapshots must describe the same current owners.
The resource-injected BuildingCatalog constructor permits explicit original-rule
ownership; its default constructor still obtains verified original providers.
Synthetic rules used below do not become default catalog values.

## Native reference scope

`tools/probe_win32_plant_removal.py` pins executable SHA256
`4aa2e3a2c11cea2ceb0a2475042623bdcddbbc631d4fc874bf51fadb4fd58ff0`.
It executes0044A2B1, actual0044C340 origin resolution, CRT draws,0044C28C dirty
expansion, inline footprint mutation and actual00435488 tile bookkeeping.
Graphics, inactive entry entity dirty and postlude tile-dirty/redraw calls are
explicit boundaries. The common postlude's helper composition is separately
verified by `removal-redraw.md`; these profiles do not re-prove those bodies or
their call trace, which is retained only in the local JSON evidence.

Wait boundaries inject specified CRT, active-view, receiver-zoom, origin and dirty
snapshots. These deliberately test cached/live variable lifetimes; they are
**not** emulated timer handlers or evidence of timer-dispatch parity. Synthetic
size/corner/metric rules are supplied consistently to native and C++.

All84 profiles (seven plants, three zooms, animated/unanimated, ground/water)
are stable under four stack fills plus repeated execution.722 unique native
instructions execute. C++ compares every frame's sprite packet, dirty rectangle
and CRT state, plus final building map, draw count, sound count and CRT. Additional
tests verify all wait gates, callback state publication, single-use completion,
late frame/tail failure, active retained nonzero entity index, unanimated receiver
zoom independence, shifted origin height choice and dirty callback preservation.

```powershell
python tools/probe_win32_plant_removal.py --exe work/win95/simdemo.exe --out work/m1/plant-removal
```

Compare the generated `plant_removal_expected.h` with the tracked test fixture.
Only output packets/hashes enter the fixture; no asset tables are checked in.

## Remaining integration

This core has no live MFC timer adapter. AnnualMicro/phase0 must not treat its
Waiting stage as a pure delay or acknowledge a wait without dispatching actual
timer effects. The remaining general removal branches and terrain child-removal
dispatcher still need composition before enabling all removal callers.

Verification: successful Debug/Release builds followed by all74 CTests passing
(196.62s Debug,54.57s Release). The focused asset-free plant test passes. Full
native regeneration matches the tracked fixture. Python compilation, whitespace
checks and fresh-context design/implementation/provenance review pass.
