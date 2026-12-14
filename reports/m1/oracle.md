# Original simulation reference captures

Status: M1-05 capture foundation complete; independent gate review passed. Bounded integer/initializer probes,
native load/RNG captures and ordinary/month/year live dispatch captures are
verified. Unexecuted guards and their bounded follow-up methods remain explicit.

## Reproduce

```powershell
python tools/probe_win32_simulation.py --exe work/win95/simdemo.exe --city work/win95/DEMOCITY.SC2 --out work/m1/oracle
```

Optional research dependencies are `pefile` and Unicorn. The executable must match
SHA-256 `4aa2e3a2c11cea2ceb0a2475042623bdcddbbc631d4fc874bf51fadb4fd58ff0`.
Original binary/assets and generated captures remain outside tracked source.

## Native integer-pass capture

`00449DD0..00449E19` executes the actual 64×64 XTRF decay routine. No callee is
stubbed. Host adapters decode the city's XTRF chunk and supply row pointers and a
return stack. Neither adapter supplies an asserted output. The pass has a
300,000-instruction limit; any execution outside its code range or writes outside
the traffic buffer, traffic total and scratch stack fail the capture.

Two inputs are used: all 256 possible byte values repeated across 4,096 positions,
and the demo's decoded XTRF map. Expected outputs are computed independently as
`v - floor(v / 4)` for each unsigned byte, plus their sum. All 4,096 output bytes
and the native total must match. The total starts as a nonzero sentinel, so failing
to reset it cannot accidentally pass. Game and feedback RNG globals receive
explicit seeds and must be unchanged. The routine does not access CRT TLS; this
does not establish general CRT RNG behavior.

Each case runs twice from fresh mapped PE memory, and the complete capture record
must match. These are isolated-pass references, not proof that the supplied chunk
is identical to the original city's later in-session traffic map.

## Structural boundaries

Ordinary step 9618→9619, month step 9624→9625, and year step 9899→9900 execute
the original dispatcher with **all callees stubbed**, using the M1-03 probe.
Calendar outputs and call target sequences are checked, then repeated on a fresh
machine. Only the separate integer-pass captures execute traffic arithmetic.
The boundary captures do not execute annual accounting, UI decisions or any other
simulation pass and cannot be cited as integrated evolution.

## Manifest contract

`reference.json` uses format `m1-original-reference-v1`:

- Binary and city SHA-256 identify input artifacts.
- `scope`, `adapters` and `unexecuted` distinguish native execution, substitutions
  and paths that remain unverified.
- `integer_passes` records entry point, decoded input/output hashes, total,
  minimum/maximum, observed instruction count/bound, seeds and final RNG globals,
  callee substitutions and number of byte comparisons.
- `structural_boundaries` records before/after steps, derived calendar and the
  original call sites, resolved targets and argument snapshots. Environment
  defaults and all stubbed call behavior are defined by `probe_win32_dispatch.py`.

Future references must add their own snapshot stage and explicit environment /
decision policy; a native post-load reference must not reuse the structural probe's
synthetic zero/default globals as evidence of actual original initialization.

## Coverage boundaries

Actual ordinary/month/year captures below provide live evidence alongside the
structural probe. Full domain-pass recovery remains assigned to later M1 tasks;
the capture foundation does not implement those passes or approve guessed inputs.
The unexecuted guard table gives concrete bounded follow-up methods and owners.

## Actual runtime load capture

`tools/capture_win32_load.py` is a Windows x64 Python debugger for the original
32-bit process. It checks the executable hash, starts one owned process, handles
native and WOW64 breakpoint exception codes, and applies the runtime image-base
delta to preferred addresses. One-shot breakpoints restore the displaced byte and
instruction pointer before continuing. The debugger supplies no heap, city, RNG
or simulation output values. It terminates its own process and waits up to five
seconds for exit, including on failure. Capture paths must stay under ignored
`work/m1`; a finite positive observation timeout is mandatory.

```powershell
python tools/capture_win32_load.py --exe work/win95/simdemo.exe --out work/m1/runtime-load --timeout 180
python tools/verify_win32_load.py --exe work/win95/simdemo.exe --city work/win95/DEMOCITY.SC2 --capture work/m1/runtime-load
```

The original installation must have valid application-profile registration and
asset paths. For the observed runs, the existing profile under
`HKCU\Software\Maxis\SimCity 2000 Win95 Demo` was backed up privately, supplied
temporarily with a comparison mayor and HOME/DATA/GRAPHICS/CITIES/SOUNDS/MUSIC
paths to the local assets, then restored and compared recursively for exact
equality. The private helper and backups remain under `work/m1`; the debugger
itself does not modify the registry. No display settings were changed.

