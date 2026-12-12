# Native callback-installed RCI and aircraft growth

The original 00429D26 now runs continuously through Center, the actual general
no-op removal child, suppressed notice 39, aircraft creation, RCI admission and
its normal return after 728 staggered visits. Center changes rotation 0 to 1,
F7 count 0 to 100, population 1 to 0, CRT seed to 159 and feedback to 9, and installs
later airport and RCI tiles. These are explicit host snapshots.

The original pass captures mask 80, F7 gate true and view 02002000 before Center.
The later airplane helper receives orientation 2 from live rotation 1. RCI admits
(17,33) with zone 82 and rejects (17,37) with zone 22; its scan total is 44 at each
exact tile boundary. Positive F7 conversion is not exercised by this case.
RCI class 4, state 2 and weight 44 are explicit synthetic lookup inputs, matching
the portable asset-free test. No extracted lookup data is committed.

The active-view getter runs its original body. Center, bitmap acquisition and
CRT TLS lookup remain host adapters. Numeric removal, notice and aircraft bodies
execute. The notice is suppressed by resourcesUnavailable=1; this proves the
invocation and suppression path, not visible message insertion. General removal
sees the callback-cleared tile and returns via its real no-op path. Physical
centering, graphics and live timer parity remain outside this numeric evidence.

The portable replay compares the full owner packet plus ordered visits and host
effects, actual prologue context, per-tile RCI observations and observed callback
stage receipts. It checks pending Center/removal coordinates, receiver and animation
before applying snapshots. It rejects unexpected military effects. Game RNG 7,
ALTM and XTER remain unchanged. Candidate city, entity, census and random owners
publish only at final commit; the second commit is rejected.

Capture work/m1/growth-scan-context/growth-scan-context.bin is 87,484 bytes,
SHA-256 e6978018049722ef2606f5444484195519e2306da3ff0f4a948fd1fe51c7a078.
FNV-1a A1CC3D2F; 693 distinct native instructions. Four stack/register fills agree
literally. Twenty-five existing single-tile/whole-pass profiles preserve packets
and diagnostic rows against the committed probe under two fills after the optional
continuation support was added. The generated hash header matches its test copy.

Focused GrowthScan passes Debug, Release and separate asset-free Debug builds.
Fresh adversarial review found replay-binding, hardcoded-receipt and unexpected-
effect gaps; all were corrected and checked. No production C++ change is needed.
Follow-up: [positive cached F7 conversion](growth-scan-f7.md) is now verified.
Remaining: further mixed
vehicle/callback trajectories, complete Session wiring, frame movement, live
adapters and multi-year/live M1 acceptance.
