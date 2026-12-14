# M5-05  Starting and editing a city

**Start New City** uses dialog 101. Enter a name of up to 31 bytes and choose
1900, 1950, 2000 or 2050. Easy starts with $20,000. Medium and Hard start
with $10,000. Hard also has one outstanding 3% bond.

**Edit New Map** opens a generated landscape with the simulation and demo
countdown paused. Terrain work costs nothing. The lower controls set hills,
water, tree cover, coast and river for the next **Make**. Confirming Make
replaces the current landscape. The sea buttons immediately change the
waterline by one elevation step.

| Tool | Action |
| --- | --- |
| Raise or Lower | Click a tile or drag across several tiles. Nearby elevations adjust to keep slopes continuous. |
| Stretch | Press on a tile and drag vertically to change its height. |
| Level | Start on the desired elevation and drag across the terrain. |
| Water or Stream | Place surface water or trace a downhill path. |
| Tree or Forest | Plant on dry land or paint a cluster. Repeated passes thicken trees. |

Choose **Done** or a running speed to open setup. Cancel leaves the map
editable. Accepting keeps the terrain and restores city tools in all views.
Full builds can save an unfinished map to SC2 and resume it in editor mode
(MISC word 1 equals zero). Saving again after setup writes a playable city
to that path. Use Save As to keep a separate terrain template. The generator
controls and brush selection are local to the view and reset on reopen.

## Reference and limits

- 00409E20 and 00426589 supply the initial 12/5/15 settings on a 0-47 scale,
  river enabled and coast disabled. 00409F06 and 004266A2 supply starting
  accounts, the regional market, neighbour draws and invention dates.
- 0040C1BE sequences the lattice interpolation, water carving, smoothing,
  reconstruction, forests and streams. The generator uses independent seeded
  game and CRT streams. Live creation uses the Windows tick count.
- Slopes use a two-pass grade bound and the original reconstruction table.
  Stream routing, manual brushes and the order of random draws are approximations.
  A matching seed does not imply an identical map to the original executable.
  The new child palette uses text controls and does not reproduce the original
  bitmap layout.

## Checks

NewCity checks generation, edge grades, water and tree occupancy, tool
effects and setup combinations. DemoLifecycle drives the MFC controls,
places a tree through the view, starts a Hard city in 2050 and advances
a month. SaveLifecycle exercises both sides of the editor-to-city transition
through SC2 files in a temporary directory.
