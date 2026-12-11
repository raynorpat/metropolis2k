# Removal callbacks and partial redraw

The structural selector for original `0042DCFB` is implemented in
`SelectDirtyRedrawPath`. It expands the dirty rectangle with wrapping 32-bit
arithmetic and x86 shift masking, publishes the traversal intersection before
resource initialization, preserves initialization failure and clip rejection,
and selects statistics, underground or surface rendering in native priority.
The raster clip is separate from the traversal clip. An empty traversal clip
falls back to the whole client rectangle, even when that client is empty.
Successful raster setup decrements its top only when top is greater than one.

`tools/probe_win32_dirty_redraw.py` executes the pinned original redraw root and
clipping helper. Actual USER32 rectangle operations supply the intersection
oracle; explicit client rectangles replace GetClientRect. Resource, graphics
and numeric drawing calls are boundaries. All 528 fixture inputs and outputs
match C++; four stack fills with exact repeats produce 2112 serialized packets,
182 observed instructions and combined FNV `CE2B10F9`. Separate native controls
verify top 1 stays 1 and top 2 becomes 1 across eight executions each. The
corrected capture failed the C++ test before the top adjustment was added.
This proves structural selection and geometry, not drawing or city/RNG parity.

## Timer callback audit

The removal wait at `0044C72D` temporarily sets busy word `004B6B64`, removes
WM_TIMER messages, runs application PreTranslateMessage, and translates and
dispatches unconsumed messages. The normal idle simulation branch checks that
busy word at `00476445`. This does not suppress timer callbacks or all idle
prologue work. PreTranslateMessage can consume messages through virtual calls.

The main frame's message map binds WM_TIMER to `00407ACA`, which invokes
`00407ADC` for timer 1. Both the multimedia callback (`00408E00`) and fallback
TIMERPROC (`00408E23`) post WM_TIMER 1. The fallback can therefore enqueue another
ordinary timer message rather than invoking the heartbeat directly.

The heartbeat updates frontend pacing and palette/audio state, but also demo
countdown behavior. At countdown 1500 it can clear newspaper-extra option
`004B50BC`; below 1501 on multiples of 100 it invokes `00462F5B`. That generator
can consume CRT/feedback randomness, update coordinates, clear event suppression
`004B50D4`, and set pending event `004B3020`. Event physics is reached later from
idle. Removal waits cannot be modeled as pure delays with a frozen simulation
random stream.

`tools/audit_win32_removal_callbacks.py` verifies the pinned PE's six static
MFC timer-shaped records, main-frame getter/constructor installation, poster
thunks/imports and normal idle busy gate, and fingerprints inspected spans.
Other static timer handlers resolve to `00411BAE`, `004223E1`, `0046950A`,
`00478401`, and `0049D926`: dialog, scroll, UI and audio paths with virtual calls.
This inventory does not establish transitive purity or enumerate dynamically
installed callbacks. The app-to-main-frame link is source-audited separately.

## Structural increment verification

The selector remains pure. The composition increment below supplies numeric
drawing, cleanup/reset state and ordered graphics intents. Timer reentrancy and
demo event side effects still need integration into the surrounding removal
wrapper. Annual removal and phase 0 remain gated; no whole M1 task is marked
complete here.
Verification: successful Debug/Release builds and all 66 CTests pass in both
configurations. The focused asset-free test also passes. Python compilation,
wrong-input/output rejection controls, a mutated timer-binding rejection and
fresh-context source review pass. No additional Python resource tests were
needed because extraction/resource code did not change.

## Partial-redraw composition

`UpdateDirtyRedraw` composes the selector with the verified surface/underground
numeric helpers. It publishes XTXT, normalized labels, all random streams,
shadow mode, dirty/traversal/raster rectangles, redraw word and diagonal bounds
together. A late missing metric or other numeric failure preserves every owner
and the previous output packet. Statistics skips model overlays but retains its
native clip-prefix arithmetic. Other city fields are read-only.

The graphics adapter receives ordered initialization/acquire/prepare/DC/fill/
draw/cleanup/release/invalidate intents. It must use the captured overlay rather
than execute numeric drawing again. Fill uses the pre-prefix traversal clip;
raster setup uses the separately clipped rectangle. Brush choice and palette
rotation are captured independently of the selected render path. The invalidate
rectangle captures dirty changes made by drawing before top is reset to -1000.
Success clears raster scratch, buffer binding and the redraw word. Clip rejection
retains the binding and redraw word, while resetting dirty top and diagonal
bounds. Resource failure retains expansion and first intersection. Clean input
leaves runtime state alone. No minimap refresh or UpdateWindow is emitted.

The special receiver at004B3818 has its clip at004B3948, the shared dirty address.
Its first intersection therefore observes the already-expanded dirty rectangle;
it invalidates the entire window. This alias is explicit in the selector and
composition. The draw prefixes subsequently adjust persistent004B0908: surface
roots apply their own zoom constants; underground uses active-view zoom;
statistics uses a signed 16-bit step, including reversal at zoom12 and zero at
zoom13/29/31. SurfaceSpriteEffects now carries that resulting traversal clip.

The probe's `--lifecycle` mode executes the original wrapper, clip helper,
cleanup and all five draw prefixes. The numeric walk/body tails remain explicit
boundaries. Odd profiles use the actual special receiver and its real alias.
Native cleanup executes with an explicit pure SetRectEmpty adapter. Final
packets cover dirty and
clip state, redraw word, bounds, buffer-binding presence, ordered callbacks and
invalidation rectangles. This is wrapper/prefix parity plus composition of
previously verified numeric helpers, not a continuous native model/RNG test of
the whole removal animation. Opaque graphics addresses and raster pixels remain
adapter-owned. Five signed-word statistics controls each repeat across four
stack fills; distinct brush controls cover surface, underground and statistics.

Lifecycle reference: all 528 profiles match C++, with 2112 serialized packets
and exact repeats across four stack fills. The executed wrapper/prefix/cleanup
set contains 287 instructions; combined FNV is `24384AA9`. Real numeric marker
drawing verifies CRT publication, stale-XTXT cleanup and expanded invalidation.
Late numeric failure rolls back maps, normalized labels, all streams, shadow/
dirty/clip/reset/binding state and the complete previous effect packet. The
separate statistics and brush controls also pass. Source review found no
confirmed actionable discrepancy.

Composition verification: successful builds and all67 CTests pass in Debug
(189.73s) and Release (56.82s). Both asset-free redraw tests pass. Python
compilation, lifecycle input/output rejection controls and whitespace checks
pass. Extraction/resource code did not change; its previous50-test baseline
was not rerun for this increment.
