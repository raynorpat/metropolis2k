# RCI tile decisions and census accounting

UpdateRciGrowthTile composes the selected RCI branch of00429D26 with the actual
power-access, transport, abandonment, renewal, F7 and expansion kernels. It
publishes city/state/CRT changes together only after every reached child succeeds.
The full staggered scan, non-RCI maintenance and post-scan dirty reset remain
separate work before growth phases3..18 and live Session/MFC migration can run.

## Entry context and admission

GrowthRciContext requires the scan-entry corner mask, cached F7 Boolean and an
explicit transport root-backtrack byte. The first two retain native pass-entry
values across successive tiles. The F7 comparison is unsigned32 against the
signed16 F7 count multiplied by2500; equality fails. Recomputing after conversion
would change later decisions. The transport byte's original stack provenance is
still unresolved, so the API does not invent a default.

Only low-nibble zones1..6 enter this kernel. Vacant IDs below1D must pass the
original24-position proximity test. They force class0 and table index0 separately:
the original class table's entry0 is1 and must not override the forced class.
IDs1D..6F skip. Occupied tiles first require their anchor nibble to intersect the
captured mask; a nonzero wrong marker skips. An admitted occupied ID must be
70..C5. Class/state tables are needed only after admission, and classes are checked
before indexing weights. Unsafe coordinates or reached undefined lookup domains
reject atomically instead of reading neighbouring data.

## Decision and random order

Power access precedes the complete transport search. Successful connection uses
paired sector `(zone-1)/2`, signed16 `demand+2000`, then signed16 `4000-growth`.
Failed/no power uses growth0 and decline4000. There are no demand clamps.

State0 occupied tiles add their signed16 class weight to the zone's wrapping32-bit
scan slot, then test decline. A second CRT draw selects subdivision only after
decline succeeds. Construction state1 tests renewal; classes with bit1 set can
convert to F7 only in zones1/2 with the captured gate true. Failed construction
tests fall through to promotion. Abandoned state2 adds its weight to scan slot7,
tests recovery, and always exits afterward. The verified original weights are
0,1,8,12,36 for classes0..4.

Class4 and positive classes in odd zones cannot promote. Residential/commercial
classes1/2/3 require XVAL at least32/96/192; industrial zones bypass these gates.
Vacant class0 also bypasses them. Reached thresholds retain their CRT draw even
when zero or negative. Strict comparisons, integer division and child draw order
match the native code. Game and feedback random streams remain independent.

## Native evidence

`tools/probe_win32_rci_growth.py` pins SHA256
`4aa2e3a2c11cea2ceb0a2475042623bdcddbbc631d4fc874bf51fadb4fd58ff0`.
It starts at the actual00429D26 entry and stops at0042AC67 before advancing the
selected tile, or after two selected tiles separated by the original four-tile
stride. Frame/stack position is checked at that boundary. Every numeric child
and CRT instruction executes unchanged. Only the active-view and TLS pointer
lookups are adapted; the required root byte is explicitly supplied at transport
entry. Code/call-thunk and write spans are guarded, and read-only map planes are
checked unchanged.

The918 profiles cover12 occupied class/state roles across six zones, paired
demands including signed16 wrap, power/proximity/admission, transport failure and
road/bus/rail/underground completion. Additional cases force vacant promotion,
construction fallthrough for classes1/2/3, actual class3 splitting, the32/96/192
XVAL boundaries, cached F7 over successive tiles and signed count/population
comparisons. A dead-end route with root bytes0/A5 changes the native decision;
wrong-marker and nonresidential-F7 controls distinguish their admission gates.

The capture executes2025 distinct instructions. Each profile repeats over four
stack fills. Literal equality covers the full
53840-byte gameplay packet and numeric-child traces, not only its summary hash.
The checked-in C++ fixture contains output hashes/draw counts, not asset bytes.
The C++ harness independently constructs inputs and compares all mutable planes,
building/sector/scan counts, utility usage and CRT. Sixteen synthetic controls run
without assets, including routed recovery and rollback after traffic/scan changes,
strict threshold fallthrough and invalid lookup rejection. Configured runs assert
every required original-table provider so missing assets cannot silently skip.

## Verification

The final918-profile capture passes over all four fills; installed reference
hashes match its generated header exactly. All16 asset-free controls pass.
All89 Debug CTests pass in176.78s and all89 Release CTests pass in43.61s,
including rendering and launch smoke tests. Python syntax and patch whitespace
checks pass. Fresh-context code/reference reviews found no remaining concrete
valid-input mismatch after the coverage and divisor-order corrections.
Original resource extraction and its37 verified tables are unchanged.
