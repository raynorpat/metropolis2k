# M4 visual parity, first pass

M3 closed after the user confirmed audible music and effects. A Release run
with `--music=opl3` also produced audible music and a click on Load Demo City.

See the [second pass](dialog-comparison.md) for the original executable comparison,
updated information windows, budget ledgers and editing changes.

## Surface disasters

The indexed renderer draws XTXT markers with the supplied sprite masks in
a back-to-front pass after surface tiles. The selection follows 00451974.
Fire uses 396 through 399, flood uses 492, riots use 493 and 494 and
contamination uses 496, plus the zoom bank offset. Water uses the upper
ALTM elevation and suppresses fire and riots. Repaints derive the frame
and reflection from the tile and heartbeat without consuming simulation
random numbers. The precise animation cadence remains approximate.

## City Map and toolbox

Dialog 246 measures the tab header before laying out the square map and
layer list inside the page. The window toggle stays below the frame.
The toolbox draws signed residential, commercial and industrial demand
beside slots 22 through 27 using the area reserved by 0041CCB1.

## Newspaper

Dialog 187 uses the existing [issue generator](../m2/newspaper.md).
The grayscale front page has six columns, a lead photograph and clickable
headlines. The article opens on a stack of sheets. The illustration table
at 004D22B8 and selection at 0046875E map lead notices to 400.BMP through
411.BMP. Unmapped notices use a private seeded draw. The font metrics,
price bands, monthly date, column strokes and article geometry approximate
the screenshots. Exact daily dates and poll details remain open.

## Verification

- MapRenderer checks fire frames, flood, mask transparency and water height
  at all three zoom levels.
- CommandRouting checks map geometry and the layer counts for all four tabs.
  NewspaperDialog checks illustration selection. WindowLifecycle exercises
  article dismissal, timer rearming and expiry.
- In DEMOCITY the live map showed a square surface directly below the tabs
  and the toolbox showed all three demand bars. The Picayune displayed a
  monochrome photograph which opened the matching lead story.
- Further M4 work includes side-by-side dialog review, timing, input edges
  and the demo limits. Live disaster animation still needs comparison.
