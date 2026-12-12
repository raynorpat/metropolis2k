# Scheduled callback edit and metadata evidence

A canonical phase3 Session pass now matches a native 00429D26 reference with
actual callback edits and later metadata processing. Both start at (0,0), visit
all 1,024 tiles, execute the footer once and complete a normal return. Native
004292BA runs first with the same explicit scratch, six input planes, saved
building counts, weather and CRT seed as Session.Load. The projected post-load
entry owners match before any growth work.

At (4,4), Center clears the admitted highway and installs FB at (4,8). The real
native no-op removal then acquires a bitmap, returns to the parent, and calls
notice 39. When the pass reaches (4,8), metadata occupancy changes from A5 to 3.
The Session consumer observes Center, Entry, Tail in order at the registered
receiver, asserts one maintenance notice, and verifies that the committed city,
calendar and projected owners remain unchanged at every callback boundary.
Completion publishes the later metadata update. Omitting Center's FB edit is a
native negative control and preserves A5 instead, with a different exit hash.

The compared packet includes XBLD/XBIT/XZON/XUND, all saved/recounted building
counts, XTHG/XTXT/XMIC, XVAL/XCRM/XPLT, game/feedback/CRT and dirty rectangle.
Message queue contents, unused maps, other frame fields, notice suppression
policy and complete utility scalar parity are outside this packet. Notice
invocation is explicitly checked on both sides; queue writes are suppressed.
This is a no-op removal trajectory and does not establish painted frames,
nested removal, callback-installed RCI/F7/aircraft, live host or multiyear parity.

The shared native harness seeds synthetic lookup inputs for its existing corpus.
This probe restores the original minimum zoom, sprite extents and surface/
underground dirty lookup bytes from the supplied PE before execution. Original
providers are retained, not exported. Synthetic pixel metric storage remains
mapped but is not reached by this no-op path. Center and bitmap acquisition are
host adapters, as is the CRT TLS getter; the native active-view getter, removal, notice, metadata, random
and traversal code execute. Receiver, coordinate, call-site and null-owner
sentinel checks bind the route. Four literal stack/register fills agree.

Run `python tools/probe_win32_growth_scheduled_callback.py --exe
work/win95/simdemo.exe --out work/m1/growth-scheduled-callback`.
The raw local capture is 168,712 bytes with SHA-256
`f723c4fca635ea8a60dfb7dc025a8da0437619de31172b03fb7bc9729a433fd8`; 333 distinct native instructions execute in the growth pass, separately from initialization.
Only computed entry/exit hashes are checked in.

Review found and corrected inherited lookup overrides and the missing Session
notice assertion; the CRT input now follows the native initializer output.
Final targeted builds pass. SimulationSession passes Debug (4.41s), Release
(0.93s), and separate asset-free Debug (0.25s). Final review reports no remaining
material findings. No production simulation algorithm changed.
