# Growth building mutation primitives

BuildingMutation implements original0042B1FD renewal,0042BF8F abandonment/
subdivision and0042B630 F7 conversion. Nested operations use the actual port of
00435488, retaining its building-versus-sector count distinction. These helpers
perform no collision eligibility check, population recomputation, dirty redraw or
extra random draw. Their caller's selection and later census remain separate.

## Renewal and footprint writes

Class1 residential selection reads XVAL at the original half-resolution coordinate.
The band is `min(value>>6,2)`. One CRT draw's low two bits choose within its group
of four from base1. This branch never divides by the variant table. Other class/
sector combinations consume one CRT draw, divide its nonnegative value by the
signed16 variant count and add the signed16 base, narrowing to the replacement
word. The82-byte block at004CF3E6 contains overlapping21-word base and variant
views: base20 and variant0 are the same word. The new original provider verifies
SHA256 bb738b0588821ba9a5f6de019b2379cc988da35bd9355d742954c12be0be9a1a.
Values remain in ignored generated assets; the catalog's existing corner provider
supplies the low bytes of four16-bit entries for each rotation.

Class1 replaces a single tile, ORs XZON withF0 and XBIT withE0 if coordinates are
valid. Nonresidential out-of-grid cells are successful no-ops after the draw and
division. Residential XVAL access precedes the writer; missing/out-of-domain XVAL
is rejected rather than emulating an unsafe native read.

For classes2..4, `h=class/2`. The draw, division and replacement calculation
precede the bounds check. A reached footprint requires both anchor coordinates
in inclusive range `[2,126-h]`. It writes `[x,x+h] × [y-h,y]` in X-major order:
classes2/3 both write2×2, class4 writes3×3. Every tile first passes through the
count-aware writer using its current zone, then clears only the XZON high nibble
and ORs XBIT withE0. The four rotated anchor bytes overwrite the corner high bits,
preserving existing low zone bits. No footprint-wide occupant rejection is added.

A zero variant count rejects even when the eventual footprint would be off-edge,
because native IDIV occurs first. Conversely an invalid replacement count index
does not reject an off-edge no-op: the writer never runs. Zone7 accepts any signed
replacement word through its sector switch, while other zones require0..255.

## Abandonment and F7 conversion

Abandonment uses sector4 renewal. A zero split argument retains the requested
class. A nonzero32-bit argument follows these source paths:

| Class | Ordered work |
| --- | --- |
| 1 | One class1 renewal |
| 2 | Three class1 cells at(x,y),(x+1,y),(x+1,y-1), then class1 at(x,y-1) |
| 3 | One class2 renewal |
| 4 | Eight ordered perimeter class1 renewals, one shared jitter draw, then class3 at x+bit0,y-bit1 |

The class4 route consumes ten draws. Earlier in-bounds perimeter mutations still
commit when the last footprint is an edge no-op. Signed-short coordinate additions
wrap between nested calls. Unrecognized classes return before any resource or RNG
use, matching the original. Noncanonical nonzero split words follow the same path.

F7 conversion accepts anchors1..126 on both axes. It writes four F7 tiles at
`[x,x+1] × [y-1,y]`. It calls the count writer while the old zone is intact, then
clears both XZON nibbles, ORs XBIT withE0, and sets the four rotated anchors.
It consumes no random draw. Invalid coordinates are no-ops before corner access.

Each public mutation uses private city/state/random owners and publishes only
after the complete selected path succeeds. Missing actually-used resources,
invalid class/sector or rotation, zero divisors and unverified replacement indices
reject atomically. Tests include rejection after a legal first zone7 write and an
illegal second ordinary-zone write, and after private subdivision work reaches
missing final anchors. Game/feedback streams and the read-only XVAL plane remain
unchanged.

## Native comparison and review

probe_win32_growth_buildings.py executes the original routines, nested renewal,
actual count-aware writer and CRT. Only CRT TLS access supplies a scratch pointer.
The executable is pinned to the parent growth report's SHA256. Mode-specific code
ranges and verified call thunks constrain execution. Write guards permit only
callee stack, the source's by-value coordinate argument words, XBLD/XBIT/XZON,
building/sector counters and CRT state. Return/stack balance and unchanged XVAL
are checked. The output packet contains all three16384-byte planes, all256 raw
building words,16 sector words and the CRT state; no original payload is committed.

The1112 profiles repeat with four stack fills, reaching618 distinct instructions
and3884 actual tile-writer calls per complete matrix. Coverage includes class/
sector/rotation combinations, land bands and clamp boundaries, edge no-ops,
signed-coordinate subdivision, count wrapping, noncanonical split words and all
four jitter outcomes. Nonuniform XVAL and varied residential centers distinguish
fixed-cell, transposed, stride and neighbour lookup errors. Six selected CRT seeds
make every pairwise perimeter-order swap observable despite the final overwrite.

Fifteen synthetic validation/resource controls run without assets. The native
matrix checks the providers against an independent configured-build expectation,
so a missing provider in an asset-enabled build fails instead of skipping. An
array-length static assertion rejects stale fixtures before indexing.

Fresh-context Astra design review clarified division-before-bounds and native
count semantics. Separate code/reference reviews found uniform-XVAL, correlated
seed and provider-skip test gaps. Corrected fixtures and configuration checks
address them; independent replay confirmed the new cases and order discrimination.
No production mismatch was found in either review.

Full Debug/Release builds pass all87 CTests (155.10s/37.64s). After the final
mechanical F7 API naming change, focused Debug, Release and asset-free checks
also pass. All15 validation controls and the configured-provider assertions run
asset-free; only its native matrix is intentionally omitted. The two resource
suites pass62 Python tests, and the extractor produces37 verified tables. Native
regeneration matches the checked-in fixture exactly; Python compilation and
whitespace checks pass.

## Remaining work

These primitives do not implement promotion/expansion0042B8C7, candidate weighting,
maintenance decline or the full staggered scan. Their complete source-ordered
composition and caller scratch inputs remain required before enabling growth3..18
and migrating the live document. Full-M1 long-run and live acceptance remain open.
