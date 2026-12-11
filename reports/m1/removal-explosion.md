# Generic removal explosion frame

`UpdateRemovalExplosionFrame` implements numeric0044B0E2 through exclusive
0044B23E, including the real0044C28C dirty-expansion contract. It accepts an
already-resolved screen origin, receiver zoom0..2, footprint size1..4 and frame
index below size. There is no frame for size0. Footprint resolution, the special
buildingFB..FF dirty-top reset, special removal branches, tile mutation,
surrounding dirty walks and final redraw remain caller work.

A frame emits size-squared sprites in row/column order. Each sprite consumes
CRT twice: one draw selects392+500*receiverZoom+(draw&3), then another selects
flip. The original entire animation has size frames. X increases with both row
and column; Y increases with row and decreases with column and frame index.
All screen-coordinate arithmetic truncates to signed16 bits. Heights come from
explicit sprite metrics. A missing later height rolls back all earlier random
and dirty changes, sound state, requests and event intents.

The dirty helper applies four independent comparisons rather than UnionRect.
It retains an initial -1000 top sentinel unless the surrounding wrapper changes
it. Bottom uses signed-word(y+height), while right uses signed-word(x+(8 shifted
by the active-view zoom with x86 masking)). Sprite width and receiver zoom do
not determine the helper's right edge. Its raw active-view automatic-invalidate
DWORD produces one whole-active-window, erase=false intent after each sprite
when nonzero. Inverted, sentinel and extreme dirty rectangles retain native
comparison behavior.

The ordered frame intents are prepare, each sprite plus optional active
invalidation, cleanup, receiver invalidation with erase=true, present, optional
sound504, and wait100ms. The main receiver invalidates its whole window;
other receivers capture the post-sprite dirty rectangle. The original ignores
raster preparation failure and still draws. Sound is requested only when the
wrapper-local DWORD is zero, then that DWORD becomes1; existing nonzero raw
values are retained. Audio dispatch and timer-message handling are boundaries,
not executed by this helper and not assumed pure. The caller must consume all
intents, including resulting random/state changes, before invoking the next
frame with the current owners. No cached RNG snapshot is retained across calls.

`tools/probe_win32_removal_explosion.py` executes the original contiguous frame,
actualCRT00479D15 and actual dirty helper0044C28C. Graphics, audio and timer wait
calls are explicit adapters/observations. The end is before the original outer
frame-counter update, permitting one frame to be captured without freezing
callbacks between frames. Input fingerprints cover frame parameters, raw flags,
random seed, dirty rectangle and1500 explicit height words.

All192 profiles match input and output fingerprints. Four stack fills with
exact repeats produce768 serialized cases;147 observed instructions; combined
FNV`4CC86865`. Cases cover all12 footprint-size/receiver-zoom pairs, frame offsets,
signed-coordinate extremes, active zoom masking/wrapping, raw sound/automatic
flags and main/nonmain receivers. An independent reviewer checked every header
fingerprint against the captured binary and found no actionable source defect.
A rejected/successful preparation control produces identical frame effects
across16 executions. A private native sprite-base mutation changes the packet;
wrong PE and output-directory controls reject. C++ tests additionally prove
late missing-height rollback and resumption with all three streams changed
between frames. No continuous whole-removal/native-timer parity is claimed.

Verification: successful Debug/Release builds and all68 CTests pass (Debug
183.57s, Release51.14s). The focused asset-free explosion test passes. Native
controls, Python compilation, whitespace checks and fresh-context review pass.
No resource extraction code changed, so its prior50-test baseline was not rerun.
