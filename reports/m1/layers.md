# Map-layer mapping and lifetime recovery (M1-09 in progress)

The128-tile coordinate mapping is now recovered and implemented. Coarse-cell
conversion rules, buffered/in-place dependencies and scratch initialization still
require the remaining M1-09 evidence; this is not a completed layer subsystem.

The target identity is the pinned Win95 executable recorded in `oracle.md`.
Allocator00425120 builds byte-plane row pointers as allocation base plus128 times
the first coordinate. ALTM uses256-byte row strides for128 native16-bit elements.
The original load capture at `work/m1/runtime-load-13/chunks-loaded` preserves both
global pointer arrays and the underlying plane allocations.

Fresh verification matched1280 row bindings across15 planes against their captured
allocation bases, after checking the executable and global-snapshot hashes:

| Planes | Rows per plane | Native byte stride |
| --- | ---: | ---: |
| ALTM |128|256|
| XBLD, XZON, XTER, XUND, XTXT, XBIT |128|128|
| XTRF, XPLT, XVAL, XCRM |64|64|
| XPLC, XFIR, XPOP, XROG |32|32|

The retained byte planes preserve file order, and `CityFile` explicitly decodes
ALTM words in that same element order. The renderer already uses `x*128+y`.
Therefore native first-coordinate/row and second-coordinate/element accesses map
directly to `CityModel` using that index; no transpose or changed rendering is
needed. The source comment now states that concrete order instead of relying on
an ambiguous row-major convention.

`TileIndex(x,y)` exposes this128-tile mapping with a checked optional result.
It rejects each coordinate outside0..127 before any multiplication or unsigned
conversion. The catalog origin query uses it for the initial tile and every
candidate marker read. Test fixtures use independently specified native offsets,
not the production helper, to avoid making a transpose self-consistent.

The focused test first failed against the unavailable stub, then passed. Distinct
impulses at(5,17)/(17,5), (63,64)/(64,63), all four map corners and invalid signed
extremes verify axes and bounds. The catalog's3880 native-reference cases provide
additional integration evidence for using those coordinates with XBLD/XZON.

The coarse pointer strides above establish storage shape and orientation, not the
tile-to-coarse rounding or sampling policy. No coarse converter, previous-phase
buffer, absence default or scratch zeroing is inferred from allocator strides.
Those conversions and storage lifetimes remain the next M1-09 work, including the
previously observed additive scratch reads described in `state-initialization.md`.

The full Debug and Release suites pass17 CTests, and the tile helper also passes
in the asset-free configuration. Independent review of this helper and its catalog
integration found no actionable coordinate or bounds issue. No whole-M1-09
completion or approved scratch default is claimed by these results.
