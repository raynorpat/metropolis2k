# Finance and RCI demand recovery

Status: bounded arithmetic recovered and translated. M1-30 remains open. No finance or full
phase21 implementation is claimed, and phase21 remains explicitly unsupported
by the reconstruction scheduler.

## Native scope and repeatable evidence

`tools/probe_win32_demand.py` runs the pinned original Win95 image with SHA-256
`4aa2e3a2c11cea2ceb0a2475042623bdcddbbc631d4fc874bf51fadb4fd58ff0`.
It executes `0045896E..00458D84`, including the existing census finalizer and the
actual `__ftol` routine at `0047AA40`. It begins after the callback at `00458969`
and stops before the first CRT draw at `00458D84`. No instructions or numeric
operations are substituted. Code and write hooks reject escapes from this scope.

```powershell
python tools/probe_win32_demand.py --exe work/win95/simdemo.exe --out work/m1/demand-native
```

The manifest and 82-byte outputs remain under ignored `work/m1/demand-native`.
Each output packs scan totals8u32, sector units3u32, population, accumulator,
decrease, increase, previous-sector total (all u32), account amounts3i32 and
saved demand3i16, in that order, little endian. The550 fixtures run twice
at each supplied x87 control word `027F` and `037F`:1,100 repeatable cases,
310 distinct original instructions, three real `__ftol` calls per case.
The first50 fixtures produce identical bytes under both profiles. A further500
rational-target fixtures distinguish the profiles in18 cases, each by one
demand point. Case51 yields residential demand-400 at observed `027F`, versus
-399 at `037F`. Thus the chosen precision is observable, not interchangeable.
The FDIV compatibility flag `004D3B9C`
is explicitly supplied as zero; the alternate Pentium compatibility path has
not been captured here.

Fixtures cover difficulty indices1..3; rates0..22; each of the eight policy
adjustments separately; combined policies; negative rates; signed previous
sector totals; positive/negative industry modifiers; capacity-count extremes;
unsigned census overflow; supplementary account amounts; demand wrapping;
masked zero-denominator/infinite/NaN conversion; signed tax-index overflow;
and repeating fractions around integer truncation boundaries.
Rate0..22 is an experimental table-read interval, not a proved legal UI domain.
Output containment, wrong-image and linked-output rejection checks supplement
native repetition. Independent review found an individual-output link escape;
publication now checks each target's containment and rejects aliased files.
The outside-root, wrong-image and temporary hardlink rejection controls pass;
the hardlink sentinel remains unchanged. Python compilation, diff whitespace
checks passed for the initial research slice. Translation verification is
recorded below separately from those earlier regression checks.

## Arithmetic contract

The census prefix is described in `census-history.md`. Preserve its individual
unsigned slot3..6 sum for the floating-point calculation: this is not the sum
of already wrapped paired sector totals. With `J` that unwrapped sum and `S`
the three wrapped sector totals:

1. Compute ratio = signed32(old `004B2D94`) / (J +1.0), then overwrite
   `004B2D94` with current S0. Residential target = J + signed32(S0)/50,
   with integer division toward zero before conversion.
2. Commercial target = unsigned32(population +50000) * coefficient * ratio
   * unsigned32(S2). Coefficient is the binary double at `004C28C8`, approximately
   0.000006666666666666667. Preserve the native operation/store order.
3. Industrial target = (signed16(`004B2DE8`)*0.01 + indexed double at
   `004D13C8`[signed16 difficulty]) * ratio * unsigned32(S2). If below15,
   replace with15 before applying the cap. Difficulty is loaded MISC7 at
   `004B4004`; supported index validation is still required.
4. Residential cap is150 times (signed countD5/3 + signed countD7 + signed
   countDA +10 + signed countF8); also cap at unsigned32(S1*4+500).
   Commercial cap is1500 times ((signed countDD + signed countDE + unsigned16
   markedTransportTiles)/5 +1). Industrial cap is1500 times (signed countE0
   +1 + unsigned16(`004B2FF0`)). Divisions here truncate toward zero.
5. Normalize each capped target by unsigned32(Si+1), then subtract1.0.
   Account amount becomes wrapped Si*10 plus signed32(`004B20C4`)/6 for
   residential, /12 for commercial and industrial. These are account inputs,
   not evidence of a treasury cash movement.
6. Obtain the effective tax index from the corresponding account rate,
   applying the policy adjustments below with native signed32 wrapping.
   Clamp a negative effective index to zero. The original block has no
   upper clamp before its signed16 lookup at `004D11B8 +2*index`.
