# Complete phase21 numerical boundary

The original dispatcher at `0040EE40` executes these three calls in order:

|Call site|Resolved target|Reconstruction|
|---|---|---|
|`0040EE40`|`00458959`|`UpdateMonthlyCallback`|
|`0040EE45`|`00459429`|`UpdateDemographicState`|
|`0040EE4A`|`0040F3DC`|`UpdateGraphHistory`|

`UpdatePhase21` now composes that complete boundary. All three calls share the
candidate state and RNG; only after history succeeds are city, state, RNG and
unlock/presentation effects published. Advisories consume the old graph heads
and summaries; history consumes the updated demographics. The clock remains
external: month and signed16 base-year/elapsed-year/season, plus live speed and
playback DWORD, are explicit inputs. Notice resource/option inputs are explicit.

Schedule/session integration now supplies explicit runtime inputs, derives
calendar/speed from the session's incremented live clock, returns effects only
on committed steps, and includes XBLD in city-change publication. See `session.md`
for the integration checks. Full numeric session-load availability refresh is
also implemented; see `open-availability.md`. Frontend presentation remains open.
Finance phases0/22/24, scans/growth and full M1 exit gates remain open.

## Direct native evidence

`tools/probe_win32_phase21.py` extends the monthly capture harness with initial
demographic/history owners and guarded code/write ranges. It executes the actual
dispatcher CALL instructions, original thunks and complete callees, stopping at
`0040EE4F` before the common dispatcher epilogue jump. It performs no simulated
computations and no input edits between the three original calls.

Each of48 input profiles runs twice for each of four initial stack fills
00/5A/A5/FF:192 repeated cases. Outputs are independent of fill. Forty profiles
are synthetic, including ordinary, January, July, five-year and zero-population
states. Eight use DEMOCITY's saved maps and metadata with explicit seed0..7.
Month and season are consistent within each supplied snapshot.
All192 packets have combined FNV1a `AED4D169`, covering2160 distinct native
instructions. Original monthly captures remain unchanged at `EBD64379`.

The inherited monthly guards check writes, allowed instructions, read-only
planes, inactive notices, playback, final registers, stack, SEH and x87 CW027F.
Additional checks enforce ESP=entry−4 and the precise dispatcher return address
at each callee entry. After the first and second returns, ESP, preserved
EBP/EBX/ESI/EDI, SEH and CW027F must already match their entry values. Exactly
the expected three roots and44 feedback draws execute.

The canonical additional-input packet serializes regional scalars and neighbour
arrays, industries, cohorts, selected percent, complete graphs and maxima,
building counts, statistics, utility metrics, service rates, inventory account
amounts, pollution modifier, feedback seed and month. Its SHA-256 joins the
monthly fixture identity. The C++ fixtures independently serialize the same
owners and compare per-case native input FNVs before running the reconstruction.
This prevents a matching final output from hiding an input-owner mismatch.

Each20995-byte output contains the17207-byte monthly packet after the full
phase, then regional scalars12, neighbour arrays32, industries88, modifiers4,
cohorts240, selected summaries12, feedback4, complete graphs3328, maxima64 and
abandoned share4. Original numerical owners all remain distinct. The C++ test
compares48 independent whole-boundary native fingerprints, not concatenated
component expectations. A forced missing-history-owner failure occurs after
monthly tile/advisory/unlock work and demographic mutations, and verifies that
none of them or their presentation effects publish.

Demo profiles preserve saved regional quantities/controls, neighbours,
industries, cohorts, statistics, service rates, inventory amounts and histories.
They supply playback0, transport0, connection0, utility metrics13/74, active12,
feedback4567 and explicit graph maxima `i*1000−500`. Availability uses the
controlled monthly entry masks/poison values. They demonstrate equivalent-input
boundary parity, not a captured live post-load state or multi-year simulation.

The executable and demo hashes remain those in `monthly-callback.md`. Original
bytes and native outputs stay ignored under `work/m1/phase21-native`.

## Reproduce

```powershell
python tools/probe_win32_phase21.py --exe work/win95/simdemo.exe --out work/m1/phase21-native
ctest --test-dir build -C Debug -R '^(MonthlyCallback|Phase21)$' --output-on-failure
```

Validation: all39 CTests pass in Debug and Release. Asset-free MonthlyCallback
and Phase21 tests pass their rejection paths. The final native rerun reproduces
all192 packets and `AED4D169`. Fresh-context review on the same tier identified
the intermediate-boundary and input-identity gaps; both were corrected and the
reviewer found no remaining actionable findings.
