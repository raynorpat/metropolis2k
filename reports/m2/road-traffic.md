# Road traffic in the surface view

A live review found static roads even when the Traffic data map showed
congestion. The surface painter stopped after drawing each road. The
palette animation was running, but the road surface lacked the indexed
pixels that produce the passing cars.

## Evidence

The supplied Win95 demo's three tile painters at 00431EC7, 00431120
and 004303B7 read XTRF at (x / 2, y / 2) after drawing transport.
This uses the original city coordinates for the statistics sample. The
displayed tile orientation determines the shape of the overlay. The
two adjacent highway variants alternate along the display axis.

| Tile group | Light traffic begins | Heavy traffic begins |
| --- | ---: | ---: |
| Ordinary road and supported crossings | 86 | 171 |
| 73–80 and supported 2 by 2 structures | 29 | 57 |

The shape table at 004CF5B3 and heavy variant table at 004CF620
select sprite offsets relative to 399, 899 and 1399. Small zoom has
only the 27 light variants in SMALLMED.DAT. The reconstruction uses
those at high density too. Medium and large have 50 variants each.
The native 00471CFE dispatcher reaches 0047254E for the unclipped,
unmirrored case. The traffic blit only changes road pixels with
destination index 161. Ordinary sprite blits retain their original
transparency and clipping rules.

[Palette cycling](palette-cycling.md) shifts the three eight-color
bands every 200 ms. Indices 171–178 and 187–194 contain blue and
gray. Indices 179–186 contain black and gray. The smallest road
sprites use dark traffic. Look at medium or large zoom on busy
roads, for example around (66, 80) in the saved city. Return to
surface mode and clear any data layer first. Vehicles on these roads
require no XTHG slots, simulation ticks or random draws.

## Regression checks

MapRenderer compares the supplied map with a copy whose XTRF is zero.
The pre-fix render had no moving road pixels. The test checks that each
changed pixel covers road color 161 and that car pixels both appear and
disappear after two palette beats. Two beats expose motion even where
reduced sprites use every second index. These are changed pixel counts
for the 1024 by 768 test viewport, not vehicle counts.

| Zoom | Entered | Left | Initially blue |
| --- | ---: | ---: | ---: |
| Small | 309 | 302 | 0 |
| Medium | 555 | 539 | 532 |
| Large | 251 | 302 | 428 |

A separate controlled map checks both sides of each density threshold
and protects a neighboring curb. Existing rotation, pan, underground
and data-layer tests run with the same renderer. The live view now
invalidates surface pixels on statistics notifications and continues
to recolor the indexed DIB on each palette beat.
