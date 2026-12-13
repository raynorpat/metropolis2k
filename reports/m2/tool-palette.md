# M2-11 city tool palette

Each map view opens with Center selected. Click a group to recall its last
choice, or hold for 500 ms to open the available choices. Right-click is a
shortcut. Dismissing a menu leaves the previous tool selected. Escape on the
map clears the tool and any active data layer. Losing capture cancels a press
without changing the selected tool.

The palette starts inside the right edge of each view. Drag the top grip to
move it. The wheel scrolls the palette in short windows and zooms the map
when the palette fits. Docking is a project choice. The floating window path
remains covered by the Windows harness.

## Evidence from the supplied demo

* The [34 hit rectangles](palette-geometry.md) and the packed image sizes
  are separate. Initialization at 00404F90 populates the sizes at 004B0398.
  The eight consecutive runs in PaletteRouting::Icon consume all 865 pixels
  of bitmap 2. Label IDs come from 004CE028.
* 00406A69 initializes Center. 0041BBEE waits up to 0x1F4 milliseconds.
  00406F92 filters menu 136 using bits indexed by original menu position.
  The reconstruction uses [committed availability](../m1/availability.md)
  and retains command IDs when it omits unavailable entries.
* 0041C0B8 assigns actions and cursor indices. Menu placeholders do not
  determine the physical positions of Query, Center or zoom. 0041EDB0
  chooses cursor bases 3000, 2000 and 1000 at widths below 800, below
  1024 and above that range, respectively.
* 0041C521 selects underground mode for pipes and subway. Bulldozing,
  pumps, subway stations and subway-to-rail preserve the current mode.
  Other enabled construction groups return to the surface.

## Scope and verification

Query opens on the next picked tile. Center, rotation, zoom, data layers and
underground mode use existing view and document operations. Slots 22 through 26 toggle
[information windows](information-windows.md) and slot 27 opens the budget.
See [edit transactions](edit-commit.md) and [terrain and clearing](terrain-clearing.md)
for playable tools. [Dispatch](disaster-routing.md) is enabled during emergencies. Visibility switches and help stay disabled.

PaletteRouting checks menu IDs, masks, icon bounds, selection, cursor
families and cancellation. CommandRouting exercises MFC menu construction,
check marks, cursor resources, wheel routing, capture transfer, Escape and
owner teardown. LaunchSmoke creates both view palettes, switches from pipe
to road, checks independent selections and opens Query through a map click.
It compares shared rendered frames and serialized gameplay after dismissal.

For a visible check, hold a group, dismiss its flyout, choose an alternate
entry and switch away and back. Check its cursor and check mark, then
resize the view below palette height and scroll to the underground button.
The automated tests do not drive the visible native popup or compare the
painted palette against a screenshot.
