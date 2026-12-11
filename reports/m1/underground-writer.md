# Underground tile writer

`ReplaceUndergroundTile` implements complete numeric00435840 for owned map
coordinates. It writes the low byte of the signed16 replacement to XUND and
maintains raw16 support counter004B301C (loaded from MISC1018). No random draws,
redraw, callbacks, recount or other city/state mutations occur.

When XZON low nibble is7, both count adjustments are bypassed. Other zones
subtract for an old XUND byte in1..15,31,32,34,35, then add when the full signed
replacement word is in that set. Classification must precede byte narrowing:
replacing1 with-255 stores1 again but decrements the counter. Increment/decrement
wrap to16 bits. The native DEC/INC instructions at00435891/004358C1 confirm the
counter width. The writer has no native coordinate guard; reconstruction rejects
unowned coordinates rather than assigning them a native no-op meaning. Missing
retained XUND also rejects before either write, including in zone7.

`tools/probe_win32_underground_writer.py` executes the whole native function with
no callee or host numeric adapters. It pins the PE identity, checks return stack
position and confines writes to stack, the selected XUND byte and count word.
All1088 input/output profiles match C++. Four stack fills with exact repeats
produce4352 serialized packets;44 instructions; combined FNV`E70A4B8D`.

The main1024 profiles cover every old byte with positive/negative signed words
that store the same byte, in ordinary and zone7 cases. Another64 profiles cover
32 signed-word boundary replacements in both zones with count boundaries and
four map locations. This is not an exhaustive cross-product of every signed
replacement, old byte and zone. Independent native controls verify65535+1->0,
0-1->65535 with a negative-word/same-byte replacement, and zone7 bypass. Each
control is stable across four stack fills and exact repeats. C++ tests also
prove missing-XUND and unsafe-coordinate failure preservation.

Fresh-context review checked source, native oracle and provenance, recomputed
the captured packet digest and independently ran the focused C++ executable.
No blocking issue was found. Tests focus on target tile/count and zone; source
inspection establishes that no other C++ owners are written. Wrong source PE
and output location controls reject, and the probe compiles.

This writer is a prerequisite for terrain callback0043A199, whose source calls
00435840 to clear reached underground objects. That callback can recursively
invoke0044A2B1 before its remaining elevation/slope mutations. Those mutations,
recursive removal, actual timer dispatch and whole-wrapper composition remain
open. Annual removal/phase0 and whole-M1 completion remain gated.

Verification: successful Debug/Release builds and all71 CTests pass (Debug
230.31s, Release67.65s). The asset-free underground writer test passes. Native
controls, Python compilation, whitespace checks and fresh-context review pass.
Resource extraction was unchanged; its prior56-test baseline was not rerun.