7. Delta = truncate(normalizedRatio*600.0 + signed tax response).
   Add the low16 bits to saved demand, wrap as signed16, then clamp to
   [-2000,2000]. Clamping a wide sum before narrowing would be incorrect.

| Sector | Increment effective tax index | Decrement effective tax index |
| --- | --- | --- |
| Residential | policy0x2 | policy0x4000 |
| Commercial | policy0x1 | each of0x1000,0x8000,0x40000 |
| Industrial | policy0x80000 | policy0x2000 |

Actual `__ftol` saves the x87 control word, ORs rounding-control bits with
`0x0C00`, executes `FISTP` to a signed64 local, restores the original word,
and returns EDX:EAX. The Ghidra `ROUND` rendering alone is insufficient to
describe this truncation. Cases45..48 explicitly cover wrapped zero denominators
and their infinite/NaN conversion. Native masked `FISTP` returns signed64
indefinite, whose low16 bits are zero; old demand is then retained before the
ordinary signed16 clamp. The headless implementation preserves that numeric
result without deliberately raising a host floating exception.

Selected native output fingerprints, identical for both supplied profiles:

| Fixture | Output FNV1a | Saved demand R/C/I |
| --- | --- | --- |
| baseline0 | 8AB91717 | -229 / -37 /582 |
| empty1 | 439983EC | -600 / -600 /2000 |
| difficulty2 | 16318BDC | -229 / -37 /484 |
| difficulty3 | DF8C7D48 | -229 / -37 /336 |
| rate22, case26 | E3E369CE | -929 / -737 /-117 |
| demand wrap36 | 205630BE | 2000 /2000 /2000 |
| signed old total38 | F8B58E7D | -229 /2000 /-518 |
| extreme negative counts43 | 104D17D2 | -2000 /766 /2000 |

## Observed runtime floating-point profile

The follow-up original-process capture
`work/m1/runtime-load-fp-1/runtime-load.json` successfully records all nine load
stages plus26 paired dispatcher calls, covering steps9610 through9636 (including
phase21). The original demo city SHA matches the reference in `oracle.md`.
All61 snapshots report control word `027F` and FDIV compatibility flag0.
`tools/verify_win32_load.py` validates162,960 loaded chunk bytes,1,045 MISC
assignments,256 building counts, graph maxima, label records and RNG
initialization. The capture reports no failure, and the temporary application
profile was restored and compared for exact equality after owned-process cleanup.
Manifest SHA-256:
`f2d39608b9561dd6d0862f45afa9a5b329a539147e73ce86e8d76bbaba8d7b3f`.

`tools/capture_win32_load.py` requests a separate read-only
`WOW64_CONTEXT_FLOATING_POINT` buffer for these observations. Windows SDK
10.0.26100.0 `um/winnt.h` defines the flag as `0x10008` and places FloatSave's
ControlWord/StatusWord DWORDs at offsets28/32. The breakpoint-resume buffer
retains `WOW64_CONTEXT_FULL` (`0x10007`), which excludes floating-point state;
the observed buffer is never passed to `Wow64SetThreadContext`.
This establishes the profile at the recorded boundaries, not an observation
at every instruction inside the demand block or support for other FP profiles.

A private replay of the unchanged original arithmetic with phase21's captured
input agrees with the74 bytes of stable outputs after the full dispatcher call,
including all three demand values (1271/2000/2000), account amounts, population,
accumulator, sector totals and previous-sector total. The two32-bit fields for
decrease/increase have different values: arithmetic produces0/220; the full call finishes at
14/0. This is an expected scope distinction, not a full-phase parity result:
the dispatcher subsequently invokes `00459429`, whose native writes consume
and modify those counters. Its demographic work must remain ordered after
the finalizer and demand producer. Do not compare the finalizer's intermediate
counters with the end of phase21 as though they were the same boundary.

The separate derived counter `004B2FF0` is zero at all nine captured load stages,
as it was in `runtime-load-13`. Native reset `00409F06` explicitly clears it;
combined utility initialization `004292BA` recounts marked transport tiles at
`004B50D8` but does not recount `004B2FF0`. Connection placement/removal updates
the latter independently. A typed implementation must preserve this lifetime,
including reload behavior, instead of deriving it from an undifferentiated
marker count.

## Demand input implementation

`OriginalDemandTables` now supplies three independently hash-verified intervals
through the existing current-configuration asset gate. The source executable,
generated arrays and extracted payloads remain uncommitted.

