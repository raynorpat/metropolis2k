# Demo timer event generator

`GenerateDemoEvent` reconstructs complete00462F5B using the existing typed event,
location and independent random-stream owners.00407ADC reaches it during the
demo countdown, including while the removal wait dispatches WM_TIMER messages.
This supplies a real simulation-affecting callback for eventual wait integration.

Unlike normal phase24 selection, the demo generator ignores existing pending and
suppression values, repeatedly draws until a permitted event is selected, clears
suppression, and replaces pending. It does not execute disaster physics. Facility
and support gates test nonzero raw values; negative signed building counts qualify.
Uniform coordinates consume Y then X. Category12 uses viewport coordinates;
category15 consumes Y then X and narrows each centered coordinate to signed16.

Pollution scans X outer/Y inner. A qualifying score is at least150 and strictly
greater than the last **accepted** peak. Its feedback draws test acceptance, then
choose X jitter and Y jitter. A later accepted invalid candidate replaces an
earlier valid one and causes the entire category to retry; no fallback occurs.
Each pollution attempt resets only location X to-1. Rejected attempts retain this
side effect, so a subsequent locationless category9/10/16 preserves X=-1 and the
previous Y. Empty/no-accepted scans also retry. The native reads scratch before
checking its zero peak, but zero peak guarantees retry regardless of those bits;
the reconstruction never reads uninitialized C++ storage.

RNG, location, pending, suppression and effects publish together on success.
Missing reached XPLT rejects without publishing even after earlier retry draws.
No fabricated retry bound changes the native stream or category selection.

## Reference

`tools/probe_win32_demo_events.py` pins executable SHA256
`4aa2e3a2c11cea2ceb0a2475042623bdcddbbc631d4fc874bf51fadb4fd58ff0`.
It executes all original decision instructions and real CRT, feedback and signed
coordinate helpers. Only the CRT TLS lookup is adapted to an isolated owner.
Instruction and write guards constrain execution; no event decisions are mocked.

All127 profiles repeat identically across four stack fills plus a second run of
each. The508 serialized output packets cover164 instructions, combined FNV1a
`12B53BBD`. C++ independently constructs and hashes each input, then compares the
native output hash over CRT/feedback state, draw counts, suppression, pending and
both32-bit coordinates. The game stream and pollution map remain unchanged.
Coverage includes every initial category, empty scans, threshold and peak ordering,
invalid final candidates, raw gate values, viewport wrap, overwriting existing
events, and pollution-reset X surviving into a locationless success. Separate
missing-owner controls prove rollback both on the first category and after a retry.

```powershell
python tools/probe_win32_demo_events.py --exe work/win95/simdemo.exe --out work/m1/demo-events
```

The generated `demo_events_expected.h` matches the tracked fixture. The fixture
contains hashes and synthetic seeds; original payload tables are not tracked.

## Remaining timer integration

The full00407ADC heartbeat still needs countdown/modal notices, pacing/palette and
audio callbacks composed in source order. This generator alone does not establish
heartbeat parity or provide a live WM_TIMER/removal wait adapter. AnnualMicro and
phase0 remain gated on real callback composition.

Verification: successful Debug/Release builds followed by all75 CTests passing
(221.26s Debug,57.09s Release). The focused asset-free test passes. Native fixture
regeneration matches exactly; Python compilation, whitespace checks and fresh-
context design/implementation/provenance review pass.