Through the normal original UI, acknowledge its non-256-color notice if shown,
then select **Load Demo City** in the startup dialog. Enter alone selects New City
and is not a substitute. A visible startup state is required; failed observation
attempts remain marked failed and are not reference captures. The deadline covers
both startup and these UI steps. Do not operate on another existing game process.

| Preferred site | Snapshot stage |
|---|---|
| `00425828` | City allocations completed, before allocator return cleanup |
| `004289F6` | MISC assignments finished, before buffer free |
| `004292BA` | All chunks loaded, before post-load initialization |
| `00429351` | Initial power/water calls completed |
| `0042798C` | Additive scratch postprocessing completed |
| `00427991` | Building recount completed |
| `00427998` | Graph maxima derived, before label normalization |
| `00427369` | Availability refresh completed in file-open wrapper |
| `00426B3C` | File-open wrapper returned to demo-open caller |

The last stage precedes the remainder of demo-open UI publication; it does not
claim a completed rendered frame or an executed simulation tick.

Successful baseline captures are private `work/m1/runtime-load-12` and `-13`.
The expanded `-13` capture verifies 162,960 loaded chunk bytes, 1,045 assignments
across the 97 MISC groups, all 256 recounted building IDs, all 16 graph maxima and
all 256 normalized label records. Direct assignment addresses are checked after
rebasing; indirect addresses must match pointer values in the captured globals.
Every consumed block must have matching manifest size/hash metadata. Removed
block metadata and wrong destination addresses are rejected by negative checks.
The capture/verifier passed independent review after correcting cleanup scope
and required-block/address checks. A short-timeout failure check also verifies
that cleanup drains the owned target's exit debug event before closing handles;
otherwise waiting for termination alone can leave the debuggee stopped.

Both baselines observe eight building-ID counts changed by recount and 345 XBIT
bytes changed by initial utilities. Treasury is 967,006 and population is 9,330
through the file-open return stage. Raw service globals `004B3650` and `004B50B8`
change from 0/0 to 96/49; their complete domain semantics remain utility research.
These are observations, not independently verified utility-capacity rules.

The allocated scratch buffer contains three nonzero bytes in both observed
baselines. In these runs they occupy two signed16 cells in the region later read
by the additive initializer. Their values include allocation-dependent data and
are not a stable city-file default. The graph allocation, by contrast, is entirely
zero as established statically. Native heap residue and timing-derived RNG seeds
mean fresh launches are not identical-input deterministic references: captured
pre-state must be an explicit replay input. The isolated integer pass still proves
repeatability from equivalent inputs. M1-09 must choose and document how to model
the undefined scratch startup dependency before a canonical session is approved.

Runtime manifests record binary/city identity, rebased instruction sites, stage
ordering, all captured block addresses/sizes/hashes and nonzero-byte counts,
exception observations, timeout state and missing stages. Raw blocks
remain private. Game/feedback RNG globals are present in the global block; newer
captures also retain CRT TLS state and seed provenance as described below.
The verifier does not yet independently prove scratch arithmetic or utility rules.

## RNG initialization and TLS provenance

The expanded capture adds these one-shot native observations, without substituting
clock results, random values or TLS pointers:

| Preferred site | Observed native value |
|---|---|
| `0047F50D` | EAX at the first CRT TLS accessor return; state at EAX+20 |
| `0041EC39` | GetTickCount result before feedback seed's low bit is set |
| `0041EC49` | Separate GetTickCount result before game seed's low bit is set |
| `0041EC51` | Both game/feedback globals immediately after seeding |
| `004699CB` | Newspaper initialization's GetTickCount result |
| `00479D0E` | ECX seed argument and EAX TLS pointer before CRT seed write |

`0041EB8F` seeds game and feedback independently with `GetTickCount() | 1`;
the two clock calls must not be assumed equal. `0047F4AB` initializes a new
112-byte CRT per-thread record's state at offset 20 to 1. However, newspaper
initializer `0046998E` later stores its tick result as signed16 at `004D1FE0`
and sign-extends that value into CRT seeder `00479D05`. Its call returns at
`004699DE`. Newspaper generation can then consume CRT randomness before MISC
loading. The later newspaper formatter `00469EC6` also explicitly reseeds CRT
around text generation; this remains part of the UI/environment contract.

