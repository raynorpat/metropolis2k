# M2-19 information windows

The demo dispatcher at `00407587` (thunk `00402C89`) maps selectors to
palette slots and Windows menu checks. The five dialogs use the supplied
Win32 resources and stay open while the simulation runs.

| Window | Shortcut | Command | Slot | Template | Toggle |
|---|---|---|---|---|---|
| City Map | Ctrl+M | 32783 | 22 | 246 | 00473129 |
| Population | Ctrl+C | 32786 | 23 | 128 | 0045DB6E |
| Neighbors | Ctrl+H | 32789 | 24 | 157 | 0045C684 |
| Graphs | Ctrl+G | 32788 | 25 | 152 | 0045F31A |
| Industry | Ctrl+I | 32787 | 26 | 160 | 004613FB |

The budget button in slot 27 opens the [budget editor](budget.md).
The MFC New Window command still creates a second editing view.
Ctrl+M now toggles template 246, selected at `0040B4FC`.

## Ownership and refresh

The document owns one modeless window per command. Menu, shortcut and
palette actions toggle the same instance. Close hides it and restores
editing focus. Switching active documents hides the first city's dialogs
and restores the next city's open set. A successful reload or document
close destroys the old windows. Each paint reads the current committed
session. No chart retains a pointer into a simulation snapshot.

Completed simulation steps and accepted edits invalidate open windows.
Paint messages can coalesce without scheduling an additional tick.

## Display data

- **Population** uses the 20 saved age cohorts. Health uses support B per
  person and education uses support A per person, following history series
  10 and 11. Empty cohorts display zero. The highlighted work force covers
  cohorts 4 through 10.
- **Industry** uses the eleven categories named by strings 422 through 432.
  Ratios use scan quantities. Demand plots signed scores. Click a tax bar
  to set 0 through 20 percent. Alt applies the same rate to all industries
  (`00461ECE`, `004239DD`). The city budget uses the rounded aggregate
  from `00464701`. Stopped and busy sessions reject edits.
- **Graphs** reads all 16 signed XGRP series, newest sample on the right.
  The three ranges select 12 monthly samples at offset 0, 20 half-year
  samples at 12 and 20 five-year samples at 32. The charts use each
  series' tracked maximum and expand to include visible signed extrema.
- **Neighbors** reads the four regional records. A record with zero population uses Ocean.
  Known names use string 547 plus the kind (`0042812B`, `00423A44`).
  The display interprets the two changing quantities as population and
  output, following the regional calculation. The third quantity has no
  verified unit and is omitted. National totals and the federal rate use
  the same inputs as history series 13 through 15.
- **City Map** draws the 128 by 128 surface and the eleven [data layers](data-maps.md).
  The checkbox applies the selected layer to the active editing view.
  D still cycles layers directly and Escape clears the overlay.

The chart artwork, map colors and tab grouping are reconstructed. SimNation
draws the four regional records around the active city using NEIGHBOR.BMP. Pixel parity
with the original displays has not been established.

## Verification

`WindowLifecycle` starts the actual Windows application offscreen, exercises
the five accelerators, activation, menu checks, title-bar close, reuse and
palette toggles. It checks graph ranges and regional and population readouts
against the session, clicks an industry tax bar, toggles a map overlay,
advances a tick, switches cities, closes the document and reloads the file.
`CommandRouting` and `LaunchSmoke` continue to exercise two editing views.
