# M2-07 Data maps

Press **D** in a map view to cycle through the eleven layers below and back
to the normal map. **Esc** clears the layer immediately. A second view can
show a different layer or the underlying surface or underground map.

## Native evidence and scope

The [view selector](../m1/view-selection.md) at `0042D4E5` checks global
state (`004CF4AC`, `004B3004`). On a non-minimized view the enabled
statistics path takes priority over underground drawing. It calls
`0042F64F`, which visits tiles through `0042F86C`. The jump table at
`0042FB8D` gives the following order. Coordinates are city coordinates
after undoing display rotation. Each column holds consecutive Y samples.

| Mode | Legend | Plane | Tiles per sample | Column table |
| --- | --- | --- | --- | --- |
| 1 | Traffic | XTRF | 2 × 2 | 004B3540 |
| 2 | Population density | XPOP | 4 × 4 | 004B3048 |
| 3 | Growth rate | XROG | 4 × 4 | 004B3C28 |
| 4 | Crime | XCRM | 2 × 2 | 004B30D8 |
| 5 | Police coverage | XPLC | 4 × 4 | 004B2030 |
| 6 | Pollution | XPLT | 2 × 2 | 004B3428 |
| 7 | Land value | XVAL | 2 × 2 | 004B3CA8 |
| 8 | Fire coverage | XFIR | 4 × 4 | 004B3678 |
| 9 | Power | XBIT | 1 × 1 | 004B3710 |
| 10 | Water | XBIT | 1 × 1 | 004B3710 |
| 11 | Growth trend | XROG | 4 × 4 | 004B3C28 |

The data pass replaces flat land sprite 256 at its original top edge.
Slopes and water keep their terrain art. Buildings and underground
networks are omitted. The underground switch still selects the gray
background. Sprite numbers below exclude the zoom offset.

* Modes 1–8 use raw bytes. Values 0–15 keep 256. Values 16–31 use
  468, then each 32-value interval advances one sprite up to 475 at 224–255.
* Power requires bit 0x80 and tests 0x40 for service. Water requires
  0x20 and tests 0x10. No network keeps 256 even when the service bit
  is set. Served tiles use 300 and unserved tiles use 303.
* Growth trend uses 477 for 0–124, 256 for 125–130 and 476 for 131–255.

The reconstruction deliberately keeps selection local to each view.
The shortcuts and inset legend are reconstruction choices. The legend
uses the same band tables as the renderer and samples medium tile art.
Palette command wiring remains in M2-11.

## Verification

Run `python tools/probe_win32_data_map.py --exe work/win95/simdemo.exe`
with pefile and Unicorn installed. The probe checks the executable hash
and runs the tile routine with a recording raster sink at `00401370`.
At tile (73, 26) each input must draw once at (40, 61). The 11 modes
and 256 values per mode produced 2,816 draws with digest `a02e55c0`.
This checks sprite selection and placement on flat land, without
comparing entire native screenshots.

* DataMap checks the same digest, bounds, legend thresholds, rotation,
  terrain alignment and background selection.
* MapRenderer renders the demo city at all three zooms in every mode.
* LaunchSmoke exercises independent views and restoration, compares
  gameplay bytes around view changes, and checks per-tick notifications
  during a live year. Statistics-only changes refresh the data view
  without invalidating the underground view.