Private capture `work/m1/runtime-load-rng-2` records all six observations and
all nine load stages. The verifier's `--require-rng` option requires those records,
checks native sites, thread ownership, the initial seed 1, both tick-or-1 values,
and the newspaper signed16 seed and caller. Every stage's captured CRT record
must bind to the actual EAX pointer and contain the matching native thread ID.
Missing observations, a wrong TLS address and a modified CRT seed are rejected.
`probe_win32_random.py` also executes the original newspaper MOV/MOVSX/PUSH block
for six tick bit patterns, including `0x7FFF`, `0x8000` and `0xFFFF`, stopping
before the CRT call and checking the sign-extended stack argument.

```powershell
python tools/verify_win32_load.py --exe work/win95/simdemo.exe --city work/win95/DEMOCITY.SC2 --capture work/m1/runtime-load-rng-2 --require-rng
```

In that run CRT state is 1 at the allocation stage and 591,967,756 by MISC
assignment, remaining at that value through the file-open return. Thus seed 1 is
not the loaded demo's CRT state. The verifier records every observed stream state;
it does not claim to trace all intervening random calls or later reseeds.
The native feedback seed initially occupies a full 32-bit global, while its first
recurrence narrows to 16 bits. Compare the reconstructed 16-bit feedback state
with the low 16 bits of the captured raw seed; retain raw32 separately as evidence.
Deterministic session inputs must name the exact snapshot boundary and all three
stream states, together with the captured scratch pre-state and UI policy.

## Live dispatcher captures

With `--dispatch-steps N` (0..400), the debugger arms root entry `0040EB0F` only
after the demo file-open wrapper returns. At entry it captures pre-state, restores
the instruction, rewinds EIP and arms root return `0040F0BD`. At return it captures
post-state and rearms entry for the next requested step. Every original dispatcher
and callee instruction executes normally between those stops. No simulation or
UI callee is replaced. Debugging affects elapsed wall time; timing/heap/RNG inputs
are recorded rather than assumed identical across fresh launches.

The native filename argument at file-open entry `00427284` is now captured and its
file hashed. `--expected-city` names the expected reference; it does **not** select
the native input. Stage the original application's CITIES profile separately.
A native file hash mismatch fails capture before the loader proceeds. This closes
a review finding in the initial `--city` interface (retained only as an alias).
Raw file-open records and expected/actual hashes stay in the private manifest.

```powershell
python tools/capture_win32_load.py --exe work/win95/simdemo.exe --out work/m1/runtime-dispatch --timeout 180 --dispatch-steps 30
python tools/verify_win32_dispatch.py --exe work/win95/simdemo.exe --city work/win95/DEMOCITY.SC2 --capture work/m1/runtime-dispatch
python tools/make_win32_reference_city.py --city work/win95/DEMOCITY.SC2 --out work/m1/year-fixture
# Stage CITIES to year-fixture, preserving/restoring the original profile.
python tools/capture_win32_load.py --exe work/win95/simdemo.exe --expected-city work/m1/year-fixture/DEMOCITY.SC2 --out work/m1/runtime-dispatch-year --timeout 180 --dispatch-steps 30
python tools/verify_win32_dispatch.py --exe work/win95/simdemo.exe --city work/m1/year-fixture/DEMOCITY.SC2 --capture work/m1/runtime-dispatch-year
```

Private baseline `runtime-dispatch-baseline-1` captures steps 9610→9640, all 25
phases and month boundary 9624→9625. Private year reference `runtime-dispatch-year-2`
captures steps 9899→9929, including year boundary 9899→9900 and the next month
boundary 9924→9925. The fixture changes only MISC words 4 (steps=9899), 911
(settlement latch=1) and 1020 (automatic budget=1). Other chunks are preserved
byte-for-byte. This is a synthetic boundary input, not a naturally evolved year.

The live verifier checks every snapshot block's identity and native binding,
paired sites/threads, step continuity and derived calendar. It checks all eight
phase-zero scan counters become zero. At phase19 it checks all 4,096 traffic bytes,
their sum and unchanged game/feedback/CRT states. It then replays the isolated
native traffic routine twice using the captured traffic and game/feedback seeds:
both repeats must agree with the live result. CRT is not accessed by that leaf
routine and is independently checked unchanged in the live root snapshots.

For automatic January settlement, the verifier calculates the signed, truncated
cash contribution from all 16 captured accruals and the PE divisor table at
`004D1D40`, and checks both cash and latch reset. The year case changes cash from
967,006 to 967,027, matching the predicted +21. This validates that narrow boundary
contract; tax, expense and demand formulas remain M1-30 onward. Other pass outputs
are retained as native observations, without claiming their arithmetic has been
independently recovered. Phase21's census, demand and history calls are captured
together; later domain work can add stops at `0040EE45` and `0040EE4A` to separate
their outputs without replacing their callees.

