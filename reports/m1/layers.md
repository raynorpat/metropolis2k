# Map-layer mapping and lifetime recovery (M1-09 in progress)

The128-,64- and32-cell coordinate mappings and shared scratch storage are now
implemented. Native smoothing references establish source/destination separation.
Complete phase lifecycle wiring, optional-layer absence and canonical scratch
initialization still require the remaining M1-09 work; this is not a completed
statistics subsystem.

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

The coarse pointer strides establish storage shape and orientation. The conversions
and fixed views below use additional native coordinate/consumer evidence. Neither
an absence default nor scratch zeroing follows from allocator strides; the
additive scratch reads remain described in `state-initialization.md`.

The full Debug and Release suites pass17 CTests, and the tile helper also passes
in the asset-free configuration. Independent review of this helper and its catalog
integration found no actionable coordinate or bounds issue. No whole-M1-09
completion or approved scratch default is claimed by these results.

## Coarse coordinates and fixed scratch ownership

`StatisticsIndex` checks64-cell coordinates and returns x*64+y; `CoverageIndex`
checks32-cell coordinates and returns x*32+y. `TileToStatisticsIndex` and
`TileToCoverageIndex` validate0..127 before dividing each tile coordinate by2
or4. This preserves positive-domain native truncation without allowing negative
coordinates to round into the map. No edge wrapping, clamping or interpolation
is implied. These are containing-cell conversions, not a universal sampling rule:
land value separately samples tile(2*x,2*y) and sometimes its diagonal neighbour.
The station-source query now uses the shared coverage conversion, retaining its
stricter1..126 source eligibility.

The native allocator makes ONE0x8000-byte signed16 scratch allocation and128
row pointers at004B52F8 with256-byte strides.004B5378 is not another allocation:
it is entry32 of that same pointer table. Consequently these fixed views overlap:

| View | Logical coordinates | Physical signed16 offset |
| --- | --- | --- |
| Full128 |0..127 each|x*128+y|
| Coarse64 |0..63 each|x*128+y|
| Primary32 |0..31 each|x*128+y|
| Secondary32 |0..31 each|(x+32)*128+y|

`StatisticsScratch` owns that complete allocation, preserving signed16 values and
all unused cells. Checked reads/writes use the physical stride, not the logical
view width. Invalid coordinates/views reject without mutation. Its constructor
requires a complete explicit seed and copies it; it has no default constructor
or silent zero initialization policy. This preserves the already-observed native
heap-residue dependency for an explicit initialization decision. It does not
make a particular seed canonical or initialize missing saved statistics chunks.

## Native layout and buffering reference

```powershell
python tools/probe_win32_map_layers.py --exe work/win95/simdemo.exe --out work/m1/map-layer-native
```

The probe executes allocator row setup00425575..004256B0 and signed coordinate
conversion0045B189..0045B19E twice with no calls or substitutions. The former
supplies640 row bindings across ten scratch/state/statistics allocations. The
latter supplies each coordinate's half and quarter; their Cartesian product
covers16384 tile pairs. FNV-1a547129C5 packs each resulting64-cell and32-cell
flat offset as little-endian16, x outer/y inner. FNV-1a234EF9C5 packs22528
scratch offsets as little-endian16 in the four-view order above. View extents
are explicit source-derived contracts; the probe does not independently discover
those extents from allocator strides. The two code blocks'78 instructions
(336 bytes) are included in the verified listings.

C++ tests first failed against unavailable conversion/read stubs, then matched
both independent native-derived hashes. Literal asymmetric/corner/coarse-boundary
cases verify rounding and axes. Rejected writes precede the full scratch hash,
so the hash also protects their no-mutation contract. Cross-view writes verify
Primary32/Coarse64 sharing and Secondary32's distinct row32 offset, including
signed16 extremes and preservation of caller-owned seed data.

The same probe executes native pollution smoothing0045AE97..0045AF55 and crime
smoothing0045B9E4..0045BAA0 on eight asymmetric impulses, with separate output
allocations. Pollution's externally derived divisor base is supplied as4.
Each repeated native run performs20224 signed16 source samples and4096 output
byte writes, leaves the full scratch unchanged, and changes only bounded stack,
output and aggregate locations. The output FNV hashes are9AD37526 (pollution)
and0C1B264C (crime). This establishes buffering for these isolated loops, not
complete pass arithmetic or loaded-city output equivalence.

