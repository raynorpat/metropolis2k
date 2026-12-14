# Continuous surface sprite composition

`UpdateSurfaceSprites` now composes the original surface walk, tile visibility,
XTXT routing and the recovered entity/special-marker numeric helpers. It emits
ordered sprite/shadow requests and stages XTXT, random streams, shadow mode,
dirty rectangle and effects until the entire pass succeeds. Other city fields
remain read-only. A late failure publishes none of those candidate changes.
This component requires surface mode and disabled labels; unsupported modes
reject explicitly. It does not render terrain pixels or enable phase23.

## Draw-path audit

After the initial prefixes end at0043205D/004312BD/00430554, the three surface
tile bodies have no further early return before the common XTXT check. Their
calls resolve to00471B67/00471CFE for raster output,0044395B for distance, and
finally0044012B for marker dispatch. The distance result affects terrain sprite
selection, not reachability of the marker tail. The raster leaves have no calls
and write through pixel-buffer addresses; there is no explicit city/RNG write.
An independent review checked the retained decompilation and pinned PE with
Capstone. This conclusion assumes valid, terminating sprite streams and a
normally initialized framebuffer that does not alias simulation memory. It is
not a claim that arbitrary corrupted native rendering state returns safely.

At0044012B, markers201..240 select entity records0..39;251..255 select the
special-marker helper. With labels disabled, all remaining markers have no
numeric overlay effect. The new core applies that routing only after visibility
passes, preserves within-diagonal order, and uses one shared set of streams.
Entity helpers can clear stale XTXT cells; later failures must roll those clears
back along with random draws and pending requests. Pure terrain raster work is
outside this numeric composition, rather than replaced with simulation logic.

## Native reference

`tools/probe_win32_surface_overlay.py` executes the original outer walk, complete
tile bodies, dispatcher and entity/special helpers continuously through return.
It adapts GDI DC acquisition/release, CRT TLS access and final pixel/shadow
backends. Rectangle operations run the host USER32 numeric helpers. Labels are
explicitly disabled. CPU writes are bounded to the private stack, XTXT, clip
adjustments and the recovered RNG/shadow fields; rectangle destinations are
separately checked. No other city-layer write is allowed.

The pinned executable SHA256 is
`4aa2e3a2c11cea2ceb0a2475042623bdcddbbc631d4fc874bf51fadb4fd58ff0`.
Graphics rule tables and dimensions are explicit synthetic inputs here; their
original-data providers have separate native proofs. Twelve profiles across
three zooms, four memory fills and exact repeats produce48 stable cases,
1495 distinct native instructions and combined output FNV1a `8BAF77A1`.
Fixtures cover fully culled markers, building112 bypass, overflowed coordinates,
water suppression, articulated shadow/sprite ordering, feedback and CRT sharing,
the first/last entity records, both marker boundaries, and stale XTXT clearing.
Two random-consuming specials share a diagonal with an entity, so relative
ordering is observable. Another stale marker is off-center.

An early fixture incorrectly allocated128 traffic row pointers instead of64,
overlapping XBIT pointers. That capture was discarded. The probe now checks
every row table for overlap, and the C++ test independently serializes all
numeric inputs and asserts each of the12 native input fingerprints before
comparing outputs. Output includes all16384 XTXT bytes, both affected streams,
shadow mode, dirty bounds, draw counts and the complete ordered request list.
The game stream is independently checked unchanged by the C++ test.

A negative control changes only the in-memory dispatcher comparison at004401A5
from241 to240, excluding the last entity record. Case0 changes `551044CD` to
`5993C650`. The original executable is unchanged. Reference JSON/binary output
remains ignored under `work/m1/surface-overlay-native`.

## Verification and remaining work

The initial RED build failed on the missing composition API. The continuous
native comparison then exposed the fixture overlap described above; correcting
the independently checked input layout produced GREEN for all12 profiles.
Separate late-invalid-record and missing-edge-height tests verify that earlier
RNG draws, shadow writes, dirty changes, stale clears and requests do not leak.
Unsupported-mode rejection preserves state, and a valid retry succeeds against
the native reference. Both fresh-context reviews have no remaining findings.

All53 CTests pass in Debug and Release. The new composition test also passes in
the asset-free configuration. The Python probe compiles and whitespace checks
pass. Commands:

```powershell
python tools/probe_win32_surface_overlay.py --exe work/win95/simdemo.exe --out work/m1/surface-overlay-native
ctest --test-dir build -C Debug -R '^SurfaceSprites$' --output-on-failure
```

Other view paths, label side-effect auditing, panel callbacks and scheduled
publication still gate phase23. Pure rendering UI remains outside this numeric
component. It must run at the scheduled compatibility boundary, never from an
arbitrary replacement UI repaint. Whole-scheduler evolution, finance/growth,
multi-year tests and MFC session migration remain broader M1 work.
