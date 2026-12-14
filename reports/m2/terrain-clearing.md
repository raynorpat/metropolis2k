# M2-13 terrain and clearing

Choose the bulldozer group to clear or grade terrain. Ctrl+click temporarily
selects clearing and the tile shortcut offers Bulldoze Tile. Alt allows
clearing a connection marked 255. Water shares the tree flyout.
Underground mode permits clearing underground works. Leave the data overlay
before editing. Escape ends a stroke and keeps earlier accepted edits.

| Command | Price | Behavior |
| --- | ---: | --- |
| 32831 Clear | $1 | Remove a structure, bridge chain, tunnel, rubble, trees or placed water. A second pass can remove rubble. |
| 32832 Level | $25 per step | Capture the initial ground height. Move other tiles one step toward it. Equal height costs nothing. |
| 32833 Raise | $25 per step | Raise lower cardinal neighbors first, stopping purchases when funds run out. |
| 32834 Lower | $25 per step | Admit the first step, propagate necessary drops and clamp the balance to zero. |
| 32837 Water | $100 | Set the water surface to the ground height, clear zoning and refresh nearby shoreline shapes. |

## Evidence from the supplied demo

* 00432A85 dispatches tool groups and modifiers. 00436218 remembers the
  first elevation and skips consecutive repeats of a tile. 00436625
  compares the current elevation with that starting height. The price
  words at 004C3B78 and 004C3BA8 resolve the two groups.
* 00436682 checks marked connections, zone 7, surface occupancy or
  underground presence before debiting. 004239DD tests Alt. The one in
  twenty CRT interruption on trees keeps the debit and skips removal and
  neighbor repairs. 0043F136 and 0043F323 repair cardinal links using
  the connection masks at 004CFAD0 and directional gates at 004CFB00/48.
* 00433630 and 00439811 distinguish placement from recalculation of a
  wet neighbor. Matching shapes and waterfall codes have early returns.
  Cardinal connections select the shape. A surrounded cell additionally
  tests the four diagonals.
* 0043707A preflights raising. 0043751E saves the parent's height across
  child calls. 00438D8B smooths adjacent bare terrain without charging.
  00437794 lowers with a circular queue whose oldest item drops on
  overflow. 0043A62E reconstructs eight surrounding cells and the center.

## Integration and limits

Every sample uses the [session transaction](edit-commit.md). RemovalCalls
owns the existing bridge, tunnel, port and ordinary footprint routes,
including nested removals from terrain reconstruction. The logical
receiver uses the numeric simulation's no-pump presentation policy.
Both views refresh from the committed snapshot. Animation, sound and
the original interruption notice are omitted. The temporary bulldozer
sprite and XBIT traversal marks stay out of committed gameplay.

Missing required resources and unsafe removal paths reject the entire
sample. Network repairs on slope codes 10–12 also reject it because the
original lookup reads a replacement offset of 257 outside the ordinary
shape table. De-zoning belongs to M2-14.

Clearance exercises signed affordability, map edges, protection, bridge
and tunnel removal, a missing tunnel exit, water adjacency, steep terrain,
partial grading, link repair and the charged tree interruption. LaunchSmoke
uses the real Water palette choice and Ctrl+click on the demo city after
the unedited annual replay and compares the two views.
