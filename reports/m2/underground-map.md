# M2-06 underground map

Press `U` in a focused map view to switch the city between surface and
underground modes. This keyboard shortcut is a reconstruction choice.
The native toggle at 0041C569 writes global 004D1CD8. The MDI adaptation
stores the switch on the document, shares it across that city's views
and keeps other cities independent. It leaves the simulation mode, speed,
saved data, pan and zoom untouched. Tool selection is scheduled for M2-11.

## Rendering and picking

0042D551 selects brush 004B3920, initialized at 00424443 to RGB(192,192,192),
master palette entry 7. The renderer reuses the [M1 underground walk](../m1/underground-sprites.md)
for signed-word origins. Extreme pans use the wide-coordinate diagonal
loop to avoid wrapping. Painting never runs the simulation's marker or RNG
callbacks. Underground projection and the 00438D18 pick helper both use
the low five ALTM bits, including beneath water.

0042EE48 draws in the following order. Sprite numbers below omit the
zoom offset of 0, 500 or 1000.

1. ALTM bits 10–14 select the tunnel. Depth 1 bottom-aligns sprite
   62 + terrain at ground level. Larger depths place 352 lower by
   (depth − 1) elevation steps.
2. Table 004CF540 selects the soil sprite 305–318. Its height sets the
   top coordinate for the underground network and zone layers. The
   XUND rotation permutation at 004D10E8 is relative to the loaded axes.
3. XUND 16–32 draws 318 + code, with another 116 when both XBIT masks
   0x20 and 0x10 are present. This includes the two crossing directions
   31 and 32. Other nonzero codes draw 318 + code first. When 0x20 is
   set, overlay 351 or serviced 467 follows. Empty ground with neither
   network nor overlay draws the soil.
4. With the default transport and zone switches enabled, IDs 14–111
   draw infrastructure. Wide structures use the rotated corner. IDs
   112 and higher use a zone diamond from 004CF640. The 0x80 power
   warning uses sprite 386. Separate visibility controls are deferred.

An absent optional XUND plane is treated as empty. Codes above 35 are
rejected. Terrain 31 has a zero soil table entry with no corresponding
sprite in the demo banks, so underground rendering reports an error.

## Checks

Run `python tools/probe_win32_underground.py --exe work/win95/simdemo.exe`
with pefile and Unicorn. The probe verifies the demo hash, executes
0042EE48 at medium zoom with controlled metrics and records the sprite
ID, left, top and mirror argument. View lookup and raster output are
stubbed. This checks draw requests without storing game images.

UndergroundMap verifies tunnel depths, directional crossings, serviced
and dry pipes, a partially transparent overlay above a subway, transport,
zone and warning placement, invalid input and ground-based picking.
MapRenderer renders DEMOCITY.SC2 at each zoom and rotation and checks
byte-for-byte surface restoration. LaunchSmoke switches modes while
paused and running, checks gameplay encoding and advances the live
simulation underground. The document invalidates views on committed
XUND changes as well as surface-layer changes.
