# Transactional phase23 document rendering

Phase23 now executes through `SimulationSession` with explicit render runtime,
sprite metrics and a live registered-view environment. Its numeric frames and
ordered callback intents publish with the tick. This completes the headless
phase23 transaction boundary; it does not migrate the existing MFC clock to the
session or complete the remaining simulation phases.

## View binding and original comparison

The original redraw receiver selects the small/medium/large surface root. Entity
and marker helpers use the global active-view zoom. `SurfaceSpriteEnvironment`
now has an optional `surfaceZoom` for that root, independent of `entity.view`.
It controls surface traversal, clip adjustment and tile-prefix visibility; helper
projection remains active-view based. Omission preserves the former matching-view
contract. Underground ignores it and uses the active-view zoom.

`tools/probe_win32_mixed_view.py` executes all nine root/active-zoom combinations
over the existing four fixture variants, with labels enabled and disabled.
It changes the selected native root while retaining the original active-view
object and appends the selected root as UINT16 to the input fingerprint.
The same raster/font adapters and memory-write guards remain in force.

All72 profiles match the C++ input/output fingerprints across288 serialized
native cases, each repeated exactly, with four stack fills. This corpus reaches
1621 instructions and has combined FNV32 `8051DF21`. An additional18 profiles
use clip `(-1,5,1,1000)` at an altitude-culling boundary:72 serialized cases,
again with exact repeats/four fills,1550 instructions, FNV32 `4D8047FD`.
Those cases consume10 CRT draws with the small root and14 with the other roots,
independently of active zoom. An intentionally wrong medium-to-small root mapping
changes output `551044CD` to `057743D5` and draw count14 to10. This negative
control changes only the probe's entry selection, leaving the source PE intact.

The supplied executable SHA256 is
`4aa2e3a2c11cea2ceb0a2475042623bdcddbbc631d4fc874bf51fadb4fd58ff0`.
Tracked `tests/mixed_view_expected.h` contains only90 input/output fingerprints;
raw native output and generated game assets remain ignored. Existing equal-view
surface, underground and label tests retain their original fingerprints.
Label/font pixel geometry, terrain raster and arbitrary UI fault/reentrancy behavior
remain outside these numeric captures.

## Document transaction

`UpdatePhase23` consumes the document gate, ordered registered view inputs,
shared active-view environment and statistics/label flags. Each receiver supplies
its resource readiness/initialization outcome, iconic state, raw zoom and clip.
The original selector retains resource gating, statistics priority, minimized
fallback and the large-root default for receiver zooms other than0/1.

For every unblocked receiver, effects retain its selection and numeric payload.
Initialization requests are observations of supplied outcomes; consumers must
not initialize a second time. Successful redraws emit DrawView, panelF6 and
PresentView in order. DrawView includes backing-frame presentation, rendering
scratch cleanup and invalidation; PresentView corresponds to UpdateWindow and
must not run numeric overlays again. Failed initialization still reaches
PresentView. A blocked document emits no view work. The outer80/A0/98 panel
requests follow the complete document update even when there are no views.

The enclosing callback evidence and assumptions are in
[phase23-callbacks.md](phase23-callbacks.md). In particular, F6 invalidates a
minimap whose later paint changes the live statistics mode. Adapters must retain
the event order and supply that resulting mode on later attempts. This code
returns those effects; it does not execute MFC/GDI callbacks itself. A consumer
must retain the supplied view-list binding until it consumes the intents;
view events reference the attempt's list through `viewIndex`.

City XTXT, normalized label records, all random streams, shadow mode, special
dirty bounds and all effect payloads are staged across every view. A later-view
failure leaves all owners unchanged. Normalized labels use saved rotation and
the session-owned resource-derived neighbor names. Statistics drawing has no
numeric overlay/RNG work under the audited valid-render-state contract.

## Session publication

`SimulationInputs::phase23` supplies initial runtime and sprite metrics, copied
into the session at load. `SimulationEnvironment::phase23` supplies live view/app
inputs per attempt. Missing either input fails explicitly rather than selecting
an implicit empty document. Original entity rule tables come from the verified
provider. `Phase23State()` returns the committed runtime by value.

The session advances time once, executes against its private snapshot, and
publishes only after the complete document transaction succeeds. `cityChanged`
now includes XTXT changes. Failure clears phase23 effect packets, restores the
time checkpoint and latches the failed attempt. Paused/not-due calls emit no
new callbacks or frame packets. Existing phase22 continuation and ending paths
retain their behavior.

Tests cover mixed receiver/active zooms, cross-view stale-marker mutation,
per-view and outer callback order, resource failure/success, blocked/empty
documents, statistics, underground labels/rotation, and late-view rollback of
maps, normalized labels, every random stream, full runtime and effect hashes.
Session tests exercise copied metrics, committed runtime, XTXT change reporting,
pause with queued work, one-time intent publication, missing contexts and failure
latching. Independent reviews found no blocking implementation defects.

## Verification and remaining scope

The RED builds failed on missing APIs before implementation. All59 CTests pass
in Debug and Release. The six affected tests pass without original assets;
the final pause-test correction was rebuilt and rechecked there as well. The
pause correction queues work before pausing, respecting the original eight-step
paused heartbeat divisor; production clock logic was unchanged. One sandboxed
MSVC link reported an invalid COFF symbol table; archive/member/symbol bounds
were valid, the identical native build passed, and subsequent full builds passed.
Python compilation and whitespace checks pass.

```powershell
python tools/probe_win32_mixed_view.py --exe work/win95/simdemo.exe --out work/m1/mixed-view-native
python tools/probe_win32_mixed_view.py --exe work/win95/simdemo.exe --out work/m1/mixed-view-boundaries --boundaries
ctest --test-dir build -C Debug --output-on-failure
```

M1 still requires phase24, phase0 finance, growth3..18, multi-year deterministic
evolution tests and live MFC session migration. Full tool/panel UI and exact
pixel parity are not completed by returning their presentation intents.
