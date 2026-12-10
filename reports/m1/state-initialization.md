# M1 state and initialization audit

Status: M1-04 in progress. Assignment bindings are verified; the complete
per-scheduled-entry dependency inventory and independent review remain open.
This report does not establish full post-load runtime state.

## Evidence and reproduction

Target: Win95 `simdemo.exe`, SHA-256
`4aa2e3a2c11cea2ceb0a2475042623bdcddbbc631d4fc874bf51fadb4fd58ff0`.
Addresses are preferred-base virtual addresses. Names describe recovered roles,
not original symbols. [state-fields.tsv](state-fields.tsv) records 97 assignment
groups, including duplicate outputs for speed and the packed viewport.

```powershell
python tools/probe_win32_misc.py --exe work/win95/simdemo.exe --city work/win95/DEMOCITY.SC2 --out work/m1/state/misc
```

The probe executes native instructions `00428218..004289F6`, after decompression,
byte swap and version validation, before freeing the temporary buffer. It supplies
decoded words and stubs four text/menu/audio callees. It verifies destination
values, observed write widths and instruction sites for the demo, two independent
32-bit patterns, and a signed-short/viewport-sentinel boundary case. This is an
assignment oracle, not a loader or simulation-pass oracle. Private manifests
include binary and city hashes and the exact substituted calls.

Verification: all 2,395 exported instructions (8,982 bytes) from 16 selected
loader/initializer functions match the original PE bytes. All 16 were existing
functions and decompiled successfully in a read-only Ghidra project. Independent
review of the assignment probe and field bindings found no actionable errors.
The remaining initialization inventory has not yet passed that review gate.

MISC has 1,200 big-endian 32-bit source words. Word 0 is version `0x122`.
The assignment block consumes words 1 through 1043; words 1044 through 1199
are not consumed here. That does not prove they are universally unused.
Native fields frequently retain only 8 or 16 bits. Word 30 sign-extends its low
16 bits into a 32-bit field. Word 1028 produces two 16-bit viewport coordinates:
low word `0xFFFF` gives `(64,128)`; otherwise x is low seven bits and y is
the signed low word shifted right eight. Loader truncation is not domain validation.

## Observed call order

The demo-open wrapper `00426A53` calls reset `00429038`, engine transition
`00426068`, then file-open wrapper `00427284`. Thus new-city defaults can be
inputs to loading; they must not be applied after the loaded MISC values.
`00427284` allocates the temporary MISC buffer through `00428DD7`, invokes
chunk reader `004273D9`, closes the file, publishes viewport state, and calls
`0045A5E2`. That routine copies 18 availability-mask entries from PE table
`004D13F0` to `004D18A0`, skipping index 5; resets `004B672C`, starts mask
`004D1D18` at 7, and applies loaded availability years, policy bits and special
area state before refreshing menus. The skipped slot requires its own provenance;
copying the table wholesale would change behavior (M1-08).

At the end of the chunk loop, `004273D9` performs this sequence:

1. Fall back to a filename-derived city name if CNAM is missing or blank.
2. `004292BA`: rebuild initial utility and scratch state.
3. `0042969C`: recount buildings.
4. `00428D50`: derive graph display maxima.
5. Initialize absent XLAB through `00427BFC`, or normalize present labels through
   `00427B8C`.

In `004292BA`, initial power `00458117` and water `00454F2E` run **before**
the building recount. They therefore see MISC-loaded building counts.
Scratch rows behind `004B52F8` and `004B5378` are rebuilt, XBIT bit 8 can be
set, and multiple counters are reset. The routine resets `004B3000` then sums
the signed 16-bit bond records at `004B2AF0` using count `004B50E8` (MISC word 6).
Word 6 is a record count, not debt currency. The available record array has 50
entries; an unchecked native count is not an approved input range.

`0042969C` clears all 256 native 16-bit building counts behind `004B30C8`, then
recounts XBLD tiles except those whose XZON low nibble is 7. Loaded counts and
final counts are separate snapshots. `00428D50` starts 16 graph maxima from
PE table `004CF180` and considers 52 history entries per series, sharing the
first four maxima. XGRP is 16 by 52 by 32 bits; the later history update's shorter
window must not change the retained chunk shape.

## Allocation, absence and ownership

Allocator `00425120` explicitly zeros ALTM and the five byte planes XBLD,
XZON, XTER, XUND and XTXT. It also allocates XBIT, statistics planes and scratch
storage, but no explicit zeroing of those buffers was found in that routine.
An absent chunk therefore cannot be equated with present zero bytes without
tracing the whole reset/load path. Allocator and cleanup effects remain an
M1-04 audit item; heap behavior is not a specified default.

In contrast, `00425120` calls graph allocator `00425A40`, which explicitly clears
all 16 by 52 XGRP entries and initializes graph maxima (mostly 1, with specific
larger entries). Thus absent XGRP has an explicit allocation default, subsequently
processed by `00428D50`; that evidence does not generalize to statistics planes.

Absent XLAB is explicitly cleared by `00427BFC`. Present labels are normalized
by `00427B8C`: length is clamped to 23, content moved past the length prefix,
and NUL termination supplied. Preserve presence separately from decoded data.

Classification for the typed state work:

| Class | Examples | Ownership / remaining recovery |
|---|---|---|
| Loaded | MISC bindings, city layers, histories, labels, object chunks | M1-06 retains bytes and presence; M1-07 supplies validated types |
| Derived | Recounted buildings, bond aggregate, utility state, scratch rows, graph maxima | Preserve actual initializer order; M1-05 captures full post-load outputs |
| Table-backed | Graph minima at `004CF180`, building rules, availability tables | Recover table provenance before dependent pass implementation |
| Transient | Utility queue, scan traversal state, phase-local accumulators | Per-pass recovery establishes reset boundaries and overflow behavior |
| External | UI budget decisions, newspaper/advisory effects, RNG seeds and profile settings | Explicit session/environment policy; never silently replace with zero |

Unknown signedness, units and consumer ranges are marked unresolved in the
field table. A loader write alone does not prove them. Tax/funding account
indices, demand slots, job/occupancy semantics, utility capacities and individual
statistics consumers require the corresponding later domain research.

## Required M1-05 captures

- Snapshot immediately after MISC assignments, before initial utilities, after
  utility/scratch initialization, after building recount, and after the file-open
  wrapper returns. Compare differing counters instead of conflating snapshots.
- Capture reset/profile inputs and all RNG states before initial utilities.
- Exercise absent versus present-zero ancillary chunks with controlled allocation
  contents; do not use allocator coincidence as expected output.
- Verify bond count zero and valid nonzero records, signed narrowing, label
  normalization, graph minima and packed viewport sentinel behavior.
- Capture an ordinary phase and December/January boundaries with the UI decision
  policy recorded, including budget/history RNG effects listed in schedule.md.

Remaining M1-04 gate: complete the dependency inventory against every root call
in [schedule-calls.tsv](schedule-calls.tsv), inspect reset/cleanup and wrapper
effects and obtain independent review of the complete inventory. Exported
initializer instruction bytes and the assignment bindings have passed verification.
