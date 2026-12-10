# Original simulation reference captures

Status: M1-05 in progress. A bounded native integer pass and separate structural
calendar-boundary captures are reproducible. Full post-load capture remains open.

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

Capture the stages and adverse cases in [state-initialization.md](state-initialization.md),
including additive scratch provenance, initial utilities before recount, graph and
label defaults, full wrapper completion, RNG initialization and UI decision effects.
Use the ordinary/month/year guard matrix in [schedule.md](schedule.md). For any
pass that cannot execute in isolation, record a bounded runtime procedure and
which outputs remain uncaptured. M1-06 and dependent simulation implementations
remain gated by these references.
