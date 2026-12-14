# M2-09 City status

The main frame shows the active city's date, population, funds and signed
residential, commercial and industrial demand. A small graph beside the
numbers shows positive demand above the center line and negative demand
below it. Pausing adds `*PAUSED*` while keeping the values visible.

## Inputs and native evidence

| Field | Source | Display |
| --- | --- | --- |
| Date | Committed session calendar | The map title and status use the same abbreviated month and year. |
| Population | Census population, initially MISC word 1035 | Unsigned count of people with thousands separators. |
| Funds | Signed treasury, initially MISC word 5 | Whole dollars with a leading minus for a deficit. |
| RCI | Census demand, initially MISC words 454–456 | Signed values and three proportional bars. |
| Pause | Current session speed | Pause marker from the demo's string table, without padding. |

The demo's `004091CB` derives the month and year from the 25-step month
and 300-step year and reads treasury at `004B3044`. The demand drawing
routine at `0041CCB1` reads three signed words at `004B54F8`, scales them
by the available half-height divided by 2,000 and truncates toward zero.
See the [census audit](../m1/census-metadata.md) for the distinction
between those values and category records. The RGB values at `004CEE90`
are green, blue and yellow. The code clamps only the drawing extent for
out-of-range saves.

The single bottom bar, exact numeric RCI readout and compact graph are
reconstruction choices. This combines information from separate native
surfaces. It uses English month names and dollar formatting. Locale-specific
currency formats, the demo countdown and advisory messages are outside
this task.

## Publication and checks

The frame reads a value snapshot on MDI activation, speed changes,
committed simulation steps and document teardown. It keeps no document
pointer. Closing the last city clears both panes even when MDI sends no
replacement activation. Palette redraws do not advance or publish status.

* StatusSnapshot checks date formatting, empty state, pause, zero and
  negative funds including the minimum signed balance, maximum population,
  demand scaling, truncation and clipping.
* LaunchSmoke checks the opening city against its saved values of 9,330
  people, $967,006 and demand of +1,277, +1,865 and +2,000. It draws the
  graph offscreen, checks bar colors and heights, switches between paused
  and running documents and verifies the empty workspace. During the live
  year it compares the displayed text against committed fields after each
  step and checks gameplay equality against the headless replay.
