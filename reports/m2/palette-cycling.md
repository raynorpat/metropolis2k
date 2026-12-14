# M2-08 Palette cycling

The active document advances its colors once per delivered 200 ms frame
timer, including while paused. Both map views use that document's palette.
Idle simulation steps do not advance colors. Closing the document discards
its palette and reopening starts with the unchanged master colors.

## Native evidence

The setup loops at `00448859` and `00448888` copy entries 171–219 and
224–239. The [heartbeat probe](../../tools/probe_win32_heartbeat.py)
covers the callback sequence at `00407CA6` through `00407D17`. With
palette animation enabled, heartbeat callback 0 runs every beat, followed
by callback 1 when the tick counter wraps to zero every eighth beat.

The wrapper at `0044890F` **inverts** the callback argument when calling
`004489FC` via `00402A09`. It then calls AnimatePalette for the selected
range. The two lookup tables specify the previous frame's source for
each destination.

| Callback | Loop argument | Table | Change |
| --- | --- | --- | --- |
| 0 | 1 | 004D0348 | Rotate 171–178, 179–186, 187–194 and 195–198 one place left. Keep 199. Rotate 200–207, 208–211 and 212–219 one place right. |
| 1 | 0 | 004D03B0 | Swap adjacent pairs from 224 through 237. Keep 238. Copy the previous 224 to 239. |

The slow table ends with 14 and 0. Entry 239 therefore loses its initial
color after the first slow update. Restoring the master on reopen matters
even when the fast groups have completed a full cycle.

## Display and checks

The application uses SetDIBColorTable on each existing indexed bitmap.
Painting reuses cached pixels and samples the same colors for the data
legend. New and resized views start from the current document palette.
No system palette or extra timer is installed. The existing DIB owner
restores the selected GDI object and releases the bitmap and DC on close.
The document follows the active-city timer policy. Native modal and
startup palette enable gates outside the city view remain separate work.

Run `python -B tools/probe_win32_palette.py --exe work/win95/simdemo.exe`
with pefile and Unicorn. It executes both native loops with tagged colors
on the schedule above. The 32-frame digest is `88ee1fdb`. PaletteCycle
compares that digest, checks each indexed pixel and its 32-bit output,
and verifies that reapplying the master restores the original color.

LaunchSmoke checks paused timing, shared recoloring, unchanged gameplay
bytes, and a fresh palette on reopen. Its 300-step gameplay hash must
match a separate headless run. The checkpoint A walkthrough uses Windows
messages in hidden MDI views. It covers mouse-wheel zoom and restoration,
keyboard pan and zoom, rotation, independent data maps, underground mode
and closing the active city. CommandRouting covers mouse picking, tool
capture and opening the second view through the keyboard accelerator.
These are automated checks without a manual visual sign-off.
