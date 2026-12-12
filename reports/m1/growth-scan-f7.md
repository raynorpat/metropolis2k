# Positive cached F7 conversion after Center

A second complete callback-context pass now reaches actual 0042B630 F7 conversion
at tile (17,41). The pass starts with F7 count 0 and population 1, so its cached
gate is true. Center changes the count to 100 and population to 0, making the live
predicate false, changes rotation to 1, and installs a later construction block.
Seed 958 selects a live-rotation airplane, an admitted recovery tile and then the
construction threshold. No numeric child is substituted.

Synthetic class 2/state 1 applies to building 71. The four-cell block becomes F7,
its flags become E0, building-71 count falls to -4 and F7 count rises to 104.
At the exact tile boundary, synthetic 16-WORD marker row 1 supplies corner bytes
20/10/40/80 in x-major order. This placement table is distinct from the four-WORD
prologue table whose captured admission mask remains 80. The earlier RCI tiles
still distinguish cached admission from live rotation; the aircraft still uses
live orientation 2. The complete pass returns after 728 visits and one footer.

The positive instruction allowlist adds only the precise F7 helper range
0042B630..0042B843. Its entry must occur exactly once with arguments (17,41) at
that scan visit. Four actual count-aware tile-writer calls must appear in order.
A negative control changes the captured gate to the live false value at Center;
it permits the resulting real renewal helper separately and must fail the exact
positive-conversion witness. An unrelated emulator error cannot satisfy it.

The portable test adds this variant to the prior asset-free combined replay.
It verifies the boundary maps/counts before publication, and matches the entire
native packet and final owners. The original combined profile retains its hash
A1CC3D2F. Center, bitmap acquisition and CRT TLS remain explicit host adapters;
the late notice follows its suppression path. Physical UI parity remains open.

Capture work/m1/growth-scan-f7/growth-scan-f7.bin: 87,496 bytes, FNV A79AB360,
SHA-256 d6fa6fca7cef9494b5db3db582e7ec48eb07f75e6c211a2f7941602014f8785b.
All four stack/register fills agree literally; 905 distinct native instructions
execute. The expected header contains only a computed output hash. Focused
GrowthScan passes Debug, Release and separate asset-free Debug checks. Fresh
review identified an overly broad instruction allowlist; it is now restricted
and the exact helper invocation is checked. No production C++ change is needed.

This closes positive cached F7 conversion evidence. Remaining M1 work includes
other mixed vehicle/callback trajectories, complete Session wiring, frame
movement, live adapters and multi-year/live acceptance.