## Adverse load and initializer references

The integer probe also executes `00427BFC` from an A5-filled label buffer and
`00427B8C` with lengths 0/1/23/24/255. All 6,400 bytes must match independently
calculated clear/clamp/copy/NUL behavior. The original memcpy `0047980C` executes;
there is no host memcpy substitution. Each case repeats from identical input.

```powershell
python tools/make_win32_reference_city.py --city work/win95/DEMOCITY.SC2 --out work/m1/load-controls-fixture --misc 6=2 --misc 388=100 --misc 389=200 --misc 30=0x8000 --misc 1028=0xffff --drop-chunk XLAB --drop-chunk XGRP
# Stage CITIES to load-controls-fixture, preserving/restoring the original profile.
python tools/capture_win32_load.py --exe work/win95/simdemo.exe --expected-city work/m1/load-controls-fixture/DEMOCITY.SC2 --out work/m1/runtime-load-controls --timeout 180
python tools/verify_win32_load.py --exe work/win95/simdemo.exe --city work/m1/load-controls-fixture/DEMOCITY.SC2 --capture work/m1/runtime-load-controls --require-rng
```

Private `runtime-load-controls-1` passes all nine load stages with XLAB and XGRP
absent, two controlled nonzero bond records, signed16 option narrowing and packed
viewport sentinel. It verifies 153,232 loaded chunk bytes, 3,328 native default
history bytes, all MISC assignments, building counts, graph maxima and cleared
labels. The post-load bond aggregate equals signed16(100)+signed16(200)=300.
These record values are controlled input bit patterns, not a recovered statement
about valid bond-interest units. Counts outside the 50-record inventory are not
approved by this reference verifier. Absence is recorded in the fixture manifest;
it cannot be inferred from the resulting zero buffers. No default is established
for other missing statistics or scratch buffers.

## Unexecuted guards and bounded follow-up

The M1-03 probe executes original dispatcher instructions for its full guard
matrix with all callees stubbed. It verifies call selection/arguments only.
The following runtime variants are **not** claimed executed here. Generate private
MISC inputs with `make_win32_reference_city.py --misc WORD=VALUE` (overrides replace
the January defaults), stage CITIES and capture the indicated number of steps
with a 180-second limit. Preserve the input fixture manifest, all RNG states,
native input hash, and any actual UI decision. An unclosed modal yields a failed
capture, never an inferred result.

| Variant / owner | Concrete controlled inputs and capture | Independent structural expectation / limitation |
|---|---|---|
| Manual budget; M1-30/34 | words4=9899,911=1,1020=0; capture1 step, record actual budget dialog choice | Budget call `00463C4E` precedes accounting; UI/feedback effects require domain recovery |
| April/August newspaper; M1-05 extension, M2 UI | words4=9674 or9774,1025=1,911=0; capture1 step; close only the observed newspaper dialog | Constructor/modal/cleanup sequence from schedule; text/CRT reseeds remain explicit |
| Bankruptcy threshold; M1-11/34 | words4=9621,5=-100000 then -100001,8=2; separate1-step captures; record terminal dialog | Only strictly below threshold calls terminal callback with argument2 |
| Milestone threshold; M1-08/36 | words4=9621,8=0,1035=2000 then2001; separate1-step captures | Strict population threshold; new index4 decision requires its own later fixture/policy |
| Automatic events; M1-30/35/40 | words4=9623,1024=0,28=0; capture1 step; retain advisory and selection outputs | Suppression bypass occurs after advisory effects; executing disasters remains M2 |
| Scenario goals/countdown; M1-11, M2 | Structural probe's exact field/width cases; native scenario setup must be captured through its scenario load path before runtime comparison | Countdown is16-bit; scenario mode is not fabricated as ordinary-city MISC |
| Annual demo interval; M1-11 | Structural interval3/2/0/-1 cases at9899; native app interval is external, not a MISC field | Guarded callback is an empty demo stub; no missing simulation algorithm |

All normal pass families can be observed without isolation using 25 consecutive
paired native steps: phase1 power, phase2 combined maps, phases3..18 residue scans,
phase19 traffic, phase20 water, phase21 census/demand/history, phase22 progression,
and phases23/24 publication/advisory. Use the phase-specific before/after blocks
and task ownership in `state-dependencies.tsv`. Domain research must add adverse
algorithm cases and independent arithmetic expectations before implementing each
pass; the foundation does not waive those later gates.
