# M2-05 map rotation

With a city view focused, press `[` to rotate counterclockwise or `]` to
rotate clockwise on a US keyboard. These are reconstruction shortcuts
(VK_OEM_4 and VK_OEM_6). Palette buttons remain part of M2-11.

## Ownership and axes

The native view routine at 00456F14 rearranges the shared city planes
and increments the global orientation word at 00457773, wrapping 3 to 0.
The reverse path decrements it at 0045659F. The forward transform is
(x,y) → (y,127−x). The picker and painter therefore see the same axes.
MISC word 2 supplies the orientation at load time through 0042822D.
Its planes already reflect the saved rotation.

The reconstruction stores additional quarter turns on CSimcityDoc and
publishes changes to every attached view. The painter walks display
diagonals and inverse-maps each read to the original city. Projection
transforms a loaded tile forward. Picking samples elevations in display
order and returns the loaded coordinates. The simulation, raw MISC and
saved corner markers stay untouched. There is no save writer.

Each view retains its own zoom and origin. The native path picks a center
tile and reprojects it at 00457005 and 004576ED. MapNavigation retains
the chosen pivot until pan, zoom or reset so foreground occlusion cannot
change the pivot mid-turn. On a miss it keeps the origin fixed for that
sequence. This differs from the native downward search at 00457017.

## Directional art

The effective orientation is (saved orientation + additional turns) mod 4.
The visible XZON mask comes from 004C3F00 in order 80, 10, 20, 40 hex.
The large-building path at 00430C24 checks that corner and 00430CAB
inverts the XBIT mirror flag for odd orientations. The 2×2 transport
underlays use display neighbors.

004571A7 and 00457225 remap XBLD and XTER through 004D0FA0 and 004D10A0.
Only additional turns remap sprite IDs. The pass at 00457523 handles
mirrored bridges and ramps after that permutation. For example, turning
ID 93 with bit 2 clear yields ID 94 with bit 2 set. With bit 2 set it
yields ID 96 with the bit clear.

## Verification

Run `python tools/probe_win32_rotation.py --exe work/win95/simdemo.exe`
with pefile and Unicorn. The probe runs the original initialization,
plane loop and directional corrections on synthetic columns. It checks
all 16,384 ALTM destinations and prints selected ID and mirror pairs.
It skips camera and statistics updates and replaces the building setter
with an XBLD write. This is a block-level comparison.

Run `ctest --test-dir build -C Release -R "^(MapRotation|MapPicking|MapNavigation|MapRenderer|ToolHitTest|CommandRouting|LaunchSmoke.*)$" --output-on-failure`
and repeat with Debug. MapRotation checks all saved and additional corner
combinations, slope and transport pixels, water picks at three zooms,
and a center miss followed by raised foreground terrain. MapRenderer
checks four-turn restoration on DEMOCITY.SC2 at each zoom. LaunchSmoke
rotates two differently panned and zoomed views, compares restored
pixels and checks the encoded gameplay state before and after painting.
