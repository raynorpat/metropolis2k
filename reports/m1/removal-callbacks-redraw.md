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
`004B50D4`, and set active event `004B3020`. Event physics is reached later from
idle. Removal waits cannot be modeled as pure delays with a frozen simulation
random stream.

`tools/audit_win32_removal_callbacks.py` verifies the pinned PE's six static
MFC timer-shaped records, main-frame getter/constructor installation, poster
thunks/imports and normal idle busy gate, and fingerprints inspected spans.
Other static timer handlers resolve to `00411BAE`, `004223E1`, `0046950A`,
`00478401`, and `0049D926`: dialog, scroll, UI and audio paths with virtual calls.
This inventory does not establish transitive purity or enumerate dynamically
installed callbacks. The app-to-main-frame link is source-audited separately.

## Remaining integration

The selector does not acquire graphics resources, execute numeric draw roots,
perform cleanup, reset dirty sentinels/bounds or invalidate windows. The full
wrapper must preserve those ordered effects, including rejected-clip cleanup,
and compose numeric drawing using the traversal clip rather than raster clip.
Timer reentrancy and demo event side effects need explicit integration. Annual
removal and phase 0 remain gated; no whole M1 task is marked complete here.
Verification: successful Debug/Release builds and all 66 CTests pass in both
configurations. The focused asset-free test also passes. Python compilation,
wrong-input/output rejection controls, a mutated timer-binding rejection and
fresh-context source review pass. No additional Python resource tests were
needed because extraction/resource code did not change.
