# M2-14 zoning

Choose a zone from the surface palette with data overlays off. De-zone is
in the bulldozer group. Hold the left button to preview an inclusive
rectangle and its total price in the active view. Red indicates insufficient
funds. Release to commit at the last valid tile. Escape, Shift during the
drag or losing capture cancels the selection. A successful purchase updates
both map views and the treasury together.

| Command | Low XZON bits | Price per tile |
| --- | --- | ---: |
| 32835 De-zone | 0 | $1 |
| 32865 / 32866 Residential | 1 / 2 | $5 / $10 |
| 32867 / 32868 Commercial | 3 / 4 | $5 / $10 |
| 32869 / 32870 Industrial | 5 / 6 | $5 / $10 |
| 32863 Seaport | 9 | $150 |
| 32864 Airport | 8 | $250 |

## Evidence from the supplied demo

* `00432A85` and `00436218` route the palette to `0043C4B8`.
  The group and choice select a zone and a price from `004C3B78`.
  Airport zoning requires the airport unlock. Port zoning sets aside land.
  Simulation growth places port structures. See the [facility inventory](facilities.md).
* `0043B088`, `0043BB6C` and `0043BA71` reject a water anchor,
  building ID 5 or military land. An admitted click costs one unit even
  if the zone already matches or the tile cannot be written. Terrain
  codes below 48 with low nibble 5 through 12 add $25 on that first pick.
* After crossing a tile boundary, `0043B435` counts only changed eligible
  cells, even when dragging back to the anchor. The surcharge disappears.
  The anchor stays highlighted. Other highlighted cells can match the
  target zone. The Windows preview uses colored outlines and a price label,
  approximating the demo's sprite highlighting in `0042EB01`.
* `0043C4B8` requires a nonzero affordable total. Eligible tiles have
  flat terrain, building IDs below 29 except 5 and 13, and zone other
  than 7. The write pass additionally skips XBIT water bit 4. It preserves
  the upper XZON nibble and visits matching cells too. Paid de-zoning
  clears rubble IDs 1 through 4 via the building replacement path
  corresponding to `00435488`.

## Verification

`ZoneDrag` checks prices, reverse rectangles, overlap, admission, bounds,
exact funds, rollback, high bits, water, rubble and callback exclusion.
It zones six vacant tiles in DEMOCITY.SC2 and checks that population stays
unchanged at purchase. Over 36 ticks it independently counts developed
building weights by density before each partition of the next full growth
scan, using the rotation mask from the scan prologue. It compares running
totals after phases 3 through 18, then sector totals, population, retained
zones and building inventory at phase 21.

`LaunchSmoke` drives the Windows palette and mouse capture in two views.
It exercises a local preview, cancellation, a matching pick, residential
zoning, de-zoning and a paid commercial drag.
