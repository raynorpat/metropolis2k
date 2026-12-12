# Scheduled positive cached F7 evidence

The canonical Session phase3 pass now matches a positive original-provider F7
reference, composed with callback-installed aircraft and abandoned RCI. It uses
the same actual native utility initialization and projected post-Load entry
owners as the [scheduled context reference](growth-scheduled-context.md).
The native 00429D26 starts at (0,0), visits 1,024 tiles, executes its footer once
and returns normally. Four literal stack/register fills agree.

At entry, F7 count is zero and population is one, so the original predicate is
true. Center clears the highway, changes rotation to 1, sets population to zero
and F7 count to 100, and installs later DD/abandoned-RCI/construction tiles.
The live F7 predicate is now false. CRT is explicitly set to 958 and feedback to
9. The construction fixture selects the first original state1 building whose
class satisfies `(class & 2) != 0`, and places four source cells at x=4..5, y=15..16. Only (4,16)
is on the scheduled traversal, with the captured entry corner marker.

The real 0042B630 helper is called once at (4,16). All four original tile writes
produce F7, set flags E0, and assign corner markers using the live rotation1 row.
Final F7 count is 104; the raw callback-installed source count becomes -4, since
the callback did not increment its saved count. Session checks those exact
cells/counts and the complete projected entry/exit owner hashes, including eight
scan counters, all nine vehicle fields, all three RNG streams and dirty/bounds.
The airplane still uses live rotation, while the preceding abandoned RCI still
uses the captured entry mask. Original tables remain in the supplied executable.
Only computed owner hashes are tracked in the expected header.

The Session consumer checks Center/Entry/Tail, one maintenance notice and private
publication, including after Center edits while claimed and immediately after
resolution. The native live-gate negative control replaces only the cached gate
with false. It executes the real alternate renewal path and must reach the same
next-tile boundary without producing the positive F7 witness. Only the exact
positive-witness failure is accepted; an unrelated code/resource error fails the
probe. The control stops at that boundary and does not claim a complete alternate
pass. Four positive tile-writer arguments and the aircraft helper arguments are
also checked.

Adapters and packet exclusions are inherited from the context reference: Center,
bitmap acquisition, CRT TLS and USER32 union are host adapters; queue contents,
unused maps, complete utility scalars and unrelated redraw fields are outside
this packet. This does not prove powered RCI transport, full-month scheduling,
physical removal frames, movement or live/multiyear acceptance.

Run `python tools/probe_win32_growth_scheduled_f7.py --exe
work/win95/simdemo.exe --out work/m1/growth-scheduled-f7`.
The raw local capture is 185,646 bytes, SHA-256
`a0347522fa92b487894b0f82c8c4f1bc49f0523a6c277293f9bace8bb8a510a5`. The growth pass executes 902
distinct native instructions, separately from utility initialization.
Targeted builds pass; SimulationSession passes Debug (4.70s), Release (0.94s),
and separate asset-free Debug (0.24s). No production algorithm changed.

Fresh review reports no material findings. Task4 remains open for other mixed scheduled child
trajectories, followed by Task5 complete-month/cross-phase proof and remaining
movement, Win32 callbacks and multiyear/live M1 acceptance.
