# M2-12 edit transactions

The first live edit is Trees (menu 136, command 32836). Select Trees on the
surface and click or drag. Each accepted sample costs $3, including moves
within a tile that increase its tree density. Escape and capture loss end
the stroke. They leave earlier purchases in place.

## Native evidence

* 00432A85 routes slot 1 to 00435900. Shift on press selects Query and
  Ctrl requests clearing. The reconstruction reserves Ctrl and suppresses
  Shift clearing during a stroke until the clearing task.
* 00435972–00435986 reads a 32-bit price from 004C3BA8 indexed by the
  choice at 004B5552. The two entries are 3 and 100. Signed JL rejects
  insufficient treasury at 004B3044. Equality succeeds.
* 00435993–004359D5 calls the tree writer through 0040182A. A zero
  result bypasses the debit. Success subtracts once and refreshes the
  status and map. Both paths return to 0043909E, where mouse moves can
  continue the loop until release. There is no stroke-wide refund.
* 00433378 excludes water (XBIT bit 2), XBLD 5 and XTER 46 or 62.
  Ordinary planting replaces 0–4 with 6 or 7, increments 6–10 and
  rerolls 11–12 to 11 or 12. Other buildings reject the edit. Random
  variants use the low bit of 00479D15. The existing 00435488 writer
  maintains the counts, including zone 7.

## Publication and redraw

SimulationSession admits a single synchronous request against committed
state. An unloaded, stopped, failed or busy session cannot accept an edit.
This includes pending decisions, unresolved ticks and callback cleanup.
Pause alone permits edits. Invalid coordinates, cancellation, insufficient
funds and blocked terrain leave the original snapshot intact. A successful
request publishes the candidate city, counts, random streams and treasury
together. The clock and original file bytes stay unchanged.

The document notifies both views after publication and refreshes funds.
Each clean surface cache projects the tile independently, including rotation
and slope offset. Rendering the clipped region in normal painter order
restores overlapping sprites. Dirty caches use a full redraw. Underground
and data maps do not draw trees. The UI only plants on a visible surface.

EditCommit covers prices, boundaries, blocked samples, random consumption,
cancellation, pause and the next tick. SimulationSession and
Phase0CallbackDriver cover claimed callbacks and cleanup. LaunchSmoke
records the unchanged annual replay hash first, cancels an edit, then
plants twice at the map edge through real MFC input and compares both
patched views with fresh renders. Further tools need their own cost,
footprint and drag rules. The tree loop only establishes per-sample
charging for this tool.