| Input | Native address | Shape / encoding | SHA-256 |
| --- | --- | --- | --- |
| Tax response | 004D11B8 | 23 signed16 LE entries, indices0..22 | 0a42171a4f828064dc8a386a22d3ce86c7810dd06109a42593c7913d6ae7df71 |
| Industry factor | 004D13C8 | 4 binary64 LE entries, indices0..3 | 0a2695139ee159a62c65e790237e672faea6c7fc1b1fb57822762f98670d3f9c |
| Arithmetic coefficients | 004C28C0 | 5 binary64 LE entries | f6eaf4750f2929f783f2dddffb6a3f56e40953cae373525c78ea66d2996c9211 |

These are verified extraction intervals, not proof that native code bounds-checks
its indices or that the surrounding PE bytes are inaccessible. The provider
does not clamp inputs. Native tax adjustment `004131F7` and budget-dialog spin
handler `00414913` use0..20 for ordinary rates; `00464701` clamps the eleven
industrial component rates before averaging them. Policy changes are applied
after the account-rate read, as documented above. New-city `004266A2` stores
the difficulty selection plus1; loading retains the saved low16 bits without
validating that domain. Consumer checks and malformed-saved-input behavior
remain explicit in the arithmetic implementation below.

`SimulationState::native004B2FF0` now owns the unsigned16 counter. A successful
fresh load resets it to zero; a failed load preserves its old value, and building
recount leaves it unchanged even on a marker-filled map. This follows demo-open
`00426A53` setting engine mode10, then `00426068` calling `00409E20`, which calls
`00409F06` and clears the native counter before file loading. MISC and combined
utility initialization never derive it. Connection editing remains unimplemented;
the address-based name avoids claiming an unproved transport classification.

Three new extraction tests first failed for absent tables, then passed with
exact provenance and reconstructed byte hashes. C++ provider checks verify the
same native fingerprints, including binary64 bytes after decimal-literal
compilation, and the asset-free configuration checks explicit unavailability
despite retained generated output. State tests cover successful/failed reload
and recount behavior. The16 extractor tests pass. These input changes alone
did not enable phase21 execution.
All26 CTests pass in Debug and Release, the asset-free SimulationState test
passes, and the combined simulation/resource extractor suite passes25 tests.
Independent code and documentation review found no actionable issues.

## Census and demand arithmetic implementation

`FinalizeCensusAndDemand` in `sim/Demand.cpp` implements the bounded native block,
using the existing `FinalizeCensus` integer prefix. It stages a state candidate
and publishes census totals, account bases, previous-sector total and saved
demand together. Other accounts, treasury and unrelated state remain unchanged.
No RNG or clock is owned or consumed by this numeric kernel. The opening callback
and later phase21 routines remain separate obligations; the scheduler still
rejects phase21.

The function rejects absent original tables/utilities, difficulty outside0..3,
effective tax index outside0..22, and non-nearest host rounding before publication.
Negative effective tax indices still clamp to zero after native wrapping; high
indices fail explicitly rather than acquiring a guessed native upper clamp.
These are verified intervals, not claims about all malformed saved inputs.
The signed64 conversion is checked before C++ casting, and unsigned arithmetic
retains wrapping at the original integer boundaries. A wrapped zero sector
denominator gives the native indefinite-result low word zero. Demand addition
narrows to signed16 before applying the original-2000..2000 clamp.

