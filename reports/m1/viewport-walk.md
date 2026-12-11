# Original viewport traversal: evidence boundary

The surface redraw roots are00431D76 (small),00430FC2 (medium) and0042FC8C
(large). Their tile callbacks are00431EC7,00431120 and004303B7. All three walk
the first half of the map along diagonals x+y=0..127, then the remaining
diagonals x+y=128..254. Within each diagonal x increases and y decreases.
The outer horizontal comparison is strict on both edges and uses the full
integer horizontal position before passing its low word to the tile callback.

| Zoom | Left adjustment | Top adjustment | Bottom adjustment | Horizontal tile step | Diagonal vertical step |
| --- | --- | --- | --- | --- | --- |
| Small | -24 | -8 | +16 | 8 | 2 |
| Medium | -48 | -16 | +32 | 16 | 4 |
| Large | -128 | -32 | +220 | 32 | 8 |

The right edge remains unchanged. Initial screen coordinates come from signed
words004B3918/004B391C. The medium root additionally calls0044890D after every
diagonal, including the last; its current body is an immediate return.

`tools/probe_win32_viewport_walk.py` executes the three roots through return.
Its explicit boundaries replace the unused current-view getter, record the
four tile arguments without executing the tile function, and return from the
medium no-op. It captures adjusted clipping, visit order and no-op count.
This is an outer traversal oracle, not a marker visibility or RNG oracle.

On the pinned PE SHA256
`4aa2e3a2c11cea2ceb0a2475042623bdcddbbc631d4fc874bf51fadb4fd58ff0`,
nine origin/clip profiles across three zooms and four memory fills produce108
cases, each executed twice. All repeats and fill variants agree:236 distinct
root instructions and combined FNV1a `E676986D`. Wide-clip cases visit all16384
tiles once, sorted by `(x+y,x)`; medium makes255 no-op calls per redraw.
The narrow profile visits14305/9065/5448 tiles at small/medium/large zoom.
Equal initial clip edges still admit tiles after the original left adjustment;
they must not be preclassified as an empty viewport.
Two wide profiles at signed-word extreme origins admit actual overflowing
screen coordinates; another profile exercises signed32 clip-adjustment wrap.

References are ignored under `work/m1/viewport-walk-native`. Independent review
checked the root disassembly, callback ABI and tile early-return statements.
It found an output-file symlink containment gap; each resolved output target is
now checked against `work/m1` before writing. Python compilation and whitespace
checks pass.

`sim/ViewportTraversal.cpp` now implements the surface outer walk. Its27 C++
profile fingerprints match the native packets, including the expanded wrap
cases. It stages adjusted clipping, visits and the medium no-op count, rejects
zoom outside0..2 without changing output, and retains full-width horizontal
comparison before word conversion. No RNG or city access occurs in this walk.
The adjacent tile prefix is documented in `surface-tile-prefix.md`.

```powershell
python tools/probe_win32_viewport_walk.py --exe work/win95/simdemo.exe --out work/m1/viewport-walk-native
```

The tile callbacks can return before0044012B dispatches XTXT. The inspected
surface paths first handle edge-wall vertical culling, choose altitude from
the low or high ALTM field according to terrain, and then return above the
adjusted top edge for building IDs below112. Marker dispatch is at the shared
tail after terrain/building drawing. Replacing these paths with an unconditional
visit of every nonzero XTXT would change which entity/marker helpers run.

The tile prefix now preserves those early returns and ordered wall requests.
Reached draw leaves still need an audit before composing the existing entity
and special-marker helpers.
Underground0042ED02 and statistics0042F64F select different paths and remain
separate audit work. Phase23 remains unsupported until the view-selection,
visibility, callback and publication contracts are complete.
