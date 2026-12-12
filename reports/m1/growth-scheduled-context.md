# Scheduled cached RCI and live aircraft context

The canonical phase3 Session pass now matches a complete native reference in
which Center changes live context and installs later runway/RCI tiles. Actual
native utility initialization runs on the same six planes, saved building counts
and scratch as Session.Load; projected entry owners match before the first tile.
The pass starts at (0,0), visits 1,024 tiles and returns through its real footer.

The admitted highway at (4,4) calls Center, which clears that highway, changes
rotation from 0 to 1, changes population to 0, installs a powered DD runway at
(4,8), and installs an unpowered abandoned RCI tile at (4,12). CRT/feedback are
explicitly replaced with 159/9 at that host boundary. The real no-op removal,
bitmap entry, parent return and maintenance notice follow. Session observes
Center/Entry/Tail in order, checks the notice count, and keeps committed owners
and calendar unchanged during all three boundaries.

The RCI fixture selects the first state2, positive-class building from the
original provider at runtime. It uses the original entry corner mask and adds
the corresponding original weight to scanTotals[7]. This path needs no transport
scratch or building renewal because the tile is unpowered. The airplane is
created using the callback's live rotation and therefore orientation 2. Numeric
transport/entity/RCI rules are not replaced by synthetic lookup contents.

The packet extends the [metadata callback reference](growth-scheduled-callback.md)
with all eight scan totals, live rotation/population, all nine vehicle fields,
and four diagonal bounds. The inherited packet includes four growth maps,
building counts, XTHG/XTXT/XMIC, three statistics maps, three random streams and
dirty rectangle. Unused maps, complete utility scalars, message queue contents
and other redraw fields remain outside its parity claim. No positive F7,
powered transport, renewal, live rendering or complete-month claim is made.

Four literal stack/register fills agree. A negative control replacing the cached
corner mask with the live rotation's mask loses the RCI contribution and changes
the exit owner hash. A second control retaining rotation 0 creates orientation 0
and changes the exit hash. The first candidate is deliberately the only RCI
contributor, so swapping masks cannot merely move an equal contribution to a
second tile while leaving final totals unchanged. Actual airplane helper arguments
are checked at (4,8,2).

Shared harness synthetic minimum zoom, sprite extent and dirty lookup spans are
restored from the original PE before execution. Host Center, bitmap acquisition,
CRT TLS and USER32 rectangle union remain explicit adapters. The active-view
getter, no-op removal, notice, original RCI branch, aircraft creation, random
code and traversal execute. Pixel metrics are mapped but not used by this path.
The header contains only computed entry/exit hashes; no extracted lookup contents
are tracked.

Run `python tools/probe_win32_growth_scheduled_context.py --exe
work/win95/simdemo.exe --out work/m1/growth-scheduled-context`.
The local raw capture is 185,646 bytes, SHA-256
`13ddcb0be2f4b53da03ffc1dd2dd89ab372de14108c3b369519d1acd262cdb90`. The growth pass executes 690
distinct native instructions, separately from utility initialization.
Targeted builds pass. SimulationSession passes Debug (4.60s), Release (0.93s),
and separate asset-free Debug (0.30s). No production simulation algorithm changed.

Review identified a gap in checking public visibility while Center was claimed.
The test now asserts the public packet and calendar after edits while claimed
and immediately after resolution, before advancing. Final review reports no
remaining material findings. Remaining Task4
work includes original-provider positive F7 and other scheduled mixed child
trajectories; complete-month/cross-phase, movement, Win32 callbacks and
multiyear/live M1 acceptance remain open.