Binary64 operations preserve the original53-bit order. Demand.cpp alone builds
with MSVC `/fp:strict`, preserving source ordering/rounding and disabling
contraction as described in
[Microsoft's floating-point option documentation](https://learn.microsoft.com/en-us/cpp/build/reference/fp-specify-floating-point-behavior).
The host must use round-to-nearest; unsupported rounding fails transactionally
without changing it. FP status-register identity is not an exported kernel
result. The numerical profile is anchored by the captured original `027F`/flag0
boundaries above and by fixtures distinguishing53-bit from64-bit precision.

The `Demand` CTest verifies50 complete82-byte native fingerprints plus the
41,000-byte rational sweep (500 outputs, combined FNV1a `CB864D80`) against
`027F`. It checks unavailable-input and invalid-index rollback, preservation
of unrelated fiscal state, and non-nearest rounding rejection. The test was
written before the kernel and first failed because its API did not exist.
The asset-free build checks explicit table unavailability with stale generated
output. Missing production effects are not treated as successful phase21 work.
Both Debug and Release pass all27 CTests, including the new Demand test. The
asset-free Demand test and25 simulation/resource extraction checks also pass.

## Remaining gates

- Preserve the observed `027F`/flag0 runtime profile and explicit distinctions
  from the supplied `037F` experiment. Any claim of exact arithmetic-entry
  observation requires an additional breakpoint at that boundary.
- Extend verified input intervals only with additional native producer/consumer
  evidence; preserve explicit failure for unverified saved indices.
- Recover the remaining edit-operation lifetime of `004B2FF0`. Native placement paths
  `00452E46`/`0043CC91` increment it when installing XBLD FA after a boundary
  connection purchase, while demolition paths decrement it. This is evidence
  of a derived counter, not permission to substitute a count of all FA tiles.
  Its load/reset ownership is implemented; placement/removal updates are not.
- Integrate the recovered opening callback's conditional CRT draws and explicit
  live-speed/playback-state inputs. The numeric route is implemented and verified
  by5,400 repeated native cases; no default external-state policy is selected.
  See `music-callback.md`. Deferred audio presentation does not justify omitting
  simulation RNG draws.
- Recover random terrain/rubble changes, macro/demographic updates, weather,
  availability/unlocks and required advisory/event effects in the remainder
  of phase21, including their ordering before graph history.
  `regional.md` now records115 repeated native prefix cases including actual
  notice insertion and two undefined IDIV cases. Providers and the bounded
  regional translation are implemented with transactional state/RNG publication;
  full phase integration remains open.
  `industry.md` additionally records200 repeated industry cases across four
  frame fills,196 defined outputs and the wrapped-denominator fault. Industry
  tables and isolated translation are implemented with49 native-output checks;
  `cohorts.md` now captures260 repeated tail cases:244 defined outputs,12 divide
  faults and four exhausted-population instruction limits. The isolated cohort
  kernel now matches61 defined native outputs and transactionally rejects all
  four undefined fixture families. `demographics.md` now verifies complete00459429
  composition against23 whole-function outputs, including shared state/RNG and
  late-failure rollback. The rest of phase21 and full phase integration remain.
  `weather.md` now captures the closing transition with1,156 repeated native
  cases and an isolated table-backed kernel; preceding tail RNG/effects remain.
  `notice-aging.md` additionally implements complete00469DBA with33 repeated
  native cases and original resource1005; advisory/terrain/unlock effects remain.
  `advisories.md` now implements selection through0045911D against89 repeated
  native cases, covering all21 reached IDs and the shared insertion contract.
  Terrain, the signed-year unlock scan and complete-boundary integration remain.
  `unlocks.md` now implements the signed-year scan and full numeric availability
  setter with54 repeated native cases and explicit presentation requests. Terrain,
  full-open refresh integration and complete callback boundaries remain open.
  `terrain.md` now captures the remaining XBLD evolution and tile-write helper:
  1,040 writer and2,386 evolution cases repeated with exact counts, aliases and
  CRT/write traces. Both C++ kernels now match all grouped native outputs;
  `monthly-callback.md` now records complete00458959 composition against137
  direct native outputs, including eight demo saved-input profiles and late
  failure rollback. `phase21.md` now verifies the three-call numerical boundary
  against48 joint native profiles/four frame fills, including cross-language
  entry-owner fingerprints and late history failure rollback. Schedule/session
  environment and committed-effect integration are now implemented in `session.md`.
- Attribute growth's demand consumer separately from this saved/displayed
  demand producer. Recover finance phases0/22/24, settlement, debt and decision
  behavior, then capture normal/annual/low-funds periods before declaring M1-30
  complete.

Phase22's milestone4 decision-driven map reservation0040F806 is now captured
and implemented separately in `special-area.md`:672 repeated native cases,
exact Game draws, origin-XUND checks, remembered fallback elevation and
overlapping count edits. The complete milestone/terminal path and one-time
session decision continuation remain open; this does not enable phase22.

`milestones.md` now captures and implements the surrounding0040EE54..0040EEF9
milestone block against928 repeated native cases, including original threshold
data, notice/setter/reservation/refresh order and complete-state rollback. The
scenario/bankruptcy tail and session decision continuation still prevent phase22
success. Normal/annual/low-funds finance contracts remain open.

`terminal.md` now captures and implements shared0040FE6C numerical behavior
against256 repeated native cases. It preserves raw32 flags and pre-clear ordered
sound/text/dialog requests, distinguishing scenario success from city stop.
The enclosing goal predicates/countdown and strict treasury guard are recovered
there but still need joint tail execution/composition and session publication.

`phase22-tail.md` now captures actual0040EEF9..0040F059 with real ending callbacks:
608 repeated native cases, including negative support goals, unsigned caps,
countdown wrap and both ordered double-callback paths. `UpdatePhase22Tail`
implements the numeric predicates and independent strict bankruptcy guard.
Full milestone/tail composition and one-time session decision/terminal
publication still gate phase22; scenario file/UI decoding remains M2.
