# Combined initial utility pass:004292BA

The complete native function now has four repeated original-executable references
in `work/m1/initial-utilities-native`. This extends M1-07 initialization evidence;
it does not complete M1-07, establish a scratch default, or implement a session.

Target SHA-256:
`4aa2e3a2c11cea2ceb0a2475042623bdcddbbc631d4fc874bf51fadb4fd58ff0`.
All193 instructions/674 bytes of the cached004292BA listing match the PE.
Native power, water, queue, terrain arithmetic and CRT draws execute in full.
Only0047F4AB is adapted to return an explicit CRT TLS pointer, as in the existing
power oracle. The original no-op yield RET is executed. Instruction ranges,
callee bindings, bounded writes, instruction budget and balanced return stack
are checked. Each fixture executes twice and compares scalars and every output
byte before publication.

## Exact order and fields

1. Clear word004B50D8, then count tiles whose XTXT byte is FA and whose XBLD ID
   is1D..2B,3F..46,4B,4C,5D..60. These are per-tile marker checks; no footprint
   query or anchor counting is involved. A missing XTXT has an explicit native
   allocator-zero contract, unlike uninitialized statistics/scratch buffers.
2. Clear dwords004B11A0,004B11A4,004B1200. Their broader consumer meanings remain
   unresolved; this pass establishes their exact reset, not invented units.
3. Execute power00458117 through00402784, then water00454F2E through00401D11.
   Water uses the supplied loaded signed16 F4 building count. Neither this
   function nor either utility helper recounts buildings.
4. Clear word004B1FB4 and execute the recovered terrain-support accumulation
   from00429351. It adds to the explicit shared scratch seed and can set08 in
   XBIT after water has finished clearing its traversal marks. Those08 bits are
   valid post-initialization output, not failed water cleanup.
5. Clear word004D0540, dword004B3000, and word004B1FA8. If signed32 bond count
   004B50E8 is positive, add that many signed16 records starting004B2AF0 into
   dword004B3000. The reconstruction's validated limit remains50 records;
   unchecked native overread behavior is not an approved input domain.

The chunk reader004273D9 subsequently calls recount0042969C, graph maxima
00428D50 and label initialization/normalization. Availability refresh occurs
later in the outer file-open path. This oracle does not execute those stages.
Graph/label input normalization already implemented in SimulationState remains
distinct from proving the complete initializer's publication order.

## Fixtures and packing

```powershell
python tools/probe_win32_initial_utilities.py --exe work/win95/simdemo.exe --out work/m1/initial-utilities-native
```

Inputs include six explicit tile planes, all32768 scratch bytes, loaded building
counts and signed bond records. Variant0 has no sources and no bonds;1 has an
additional coal plant;2 omits that plant;3 replaces it with wind/solar and enables
policy10000. Variants1..3 also include all byte building IDs with mixed XTXT
markers, so the other plants in that row remain eligible. Variant2 therefore
does **not** represent an entirely unpowered city. Every variant has an explicit
patterned scratch seed; none is designated as a canonical startup policy.

The fixture digest covers planes in the declared PLANES order, scratch, counts,
and signed16 bonds. It excludes the configuration recorded separately in the
manifest: weatherB6, weatherC15, waterLevel4, CRT seed1, rotation equal to variant,
and policy10000 only for variant3. This scope is explicit rather than claiming
the digest alone identifies every environment input.

Output packs the manifest's scalar/address-width sequence, CRT seed as uint32,
all32768 scratch bytes and all16384 XBIT bytes, little-endian for scalar values.
No C++ struct padding participates. Scalar sequence:
004B50D8:u16;004B11A0/u32;004B11A4/u32;004B1200/u32;
004B1FB0/u32;004B3650/u32;004B1FAC/u32;004B50B8/u32;
004B3FDC/u16;004B1FB4/u16;004D0540/u16;004B3000/u32;004B1FA8/u16.

| Variant | Power capacity | Water supply | Active tiles | Marker tiles | Bond sum | CRT draws | Output FNV-1a32 |
|---|---:|---:|---:|---:|---:|---:|---|
|0|0|0|0|0|0|0|D89EAA6D|
|1|1252|157|284|18|5|2|C70EA86F|
|2|1212|157|284|18|5|2|4EEFA206|
|3|1238|157|284|18|0|4|FBA52EF9|

All water predicates are1. In variant1 the loaded F4 count is4, but a later
recount would find only two eligible F4 tiles; recounting before water would
incorrectly change its threshold. The full-plane hash also covers post-water
terrain flags, signed16 scratch wrapping, untouched scratch cells and CRT state.
These are synthetic equivalent-input pass references, not a full demo-city
load capture or evidence that multi-year simulation is implemented.

Independent research review found no execution or field-width defect after
clarifying digest scope and mixed-marker coverage. Native assets and captures
remain ignored local evidence.

## Reconstruction and verification

`InitializeUtilityState` stages city, typed state, scratch and random streams;
only after success does it publish XBIT, derived metadata, scratch and RNG.
UtilityState is optional until initialized. It owns the new utility/counter
outputs; the water predicate and bond aggregate retain their existing owners.
No recount runs here, and no scratch default is inferred. Missing XTXT follows
its explicit allocator-zero contract. The first C++ test build failed because
the API did not exist; all four native hashes passed after implementation.
An undefined solar divisor after tentative wind work, and a bond count above50,
both leave the prior published state intact. Independent implementation review
found no actionable issues. All21 Debug and Release CTests pass; InitialUtilities
also passes in the asset-free configuration.

Five pre-capture publication controls reject an unsupported executable, output
outside work/m1, and executable aliases at JSON/first/later binary targets.
Sources remained byte-identical. All four binary lengths/hashes and fixture
input digests were freshly recomputed from the published artifacts.
