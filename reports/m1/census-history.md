# Census totals, traffic decay and graph history

This extends M1-21/23, M1-24/25 and M1-40 with bounded numeric contracts.
It does not recover the complete phase21 demand, macro/demographic, event,
terrain-mutation or weather paths. Phase21 must remain unsupported until all
its actual work is translated. Phase19 is a complete independently callable pass.

Target SHA-256:
`4aa2e3a2c11cea2ceb0a2475042623bdcddbbc631d4fc874bf51fadb4fd58ff0`.
Fresh listing comparisons matched census prefix60 instructions/205 bytes,
traffic27/74 and history250/853. All code runs without substituted calls or
computations. Repeated captures compare entire outputs before publication.

## Census globals:0045896E..00458A3B

This is a block after the opening presentation callback of00458959 and before
its floating demand calculation. The oracle supplies the original frame/stack
layout and explicit x87 control027F. The block executes FP scratch accumulation
for the following demand stage, but only integer global outputs are compared
or reconstructed. It establishes no x87-demand precision or whole-function parity.

* Overwrite scan slot0 with the wrapping uint32 sum of slots1..6. Slot7 is not
  included; preserve slots1..7. An existing saved slot0 is not added again.
* New population004B3674 is slot0*10 modulo2^32. Compare against old population
  **unsigned**. Reset both decrease004B3DA8 and increase004B30CC, then store the
  corresponding difference. Add new population to accumulator004B31F0 modulo2^32.
* Write three wrapping paired sector-unit totals behind pointer004B3530:
  slots1+2,3+4,5+6. These are first/second/third RCI scan units. Do not silently
  substitute physical jobs counts or derive them from the displayed population.

The scan producer00429D26 uses zone nibble, rotation marker eligibility, zone
building class/state and original scan weights. Developed and abandoned units
take different destinations. The full producer—including preceding route,
service, mutation and RNG gates—is still the scan/growth workstream. This
finalizer consumes the retained counters, preserving a loaded partial month;
it does not rescan every footprint or claim the producer is implemented. The
following demand stage accumulates unsigned slots3..6 individually in FP scratch;
its denominator must not later be guessed from already-wrapped sector pairs.
The new derived period totals are unavailable until this finalization runs.

## Complete traffic decay:00449DD0

For each64x64 XTRF byte in x-outer/y-inner order, store `v - floor(v/4)` and
sum the **new** values into uint32 traffic total004B52F4. Values1..3 persist;
this is not `floor(3*v/4)`. The maximum output byte is192 and maximum sum786432.
There is no random, route, terrain, power or funding input in this function.
This saved total is already owned by state.statistics.traffic (MISC12); it is
not a finance expense scalar. Phase19 precedes water20 and the phase21 graph call.

## Complete graph update:0040F3DC

Require explicit current sector totals, utility metrics, graph maxima and the
native month/elapsed-year context. History is16 series by52 signed32 samples.
Raw uint32 arithmetic is narrowed to signed32 bit patterns when stored.

First shift monthly indices11 down to1. Produce index0 for each series:

| Series | Native value |
|---|---|
|0|scan0*10 plus regional supplement and facility bonus, wrapping32|
|1|sector0*10 plus signed supplement/2|
|2,3|sector1/2*10 plus signed supplement/4|
|4|traffic total divided unsigned by account amounts10+11+12+1, wrapping32 divisor|
|5,6,7|pollution/value/crime total divided unsigned by active divisor|
|8,9|100 minus power/water metric, wrapping32; no extra0..100 clamp|
|10,11|saved/current selected-cohort support averages B/A, retaining raw bits|
|12|abandoned scan share below|
|13,14|regional quantities B/A, retaining raw bits|
|15|regional controlA sign-extended from its low16 bits|

Facility bonus uses signed16 tile counts FB,FC,FD,FE: sum, signed /16 toward
zero, then `(count-140)*20000` only above140. Regional supplement004B20C4 plus
bonus wraps32 **before** signed division by2/4. Active divisor is signed16
004B1FB4 /4 toward zero, sign-extended and incremented, then used as unsigned
DIV bits. Negative loaded patterns are not simply clamped. Abandoned share is
the low32 product scan7*100 divided unsigned by wrapping `scan0+scan7+1`;
update both series12 and existing owner support.native004B31F8.

Maxima preserve the original asymmetry:0..3 all receive signed
`max(oldMax[0],newSeries0)`;4..7 share a signed maximum seeded with zero and
considering both old maxima and new samples;8..15 update individually. Then
maximum13 is raised to maximum14 if necessary, without changing14.

For January or July (month0/6), shift31 down to13 and set12 from the new index0.
For January when the **signed16 elapsed year**, not calendar year, is divisible
by5, shift51 down to33 and set32 from the new index0. The remaining samples
are preserved; there is no generic whole-array shift. No RNG is called.

## Reference corpus and failure policy

```powershell
python tools/probe_win32_census_history.py --exe work/win95/simdemo.exe --out work/m1/census-history-native
```

Census covers each scan slot, ignored saved sum/abandoned slot, increase/decrease,
unsigned comparison, pair/product/accumulator wrap and a second finalization.
Traffic covers all256 byte values, zero/max, asymmetric corners and a second
decay. History covers month/year windows, signed negative elapsed years,
facility thresholds, signed odd supplement rounding, unsigned divisors,
signed extrema/complements, exact maxima coupling and untouched history ranges.

