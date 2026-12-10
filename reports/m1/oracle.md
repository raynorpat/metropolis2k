# Original simulation reference captures

Status: M1-05 in progress. A bounded native integer pass and separate structural
calendar-boundary captures are reproducible. Nine original runtime load stages
have now been captured, including native RNG initialization and CRT TLS state;
adverse inputs and live dispatch guards remain open.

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

## Remaining M1-05 gate

The ordinary/month/year guard matrix and adverse/default cases remain open;
the baseline runtime load procedure below is now established.

Capture the stages and adverse cases in [state-initialization.md](state-initialization.md),
including additive scratch provenance, initial utilities before recount, graph and
label defaults, full wrapper completion, RNG initialization and UI decision effects.
Use the ordinary/month/year guard matrix in [schedule.md](schedule.md). For any
pass that cannot execute in isolation, record a bounded runtime procedure and
which outputs remain uncaptured. M1-06 and dependent simulation implementations
remain gated by these references.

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
