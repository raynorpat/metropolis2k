# Entity-marker redraw compatibility

`UpdateEntitySprite` implements numeric00442FDF and all reached sprite helpers:
0044342D,00443541,0044406D,00444677 and0044477C. This is a dependency of scheduled
phase23 compatibility, not entity movement, disaster execution, viewport
traversal or raster parity. The caller supplies the reached XTXT record index,
view and graphics inputs. A normal presentation repaint must not call this
simulation/RNG compatibility boundary independently.

The verified boundary accepts coordinates0..127, record0..39, selected XTHG
type0..16, zoom0..2 and reached lookup indices within the declared table fields.
A markerC9..F0 selects record marker-C9 at the sole0044012B callsite. The receiver
and global current view are the same there;0044342D re-fetches that global view.
The API models this equality rather than claiming parity for arbitrary unrelated
receiver/global-view pairs. Graphics tables and dimensions are explicit inputs;
original rule-table sourcing is now provided in [entity-sprite-tables.md](entity-sprite-tables.md).
Original dimensions now come from decoded banks via [sprite-metrics.md](sprite-metrics.md).
Complete scheduled traversal/publication remains open.

## Guards, owners and requests

The signed minimum-zoom test precedes stale-marker detection. If the selected
record's anchor bytes3/4 differ from the reached coordinate, XTXT is cleared,
except for types10/11. This exemption permits their multi-cell overlays. A
minimum-zoom rejection leaves the marker unchanged. Missing XTXT is rejected
only when that stale branch would write it; no layer or contents are invented.
XTHG is retained raw and only the selected12-byte record is read.

|Reached types|Numeric behavior|
|---|---|
|1/2/3|Direction frame and raw low16 flip; underground suppresses the requests|
|6|Phase offset plus one feedback(2) draw, including underground mode|
|16|Flip is phase>3; shares the ordinary position path|
|0/4/9|Default direction; type9 nonzero byte2 selects fixed frame379 and animation low bit; underground suppresses|
|7/8/14|Static frame and ground-height positioning; no feedback/CRT draw|
|10/11|Shared004D1CE0 enabled path; building/bridge route lookup, alternate direction and fixed large-zoom sprite positioning|
|12/13|No pixel requests after the common guards|
|15|One CRT modulo3 frame draw and one independent CRT flip draw; underground suppresses|
|5|Up to15 articulated parts, shadow then sprite; optional CRT body-frame draw and raw shadow-mode update|

Record bytes5/6/7 supply height and pixel-offset numerators. Reached direction
and train lookup indices are checked, never clamped. Signed division truncates
toward zero; screen/part coordinates and intermediate sprite words wrap at16
bits explicitly. Raw low16 flip values are retained, including non-Boolean
values. Type5 changes the graphics shadow-mode DWORD to building<71; other
paths retain the incoming raw value. General shadows use the distinct building
threshold70. Sprite and shadow request order matches the original calls.

All fallible work stages RNG, shadow mode and the fixed30-request output.
Failure preserves every owner/effect, including a frame-selection draw before a
missing-metrics failure or articulated parts emitted before a bad body frame.
The stale marker branch succeeds immediately after its one cell clear. Game RNG,
other map planes, XTHG and graphics tables/metrics remain unchanged. Suppressed
and stale paths do not reject unused direction or dimension inputs. The
articulated helper can emit requests without a dimensions bank because its
numeric code never reads those dimensions. Its body frame1500 is explicitly
tested; the probe does not confuse the fixture metric-bank size with the request
ID domain. `trainDrawEnabled` is a scoped use of raw004D1CE0, not an independent
train preference; the original flag also gates other infrastructure drawing.

## Original evidence

`tools/probe_win32_entity_sprite.py` executes the original dispatcher and reached
numeric callees continuously, including their post-return/case blocks. Original
CRT00479D15 and feedback0046F51F execute. The only adapters supply a private CRT
TLS pointer and record final sprite00471B67/shadow00471E2A backend requests with
return0. They supply no random values, map mutations, frame formulas or part
geometry. Source identity is pinned to PE SHA-256
`4aa2e3a2c11cea2ceb0a2475042623bdcddbbc631d4fc874bf51fadb4fd58ff0`.

There are333 profiles at four stack fills with exact repeats:1332 repeated cases,
924 distinct native instructions, combined FNV1a `EA336815`. A6373-byte entry
packet reads actual arguments/environment/tile/record/RNG inputs,319 bytes of
explicit synthetic graphics-rule data and6000 bytes of compact sprite metrics.
The346-byte output packs CRT4, feedback4, shadow-mode4, XTXT1, CRTcount1,
feedbackCount1, requestCount1 and thirty11-byte request slots. C++ independently
constructs every entry fingerprint before comparing all output fingerprints.
No original asset values or runtime reference packets are required for the C++
test; synthetic graphics inputs are fixture data, not claimed original assets.

Coverage includes all17 types and guards, signed minimum zoom, stale/matching
anchors and the train exemption, mixed flags, raw modes/flips, signed origins,
zero/FFFF dimensions, truncating negative divisions,30-request ordering, phase
3/4 and nonzero byte2 boundaries, a negative base rescued by zoom, all24 train
orientation rows and eight alternatives, both train route thresholds, and all
three type15 frames crossed with both flips. The train adjustment004435C7 is
executed. Guards check code/write ranges, original backend callsites/thunks,
nonvolatile registers and stack restoration. A negative control removed the
in-memory feedback call at0044310F: case97 changed `B8F5A27F` to `93748325` and
feedback draw count1 to0. The PE file was not modified. References stay ignored
under `work/m1/entity-sprite-native`.

```powershell
python tools/probe_win32_entity_sprite.py --exe work/win95/simdemo.exe --out work/m1/entity-sprite-native
ctest --test-dir build -C Debug -R '^(EntitySprite|MarkerSprite)$' --output-on-failure
```

All48 CTests pass in Debug and Release. Asset-free EntitySprite and MarkerSprite
run all native comparisons and rejection checks. Fresh-context review on the
same tier independently replayed all1332 captures and matched the C++ entry/
output fingerprints. Review found a C++17 unsigned intermediate, a fixture-only
request bound and coverage gaps in frame/flip and train-route branches. These
were corrected; reconciliation found no remaining issue within this contract.

The original319-byte rule provider and a second1332-case corpus using actual
PE rules are now verified in [entity-sprite-tables.md](entity-sprite-tables.md).
Synthetic-rule comparisons remain the broad branch gate. Original sprite metrics are now supplied in [sprite-metrics.md](sprite-metrics.md);
scheduled traversal/publication remains open.
