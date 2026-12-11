# Entity dirty-region expansion

`UpdateEntityDirtyRegion` implements original00443C05 for retained XTHG slots
0..39 and types0..16. It updates only the shared dirty rectangle and four raw
signed-word diagonal bounds. City/entity bytes, random streams, raster scratch,
shadow mode and other redraw runtime fields are read-only. Its output requests
whole-active-window invalidation with erase=false when the raw automatic flag
is nonzero and the entity reaches the visibility gate.

The original reads record type first. Type0, a failed signed minimum-zoom gate,
or coordinates above127 exit before geometry. Reached geometry supports zoom
0..3: the native local width table explicitly initializes8,16,32,32. Other
reached zooms/types and missing/out-of-range retained records reject without
changing previous runtime/effects. Ground or water elevation is chosen through
XBIT bit4. Screen bases narrow to signed words, while entity rectangle extents
use promoted integer arithmetic. Horizontal overlap tests subtract with wrapping
32-bit arithmetic before signed comparisons; empty clips have no generic skip.

Type5 and6 use their record length for upper pixel extent. Every visible call
also subtracts that length from the minimum-sum bound, even when the preceding
minimum comparison left the bound unchanged. Type3 extends rectangle bottom
only after visibility and bound calculations. A dirty top of-1000 copies the
raw rectangle; other calls use native UnionRect empty-rectangle semantics.
Bounds compare their current raw words as signed16, then retain wrapping stores.

`tools/probe_win32_entity_dirty.py` executes the complete native function,
adapting active-view lookup and invalidation. Actual USER32 UnionRect supplies
the rectangle oracle. The write guard permits only stack, dirty rectangle and
four bound words. All544 native input/output profiles match C++, including all
17 types and zoom0..3. Four stack fills and exact repeats produce2176 serialized
packets;237 instructions; combined FNV`2F75467D`. After adapter cleanup, all544
profiles were independently rechecked against the same fingerprints.

Fresh-context review found no implementation/provenance defect and identified
an evidence limit in fresh-machine repeats. Stateful native controls now call
types5 and6 consecutively on the same machine: with length7 the minimum-sum
bound becomes22,15,8 after1,2,3 calls, and invalidation counts become1,2,3. All
four stack fills agree. The C++ repeated-call test and lazy unsupported-owner/
zoom tests also pass. These are direct native transitions, not a purity claim
about future window adapters.

`OriginalEntityDirtyTables` exposes the original85 rule bytes from four pinned
segments: minimum zoom at004CFF38 (34 bytes), upper/lower/half-width extents at
004D00A0/004D00B8/004D00D0 (17 bytes each). Combined SHA256 is
`f154436e53e33a43f5548430e82082aca026dc7900e507733cf7443f1747d8f4`;
provider FNV is`C17C191A`. Generated values remain ignored assets. Extraction
checks every segment length and combined identity before publishing header or
manifest. Changed/truncated segment tests preserve previous outputs. The
manifest now has32 tables with DATA_USA. Missing supplied assets leave the
provider unavailable even with a valid stale generated header present.

The enclosing0042E439 tile dirty walk is not implemented by this helper. It
needs terrain/building metric geometry and composition with this entity pass.
The original tile walk can pass XTXT above240 to an entity slot outside the
retained allocation;00425120 allocates only0x1E0 bytes (40 records). Those
unowned accesses need explicit handling, not a silent entity skip. Full removal,
annual removal, phase0 settlement and live MFC migration remain open. No whole
M1 task is marked complete by this increment.

Additional oracle control: removing the native type5 length-subtraction
instruction changes profile161's output packet. Wrong executable and output
location controls reject before writing. All53 Python extractor/resource tests
pass, including the new provider's changed/truncated-source preservation cases.

Verification: successful Debug/Release builds and all69 CTests pass (Debug
190.61s, Release53.08s). The asset-free entity test passes with a valid stale
new generated header present and SC2K_DEMO_DIR empty. All53 Python extractor/
resource tests, native controls, Python compilation, whitespace checks and
fresh-context source/provenance review pass.
