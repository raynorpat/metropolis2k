# Bridge removal span body

UpdateBridgeRemovalSpan implements complete native0044A706 through exclusive
0044AAA4, before the parent advances its chain coordinates. It composes actual
tile-dirty/entity expansion, building writer/count updates and sprite dirty
geometry. Parent admission/traversal, endpoint terrain continuations, raster
prepare/cleanup, sound, wait and common redraw remain open for full chains.

## Order and ownership

The parent supplies cached size1/2, size2 classifier13..16 and receiver zoom.
Size1 ignores classifier. Each span first dirties its root. Only size2 with
classifier13/14 dirties the other corners, in order(x,y+1),(x+1,y+1),(x+1,y).
Those dirty calls all precede drawing and mutation. Classifier15/16 skips those
three dirty calls but still removes the same four corners.

For animation, one CRT choice selects sprite392+500*cachedZoom+(draw&3). Screen
position uses cached receiver scales, current origin offsets and the root ALTM
water-height bits5..9 unconditionally, regardless of XBIT04. Root ground height
and other corner heights do not replace that sample. A second CRT draw selects
the root flip. The root writer then sets XBLD0 and updates its count channel
before XZON&0F and XBIT&FD. There is no footprint metadata cleanup here.

Size2 then emits three more sprites at(sx+stepX,sy-stepY),(sx+2*stepX,sy),
(sx+stepX,sy+stepY). They reuse the chosen sprite and root projection; each
consumes one CRT flip draw. Only after these sprites do the three remaining
writers/masks execute. Animated sizes1/2 therefore consume2/5 CRT draws.
Clipped secondary corners still produce all their sprite and writer intents.
Each sprite dirty calculation rereads metric height, uses live active zoom for
width, wraps rectangle endpoints to signed words and performs four independent
min/max comparisons. It has no dirty-top sentinel special case.

TileDirty, Sprite, InvalidateActive and TileWrite effects preserve native order.
TileWrite is an already-executed numeric effect, not an instruction to mutate
again. Sprite requests contain final geometry; adapters must not repeat draws.
No Present or timer callback occurs inside this span body. The environments and
metrics are snapshots of the owners current for this uninterrupted numeric body.

City planes, counts, random/runtime and prior effects publish together only
after success. Publication touches XBLD/XBIT/XZON and both count channels,
preserving all other city/state owners and their storage identities. Missing
reached XTXT/entity tables/metrics, bad dirty geometry or invalid input leaves
public state untouched. Receiver zoom0..2 and owned root ALTM are required only
for animation. Unanimated isolated-body entries retain signed-word wrap and
writer/dirty clipping. Such synthetic inputs do not prove parent admission.

## Native evidence

tools/probe_win32_bridge_removal_span.py verifies executable SHA256
`4aa2e3a2c11cea2ceb0a2475042623bdcddbbc631d4fc874bf51fadb4fd58ff0`.
It enters actual0044A706 with explicitly bound frame locals, including DI's
cached classifier, and stops before0044AAA4 coordinate advance. Real0042E439,
00443C05,00435488,479D15 and0044C28C execute. Active view, graphics and
invalidation are explicit adapters; CRT TLS is adapted and UnionRect invokes
host USER32. Synthetic terrain/entity rules and metrics are supplied identically
to native and C++. No original table data is embedded or new table extracted.

All770 profiles repeat under four stack/register fills. Code and writes are
guarded, EBP/ESP remain at the bound frame, and complete packets contain all
three mutable planes, both count arrays, dirty rectangle/diagonal bounds, CRT,
sprite requests and ordered call/invalidation events. Literal packets
remain ignored under work/m1/bridge-removal-span; tracked references
are hashes. This is evidence for the admitted body, not the whole removal root.
The capture observes849 distinct instructions. Generator checks pin all four
sprite offsets, both middle flip values, draw/write/dirty counts, root-write
interleaving and live-entity invalidations.

The first720 synthetic cached-frame profiles vary sizes, classifiers, cached/
live zooms, animation, clipping/origins, flags, markers, count channels and seeds.
The next32 edge profiles include28 outside roots and four at(127,127). Profile
752 combines clipped secondary corners, zoom mismatch, wrapped origins and
initial dirty.top==-1000. Profile753 gives an asymmetric root a distinct water
height. Profiles754..769 exercise live entity kinds1..16, including repeated
length adjustments and two active invalidations from one tile-dirty call.

Fresh-context gpt-6.2-astra/high design/code/reference review identified fixture
gaps in uniform heights, random-selector/flip coverage, inactive entities and
empty prior effects. Distinct root height, varied deterministic seeds, live
entities and nonempty failure snapshots address them. A second code review
identified the retry coordinate and a zero-background collateral-clear gap;
the retry now uses its actual root and a nonzero adjacent tile is preserved.
Independent reference review found no remaining substantive issues in the
expanded corpus, fixture equivalence or packet encoding. The initial integration
test failed before the implementation header existed. Full packet comparisons
are supplemented by invalid-input, late-failure, nullable-owner, identity and
utility-bit preservation controls. No scheduled phase has been enabled.

Full Debug/Release builds pass. All100 CTests pass in both configurations
(345.75s Debug,43.59s Release). The final asset-free BridgeRemovalSpan run passes
all770 native packet comparisons and public controls in2.40s.
