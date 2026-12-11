# Underground numeric sprite composition

`UpdateUndergroundSprites` composes0042ED02 traversal,0042EE48 visibility and
0044012B numeric entity/special-marker dispatch with labels disabled. It shares
the surface composition's staged commit: XTXT, RNG, shadow mode, dirty rectangle
and requests publish only after the entire pass succeeds. The raw underground
state must be nonzero and is passed unchanged to the recovered sprite helpers.
Other city fields remain read-only. This component does not render underground
terrain or enable phase23.

## Recovered boundaries

The underground walk uses the same diagonal `(x+y,x)` order as the surface walk,
with strict signed32 horizontal comparisons before word conversion. It adjusts
left by−(8<<zoom), bottom by+(8<<zoom), and leaves top/right unchanged. All255
diagonals call0044890D, whose pinned body is an immediate return. The shared
visit packet records projected coordinates before ground-height subtraction.

At the underground tile entry, base y is the signed-word result of
`originY+(x+y)*(2<<zoom)-(ALTM&31)*(3<<zoom)`. Ground height is used regardless
of terrain or water. The two initial gates return if `baseY+(4<<zoom)<top` or
`bottom<baseY`. Base y and the step are promoted separately before the first
comparison; their sum must not be narrowed back to16 bits. Equality passes.
There is no surface building112 exemption or edge-wall metric dependency.

After those gates, the tile body calls only00471B67 raster output before the
shared XTXT tail. It changes local screen coordinates along its infrastructure
branches, but the entity/special branches in0044012B pass only map coordinates
and the record/marker. They bypass screen-coordinate label geometry. This lets
the numeric composition omit those raster calculations while preserving helper
invocation and RNG order. The source/binary audit assumes valid, terminating
sprite streams and a framebuffer that does not alias simulation memory.

Sprite helpers retain their own original rules. Type6 advances feedback before
underground pixel suppression. Special markers still use source XBIT water
tests. The composition preserves this behavior and all stale-marker decisions.
XUND and terrain-only metrics belong to the excluded raster path; the numeric
component does not require them. Native reference runs supply initialized XUND
while executing the original tile body.

## Continuous native proof

`tools/probe_win32_underground_overlay.py` uses the existing explicit backend
adapters to execute the underground walk, complete tile body, dispatcher and
reached entity/special helpers continuously through return. GDI DC acquisition/
release, CRT TLS and final pixel/shadow requests are adapted; rectangle helpers
run host USER32 numeric operations. CPU writes remain bounded to private stack,
XTXT, clipping and recovered RNG/shadow fields. Rectangle destinations are
separately checked. Labels are explicitly disabled.

The pinned executable SHA256 is
`4aa2e3a2c11cea2ceb0a2475042623bdcddbbc631d4fc874bf51fadb4fd58ff0`.
Thirty-nine profiles cover all three zooms, raw underground values2/80000000,
exact top/bottom boundaries, word projection wrap, promoted top arithmetic and
signed32 clip overflow. An off-center special has a full-width horizontal
position above32767 in the extreme-origin profiles, making premature word
conversion observable. Shared-diagonal random consumers retain their order.

Four memory fills and exact repeats produce156 stable cases,679 distinct native
instructions and combined output FNV1a `58B2B9D1`. C++ compares all39 input,
traversal and final-state fingerprints. Traversal fingerprints include adjusted
clipping, all ordered map-coordinate visits and the255 no-op calls. Final-state
packets include all16384 XTXT bytes, affected streams, shadow mode, dirty bounds,
draw counts and complete ordered requests. The game stream is checked unchanged.
All captured result metadata agrees across fills as well as exact repeats.

A negative control changes the in-memory top-gate branch at0042EEFA from JL to
JLE. Case13 changes output `2C417F65` to `5095575A`, while traversal remains
`142AAFBB`. The source executable is unchanged. Captures remain ignored under
`work/m1/underground-overlay-native`. Recapturing the surface oracle after the
shared refactor preserves its48 cases,1495 instructions and FNV `8BAF77A1`.

## Verification and remaining work

The RED build failed on the missing underground API before implementation.
Late invalid-record and unavailable-metric tests preserve earlier RNG draws,
dirty changes, stale clears and requests. Labels-enabled and zero-underground
guards also preserve owners. A valid retry succeeds with absent XUND and an
unknown unused surface-wall metric, matching the native result. The narrow-view
fixture confirms that a visible stale marker clears while a clipped one stays.

Independent reviews checked the source contract, implementation and all39
input/traversal/output fingerprints against156 native rows. No findings remain.
All55 CTests pass in Debug and Release; the surface/underground composition and
traversal tests also pass in an asset-free configuration. Both Python probes
compile and whitespace checks pass.

```powershell
python tools/probe_win32_underground_overlay.py --exe work/win95/simdemo.exe --out work/m1/underground-overlay-native
ctest --test-dir build -C Debug -R '^(SurfaceSprites|UndergroundSprites|ViewportTraversal)$' --output-on-failure
```

Labels remain a separate state boundary:0044012B writes the normalized runtime
label record250 when formatting a neighbor marker.00425120 allocates the6400-byte
label table;004273D9 loads it and00427B8C normalizes its records. The reconstruction
already retains normalized records in `SimulationState::labels`. The next audit
must account for that runtime mutation as well as any presentation effects.
Label handling, surrounding redraw/panel callbacks and scheduled publication
still gate phase23. Broader M1 finance, growth, multi-year evolution and live
session migration remain unfinished.

The subsequent `map-label.md` increment supplies label-text preparation and the
record250 mutation. Transaction integration and enclosing callbacks remain.