Three malformed history inputs fault the original at DIV0040F521 (inventory),
0040F54C (active divisor), or0040F61A (abandoned share). They have fault manifests,
not numeric output binaries. Reconstruction rejects these before mutation;
that transactional error policy is distinct from undefined native division.
Missing required derived state likewise must reject, never substitute zero.

All byte outputs use explicit little-endian packing: census60 bytes (eight
scan words, population, accumulator, decrease/increase, three sector words),
traffic4100 bytes (total then full plane), history3396 bytes (all832 samples,
16 maxima, abandoned-share word). Input SHA-256 covers each generator's complete
declared fixture; history scalar settings are packed as32-bit fixture values
even where the native binding narrows to16. No C++ padding is part of a digest.
Original assets and captured outputs remain ignored local evidence.

## Reconstruction scope and verification

Population.cpp finalizes the integer census outputs and assigns one optional
CensusPeriod owner for the three sector totals and increase/decrease fields.
Traffic.cpp implements the complete phase19 decay and the existing traffic-total
owner. History.cpp stages all metadata and prevalidates every native divisor
before publishing graph/maxima/share changes. No original table assets are needed
for these numeric kernels when their explicit typed inputs are supplied.

All43 defined native outputs match C++ (15 census,5 traffic,23 history), with
three additional native divide-fault cases rejected without mutation. Native
captures repeat all46 cases twice; all binary lengths, hashes and fixture input
digests were recomputed. Five pre-capture rejection controls protect wrong-image,
nonprivate output and JSON/first/last source aliases, preserving executable bytes.
The first C++ build failed for missing APIs, then the reference checks passed.
A session integration test failed while19 was unsupported, then passed after real
phase19 dispatch. It verifies XTRF-only change reporting, sum786432 for all255
inputs, no flag/RNG changes, progression19→20, and explicit failure at21 without
publishing a partial census period. Research and implementation reviews found
no actionable defects. M1-21/23/24/25/40 remain open for their larger scope.

Important remaining phase21 gate: opening callback0041E9FA is not a safe no-op.
It reads app speed at004B6D74 and an external object's state, and can consume
one or two CRT draws before invoking0041EAE9/0046FF3A. Numeric census captures
start after this callback and claim no such compatibility work. Its guards,
effects and draw order must be recovered before enabling the full phase;
audio presentation being M3 does not authorize dropping those draws.

## Defined native output ledger

| Kind | Case | Passes | Full FNV-1a32 / native fault |
|---|---:|---:|---|
| census | 0 | 1 | F1FC1875 |
| census | 1 | 1 | 4131DC56 |
| census | 2 | 1 | 2744FC96 |
| census | 3 | 1 | BA919EC4 |
| census | 4 | 1 | F4B2EE54 |
| census | 5 | 1 | ADE41A94 |
| census | 6 | 1 | 2C706224 |
| census | 7 | 1 | C151B664 |
| census | 8 | 1 | 4DB4DF74 |
| census | 9 | 1 | 10505C7E |
| census | 10 | 1 | BC5B4564 |
| census | 11 | 1 | B0B92CF5 |
| census | 12 | 1 | DCCFAC8E |
| census | 13 | 1 | 6AE77F50 |
| census | 1 | 2 | 46BD8C7C |
| traffic | 0 | 1 | A45C0843 |
| traffic | 1 | 1 | 9B5D3515 |
| traffic | 2 | 1 | B2FC7829 |
| traffic | 3 | 1 | 3BD52B91 |
| traffic | 0 | 2 | EFC2D077 |
| history | 0 | 1 | F14EB10A |
| history | 1 | 1 | 10A951D4 |
| history | 2 | 1 | C56C1EDF |
| history | 3 | 1 | 08089130 |
| history | 4 | 1 | 9D545F5E |
| history | 5 | 1 | B51AD015 |
| history | 6 | 1 | 5D8E9FF9 |
| history | 7 | 1 | B9AF5D86 |
| history | 8 | 1 | E0E1F647 |
| history | 9 | 1 | DIV@0040F54C |
| history | 10 | 1 | DIV@0040F521 |
| history | 11 | 1 | DIV@0040F61A |
| history | 12 | 1 | 04C456C5 |
| history | 13 | 1 | BBFE9620 |
| history | 14 | 1 | EBCF5062 |
| history | 15 | 1 | 82C91840 |
| history | 16 | 1 | 64E22956 |
| history | 17 | 1 | D82E56E1 |
| history | 18 | 1 | 1B2D1E50 |
| history | 19 | 1 | 3AB1F201 |
| history | 20 | 1 | FD4B26A8 |
| history | 21 | 1 | E8908738 |
| history | 22 | 1 | 2EE99D17 |
| history | 23 | 1 | ADEC301B |
| history | 24 | 1 | 3DF1A98E |
| history | 25 | 1 | 8116712F |

All26 Debug and Release CTests pass, including the existing render and MFC
launch/lifecycle checks. Census, Traffic and History also pass in the asset-free
build. These numeric contracts add no completed whole-plan task: census producer,
routing, full phase21 and growth/finance reconciliation are still open.
