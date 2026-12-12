# M2-03 palette geometry

## City tools

The Win95 demo identified by the [routing audit](command-routing.md)
creates both toolbars from frame WM_CREATE at 00405DA9. The call to
00406A69 builds the city bar at frame+198. Creation at 0041B950 uses an
owned WS_POPUP initially positioned at one eighth of each screen dimension.
The second call to 004070C7 builds a 23-slot terrain bar from 004B0000.
It is separate from the ten map controls.

To check the city data, run the mapped x86 initializer from 00404F90 up
to the return at 00405889 with a writable stack. Its rectangle helper
00408C9D copies four arguments into ECX's destination. Decode 34 consecutive
little-endian signed RECTs at 004B0170. All 34 matched ToolLayout.cpp
when checked using Unicorn. Keep their order, especially slots 22–27
which run down two columns. The size pairs at 004B0398 serve a different
purpose. 0041DC55 takes the hit dimensions from the RECT differences.

| Native path | Recovered behavior |
| --- | --- |
| 0041B889, 0041B99B | Max right 89 and bottom 378 plus margins and one pixel give 96 by 393. |
| 004A901D, 0041B462, 0049E646 | The control bar retains the six-pixel right inset. The city constructor sets left 3, top 11 and bottom 3. |
| 0041CB17, 0041E11B | Clip to the inside client rectangle. Add (2,11) to each source rectangle, exclude right and bottom, skip separator bit 1 and take the first hit. The right edge of slot 21 clips at x=90. |
| 0041BBEE, 0041D181 | At y through 11 start grip capture. Otherwise reject disabled style 0400 before pressing. Creation disables slots 2, 5 and 19 via 0041D2BA. Subsequent availability belongs to the tool logic. |
| 0041C82D, 0041CA4F, 0041CBCE | Track the drag in screen coordinates, release at cursor minus the original grab offset and return MA_NOACTIVATE for mouse activation. |

The city constructor loads menu 136 at 0041B699. Only slots 0–17 have
matching menu positions. Positions 15–17 share 65535. Higher slots remain
individually hittable without a fabricated menu command.

## Map Display

The generated IDD_MAPGRAPH1 contains ten hidden static anchors with IDs
316–325. Their declaration order differs from numeric order. Read their
actual window rectangles in dialog client pixels to account for font and
display scaling. The portable fixture uses 25 by 20 dialog units starting
at (5,5) in two columns, with a final 25 by 19 control at (20,110).

Pairing these anchors in numeric order with menu 185 is a reconstruction
assumption. No direct LoadMenuA reference to 185 was established. The
test checks both resources independently and preserves the five sentinel
positions 2, 3, 6, 7 and 9. Original runtime binding and map actions
remain open for the information window work.

## Window lifetime and verification

The view owns the window so closing either MDI view releases its capture.
Docked placement uses view client coordinates and floating placement uses
screen coordinates. Recreating the window cancels outstanding input and
preserves visibility without activating it. Explicit child placement is
a project adaptation. The native evidence establishes floating behavior.
M2-11 will show the palette in normal play and connect selection, flyouts
and cursors. This stage exercises the window through the launch harness.

Run `ctest --test-dir build -C Release -R "^(ToolHitTest|CommandRouting|LaunchSmoke.*)$" --output-on-failure`
and repeat with Debug. ToolHitTest checks corners, gaps, separator and
disabled filtering, invalid indices and all eight sentinel identities.
CommandRouting checks both loaded menus, actual dialog anchors, disabled
control filtering, child-to-popup replacement, drag offset, focus, cancel
and closing the owner during capture. The popup is shown off screen.
