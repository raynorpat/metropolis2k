# M2-10 Tile query

Right-click a map tile and choose **Query Tile** in shortcut menu 243
(command 32939). Alternatively, select a tile with the left mouse button
and press **Q**. Each map view keeps its own selection. The query reads
the committed city when it opens and owns a copy of the displayed values.
OK, Escape and the close button dismiss the same read-only dialog.

## Coordinates and ownership

[Picking](map-picking.md) already returns city coordinates after undoing
the display rotation. The query uses these zero-based coordinates directly
for service flags, altitude, zone, and statistics. A multi-tile building
can cross a statistics cell boundary.

The [building catalog](../m1/buildings.md) supplies sizes and the saved
rotation's corner markers. The native origin search at `0044C340` can
match unrelated neighbors. For display, the query checks the at most
16 possible containing squares, requiring consistent building IDs and
the expected corner bits. Aligned 2×2 transport groups use even
coordinates without corner tests. The reported origin is the smallest X
and largest Y. Missing tables or incomplete footprints show **Unverified**.

## Native evidence

| Field | Reading |
| --- | --- |
| Name and zone | `00420A29` groups tile IDs using `004CEF08`. `00423A44` resolves standard string resources. The low XZON nibble selects the zone and density. |
| Traffic | `00420D07` through `00420F1C` samples XTRF at four orthogonal neighbors for eligible unzoned transport. Divide the sum by eight, or four for highways. Outside neighbors contribute zero. |
| Altitude | `00420FD9` through `00421108` uses the low five ALTM bits relative to water level. Each level is 100 feet, plus 50 for a flat tile or 100 for a slope. Negative values display as depth. |
| Land value | `00421111` skips underwater and water terrain. `004211C0` adds one to XVAL before the thousands-of-dollars suffix. |
| Crime and pollution | `004207DD`, `004212B0` and `0042137D` give lower bounds 0, 1, 60, 120 and 180 for labels 777 through 781. Both use 2×2 cells. |
| Services | `0042148B` and `0042189F` test XBIT masks 0x40 and 0x10. The pump branch multiplies supply by 720. The tower branch counts watered cells at 10,000 gallons each. |

The layout and Q shortcut are reconstruction choices. The dialog adds
raw ratings, 4×4 police, fire and population samples, and a footprint
summary. It keeps ordinary service flags visible even on terrain where
the demo hides them. It uses standard English names without custom sprite
names, the special boat override or a sprite preview. Center and bulldoze
remain disabled in the shortcut menu. Palette selection belongs to M2-11.

## Verification

QueryTile uses independent cell offsets for its fixtures. It exercises
all four saved rotations, broken footprints, boundary tiles, missing
planes, rating transitions, traffic, pumps and tower storage. LaunchSmoke
opens the real MFC dialog through the command and keyboard paths, checks
coordinates, power and crime, then dismisses it with OK and Cancel.
Gameplay bytes must match before and after each modal loop. The existing
live year comparison also checks the headless replay.