An explicitly labelled counterfactual reruns the original arithmetic while
copying each result byte back into its source word before later samples. This
incorrect in-place interpretation differs in29 pollution cells (hash2D38CECC)
and50 crime cells (397CF543). That feedback is a diagnostic substitution, never
represented as an unmodified native observation. These references are retained
for the future C++ pass tests; no smoothing algorithm is implemented in MapLayers.

## Shared-pass dependency ledger

The following static relationships come from0045AD35, whose952 instructions
(3442 bytes) were freshly matched to the pinned PE. They describe order within
one combined refresh, not independently reorderable passes or complete formulas.

| Stage / output | Inputs and lifetime |
| --- | --- |
| Pollution scratch Coarse64 | Every cell assigned from prior XPLT, current XTRF and a2x2 XBLD sample before smoothing. It does not accumulate last month's scratch. |
| XPLT64 | Buffered neighbourhood reads from that scratch; writes the separate byte plane. Old XPLT is no longer used after scratch production. |
| Building/terrain scratch | Building tiles first selectively seed Full128 cells to40; other cells retain prior values. Tile contributions then add into Primary32 and Secondary32. Those views can contain the just-produced pollution scratch and selectively seeded values. |
| XVAL64 | Reads the stable accumulated scratch, newly written XPLT, prior XCRM, and prior XPOP; writes only XVAL and its total during this stage. Industrial samples mix a Secondary32 centre/within-row neighbours with Primary32 adjacent rows. A generic isolated secondary-grid convolution would change that native behaviour. |
| XPLC32 / XFIR32 | Both planes and Primary32 scratch are cleared before the interior facility scan. Station contributions modify each coverage plane in place through the bounded stencil; policy zone contributions also occur in that scan. |
| XPOP32 | Primary32 accumulates zone/facility density weights, then each cell produces new XPOP. The old XPOP cell is read before replacement for the corresponding XROG update. These are native map-density units, not asserted physical people counts. |
| XROG32 | Each cell reads its old value and the old/new density difference, then updates in place. Its old cell is never treated as a separate scratch buffer. |
| Crime scratch Coarse64 | After density/coverage, every cell is assigned from new XPOP, XVAL, XPLC and policy inputs, or zeroed when its native XBIT gate fails. This overwrites the earlier scratch view only after its consumers finish. |
| XCRM64 | Buffered neighbourhood reads from the crime scratch; writes separate XCRM and its aggregate. |
| XTRF64 | This combined refresh reads traffic only. Scheduled00449DD0 later decays each traffic byte in place and sums the results. Transport-route mutation and its eligibility/order remain the traffic tasks. |

The native stencil clips outside0..31 rather than wrapping. The coarse64
smoothing clips neighbour reads outside0..63; source and destination axes remain
first-coordinate rows. These bounds do not imply that all passes sample the
same tile positions or that a loaded missing plane may be replaced with zeros.
Initial004292BA also adds into Primary32/Secondary32 before any combined refresh;
its seed remains explicit, as recorded in `state-initialization.md`.

Debug and Release each pass all17 CTests. Asset-free MapLayers and catalog tests
also pass. Independent review found no actionable defect in the accessors,
reference probes or scope of the buffering observations. Remaining M1-09 work
includes wiring the complete phase lifetime into actual passes, C++ buffered-pass
references, optional-layer absence contracts and the canonical startup policy.

## Complete phase2 lifetime wiring

Statistics.cpp now implements the full shared lifetime ledger above, with
Coverage.cpp retaining native source/policy ordering. Complete native scalar,
scratch and plane outputs match37 single-pass inputs and two successive
refreshes, including the industrial mixed views. A scratch-only input changes
retained full scratch but leaves all final phase2 maps identical, establishing
that substage overwrite boundary without approving a general startup default.
The session requires explicit scratch and rejects missing uninitialized planes.
Canonical startup before a loaded phase10 and remaining pass lifetimes keep the
whole M1-09 gate open.
