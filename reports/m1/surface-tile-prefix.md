# Surface tile wall and top-culling prefix

`EvaluateSurfaceTilePrefix` implements the original numeric prefixes at
00431EC7..0043205D,00431120..004312BD and004303B7..00430554. The end boundary
is immediately after the initial top-culling test, before terrain drawing.
It takes a visit from the surface traversal and its already adjusted clip.
It emits ordered wall requests and reports whether the terrain body is reached.
It does not run the terrain body or dispatch XTXT/entity/special markers.

On tiles where x or y is127, the original reads the height of slot269+zoom*500
and subtracts it from the incoming word-sized screen y. Ground-wall segments
use that sprite and the low5 ALTM bits. If XBIT bit04 is set, water-wall segments
continue from the same screen position using slot284+zoom*500 and the difference
between high5 and low5 ALTM heights. Negative differences add no segments.
Each segment returns before drawing if its signed-word y is less than the
adjusted32-bit top. It emits a request only if y is strictly less than bottom,
then subtracts3/6/12 with word wrap. Earlier wall requests survive a later cull.

After edge handling, terrain below16 selects low5 ALTM height; other terrain
selects high5. Base y is the incoming word y minus height times3/6/12, with word
wrap. Building IDs below112 return when this base y is above the adjusted top;
IDs112..255 bypass that test. A culled result canonicalizes unused base y to0.

The city is read-only and no random stream is involved. Known wall dimensions
are required only on edge tiles, including zero-segment edges where the original
still reads the height. Missing/unknown reached metrics, invalid zoom or invalid
coordinates reject without replacing output. Explicit zero height stays valid.

`tools/probe_win32_surface_tile.py` executes each actual prefix, stopping at the
body boundary or original early-return epilogue. Only wall raster thunk00401370
(target00471B67) is replaced by an ordered numeric request recorder. CPU stack
reads must follow initialization; city/metadata/global reads are constrained to
explicit input fields and all CPU writes are bounded to private stack memory.
No city or metadata write is permitted. The PE SHA256 is
`4aa2e3a2c11cea2ceb0a2475042623bdcddbbc631d4fc874bf51fadb4fd58ff0`.

Thirty-two profiles across three zooms and four memory fills, each run twice,
produce384 stable cases,333 distinct native instructions and combined FNV1a
`5C68E6A1`. Cases include top equality and +/-1 around the building111/112
threshold, edge corners, terrain15/16, water below/equal/above ground, high ALTM
bits, word overflow, bottom-skipped segments and walls emitted before top abort.
The C++ tests compare all96 per-profile output fingerprints and wall flip state.
Missing metric and invalid-input tests separately check output preservation.

A negative control changes only the in-memory small-prefix building threshold
at00432049 from112 to113. Case7 changes `DC5F10D4` to `462A7C27`; the source PE
is unchanged. Captures remain ignored under `work/m1/surface-tile-native`.

Independent reviews verified both traversal and tile-prefix contracts against
retained decompilation, PE disassembly and captured packets. Review prompted
additional traversal overflow cases and partial wall/cull cases; all are covered.
All52 CTests pass in Debug and Release. Both new tests pass in an asset-free
configuration. Both probes compile as Python and the diff passes whitespace
checks. RED builds failed on the missing traversal API and tile-prefix API
before implementation; their native-golden tests now pass.

```powershell
python tools/probe_win32_surface_tile.py --exe work/win95/simdemo.exe --out work/m1/surface-tile-native
ctest --test-dir build -C Debug -R '^(ViewportTraversal|SurfaceTilePrefix)$' --output-on-failure
```

The remaining terrain-body draw-path audit, underground/statistics paths,
view-selection rules, panel callbacks and scheduled publication still gate
phase23. These components are not invoked by arbitrary replacement UI paints,
and this change does not newly enable a scheduler phase.

The subsequent `surface-sprites.md` increment audits the surface draw-path
simulation effects and composes its numeric overlays. Remaining view selection,
callbacks and publication are still separate gates.
