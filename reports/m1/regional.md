# Phase21 regional and neighbour updates

Status: `00459429..004597C0` recovered and translated. Industry and cohort kernels
are implemented separately; full phase21 integration remains open. The source
function continues through `0045A256`; this report does not claim its full
behavior has been reproduced.

## Evidence and scope

```powershell
python tools/probe_win32_regional.py --exe work/win95/simdemo.exe --out work/m1/regional-native
```

The probe pins the original Win95 SHA used throughout M1 and executes the
original instructions, including `__ftol`, CRT arithmetic and notice insertion
`0046B500`. The only function adaptation supplies the CRT TLS pointer through
`0047F4AB`. A mapped FS:0 chain permits original SEH setup/restoration; successful
captures verify that it returns to its initial sentinel. Supplied environment
is CW027F/FDIVflag0, matching the observed original profile in `finance-demand.md`.

Notice priorities and nine initial records are explicit synthetic inputs, not
claimed original resource data. Input identity hashes include the full fixture,
priority bytes and queue bytes. Instruction guards enumerate actual boundaries
from the pinned PE; write guards restrict regional/control values, neighbours,
CRT state, queue, stack and the SEH slot. A bounded100,000-instruction run stops
before the industry/calendar calculation at `004597C0`.

The115 fixtures each run twice. They visit335 original instructions and produce
113 defined120-byte outputs. Two additional cases raise native integer divide
exceptions, verified by both Unicorn's `UC_ERR_EXCEPTION` and the faulting IDIV
address. Undefined cases do not publish binaries. A preexisting binary for a
newly observed undefined case causes rejection before any prior output changes.

Output packing, little endian: regional A/Bu32, control A/Bu16, neighbour A4u32,
neighbour B4u32, CRTu32 and nine8-byte notice records. Outputs/manifests remain
under ignored `work/m1/regional-native`. Outside-root, wrong-image, source-alias
and stale-fault-output controls pass, preserving prior references unchanged.
Python compilation passes. C++ translation and its checks are described below.

## Native arithmetic and ordering

The regional state already has typed owners: quantity A/B at `004B3528`/
`004B3C14`, low16 controls A/B at `004B3538`/`004B2DBC`, and four neighbour
quantity A/B arrays behind `004B3910`/`004B3404`. All raw32 arithmetic wraps;
controls are interpreted as signed16 by their consumers. `ftol` below denotes
the original signed64 truncation followed by consumption of its low32 bits.

1. Compute A's change from unsigned A times signed control B times the binary64
   coefficient at `004C28E8` (approximately1/1200), preserving native stores and
   operation order. Add at A<=5,000,000; subtract above that threshold.
2. Compute B's change from unsigned B times the signed16 factor indexed by
   control B at `004D13E8`, times the same coefficient. Add at B<=3,500,000;
   subtract above it. A negative factor can reverse the apparent movement;
   the result remains wrapping native32 arithmetic. The verified factor
   interval is indices0..3, not proof of native bounds validation.
3. Consume CRT. If `%10==0`, compute signed ratio = ftol(B / unsigned32(A+1)
   *100). This calculation uses the newly updated A/B. Then consume CRT; if
   `%5<2`, consume another draw and compare its signed IDIV remainder modulo
   signed(controlA)*25 with ratio. If less, increment the control word and
   insert notice9 using its new low byte. Consume another draw and divide
   using the possibly changed control; if its remainder is greater than ratio,
   decrement the word. A resulting zero is reset to1 without a notice; otherwise
   insert notice10 with its low byte.
4. Still within the `%10` branch, consume CRT. If `%3==0`, classify the ratio
   using boundaries45/60/75 into0/1/2/3. A changed control B is stored immediately
   and generates notice7. Subsequent neighbour calculations use this new B.
5. Visit four neighbours in order. A zero neighbour A skips its entire update,
   including all associated draws and neighbour B changes. Otherwise consume
   CRT and compute A's change using signed(controlB)+`draw%3` and1/1200. Apply
   the same inclusive5,000,000 threshold rule. If truncated change is zero,
   consume an extra CRT draw and add its low bit to A.
6. Classify ftol(neighbour B / newly updated neighbour A *100) at45/60/75.
   Unlike the global ratio, this denominator has no +1. Consume CRT and update
   neighbour B using factor[current controlB]+`draw%5`-signed(controlA)-class,
   times B and1/1200. Its inclusive threshold is3,500,000.
7. After all neighbours, consume CRT. If its low six bits are zero, consume one
   more draw, select one neighbour by low two bits and replace its A with
   ftol(A*0.75), B with ftol(B*0.5). This shock generates no notice.

Constants occupy four binary64 entries at `004C28E8..004C2900`, SHA-256
`d6d3d190e93bb6110a68f44cbbb0567415571ed481889e12635a294458d9771e`.
The four signed16 factors at `004D13E8` have SHA-256
`0fbcefd41d94c83ff9689a6985e1803382071f81ac5f46def2e04c91ec55528f`.
These are now supplied by `OriginalRegionalTables` to the arithmetic kernel below.

## Notices and undefined cases

The probe runs the actual notice helper for IDs7/9/10, retaining its suppression
checks and queue writes. Those IDs cannot reach its dialog branches. If either
`004B6B74` or `004B3914` is nonzero, queue insertion is suppressed without
suppressing the preceding CRT draws or regional state updates.

The helper searches slots5 down to0, shifts records right while their signed
priority is <= the new priority, and inserts at the resulting position0..6.
Thus only the first seven of the nine saved notice records participate. New
notices precede old equal-priority records; bytes5..7 become FF and byte4 is
the low8 parameter. The final two records remain untouched. Fixtures cover
normal,32767, equal and-32768 priorities, as well as both suppression gates.
Original priorities come through resource ID1004 in `0046954D`, followed by
16-bit transformation `00422EDC`. The prefix probe still uses synthetic priorities;
the provider described below now recovers the original resource separately.
The loader listing confirms `0046972B` pushes1004, `00469735` calls the thunk
to `004248BA`, `004697B6` publishes the result at `004B621C`, and `004697BE`
calls the thunk to `00422EDC`. A private disassembly is retained as
`work/m1/regional-native/resource-loader.asm`; extraction of the resource itself
is provided below.

## Original resource and table providers

The six8-byte records in `DATA_USA.IDX` use little-endian resource IDs and file
offsets. Resource1004 starts at160227 and ends at the next record's offset160387.
Its160 bytes are80 big-endian signed16 entries. Native `00422EDC` swaps each
word through `00422F14`, yielding the little-endian numeric values returned by
`OriginalNoticePriorities`. Priorities for IDs7/9/10 are all200. The verified
payload extent does not establish an additional native index clamp or the
contents of any allocator padding.

| Input / output | SHA-256 |
| --- | --- |
| DATA_USA.IDX | 954a9ab70926e35847a921391acb82adc29da3fcbfca6f1fa9e27e2dcf09f8d0 |
| DATA_USA.DAT | 4f77c04815c7a09eaa1ca1663b8166d12289a14ac986c1bed082d391fdb8b2ab |
| Raw resource1004 | 7b10d8d2b15119b094801f36f78111301ea1bd129fe3f0d77d4a54e8b5046ad1 |
| Decoded runtime priority bytes | 74f8a0b1ef4a40b0ac154ac204bda126fd3bd6b527118f6518d62d9c470b435f |

`extract_win32_simulation_tables.py` validates both supplied files, the payload
and decoded bytes before publishing generated output. The optional pair is read
beside the supplied executable. If both files are absent, PE tables remain
available but notice priorities are explicitly `nullopt`. A partial or changed
pair is rejected without altering previous outputs. Generated arrays stay
ignored; no original priorities are committed. CMake tracks both files along
with the executable and generator, so current configuration determines availability.

`OriginalRegionalTables` supplies the four factors and four binary64 constants
above. All16 recovered table payloads, when supplied, validate before publication.
The new extraction tests first failed, then passed with the providers. C++ byte
fingerprints are `1B3D68E0` (factors), `D2B1E34B` (constants), and `EBFCB157`
(priorities). An isolated x86 compile with current executable-only output and
the original-table macro enabled verifies that PE tables exist while priorities
remain absent. The asset-free build verifies unavailable providers despite stale
headers. Four temporary hardlink controls prove neither generated output can
alias either supplied data file; the inputs remain unchanged.

The24 simulation-table extraction checks and33 combined simulation/resource
checks pass, including either missing member, either corrupted file, independent
byte hashes and output preservation. Independent review corrected the C++ test's
initial assumption that any demo directory necessarily supplied the optional
pair. The optional notice provider does not select newspaper policy or silently
authorize omitting a notice when its data is unavailable.
All28 CTests pass in both Debug and Release. The asset-free SimulationState
check and executable-only provider compile also pass. Independent code and
documentation review found no remaining actionable issues after the optional
availability test was corrected.

Zero control A is not universally repaired before IDIV. Case50 faults at
`00459552` after three CRT draws. Case51 starts with signed control A=-1,
increments it to zero, inserts notice9(parameter0), then faults at `00459583`
after the fourth draw. A reconstruction must handle unsupported/undefined
inputs explicitly and transactionally; native partial writes before a CPU
exception are not a successful simulation result.
Conversely, case43 has control A=0 and completes because its random branch does
not reach either IDIV. Zero input must not be globally repaired or rejected in
place of checking the divisions actually reached by the staged draw sequence.

| Fixture | Native fingerprint | Evidence |
| --- | --- | --- |
| baseline0 | 1293EA99 | eight CRT draws |
| empty1 | 9876FE4F | two CRT draws; neighbours skipped |
| threshold3 | AEE96EF2 | exact A/B thresholds increase |
| threshold4 | 5EAE7E64 | one above thresholds decreases |
| notice33 | A63FA36B | notices9 then7 |
| decrement48 | 4978742F | notice10(parameter1) |
| clamp49 | BC53E3E9 | decrement to zero resets1, no notice |
| suppressed54/55 | 926580DA | same numeric state/RNG; queue unchanged |
| shock112 | 0EE31005 | selected-neighbour shrink |
| equal priority113 | 0727BEFD | new record precedes equal old priority |
| negative priority114 | 428652B4 | signed priority ordering |

## Regional implementation

`UpdateRegionalState` in `sim/Regional.cpp` now translates the recovered prefix.
It stages the full typed state and RNG, publishing regional quantities, controls,
neighbour quantities, notices and CRT state together. Failure preserves them all,
including notices inserted before a later divide fault. Game/feedback streams,
treasury, neighbour kind/C fields and the previous-sector total remain unchanged.
The original numerical profile uses binary64 operations in native order with
MSVC `/fp:strict`; non-nearest rounding and factor indices outside the verified
interval fail explicitly. Masked invalid conversion retains the native low32
result without depending on host FP exception masks/status.

`RegionalNoticeInputs` requires a priority resource plus both native suppression
flags explicitly; it has no default constructor or implicit newspaper policy.
Callers can supply `OriginalNoticePriorities()`, or explicit unavailability.
Missing priorities fail only when an unsuppressed notice actually needs them.
Suppressed notices still permit all preceding numeric updates and draws. A zero
control is checked only when IDIV is reached, preserving defined case43 while
rejecting native fault cases50/51 transactionally. No constant repair or guessed
upper clamp is introduced.

The `Regional` CTest compares all113 defined synthetic-priority outputs and both
native faults, then checks missing-resource timing, unsupported-index/rounding
rollback and preserved unrelated state. Its API test first failed for the missing
header before implementation. The synthetic priorities are explicit native
environment inputs, not a production fallback or a test-only branch.

A second native profile runs the same115 fixtures with verified original
priorities, retaining the synthetic initial queue/quantities. Reproduce with:

```powershell
python tools/probe_win32_regional.py --exe work/win95/simdemo.exe --out work/m1/regional-original-priorities --original-priorities
```

The C++ test additionally passes the actual original provider through the kernel
against profile case27's120-byte fingerprint `97DC0734`, checking the resource
and notice-insertion connection. Original-data absence remains explicit in the
asset-free test. `demographics.md` now verifies complete-boundary composition;
the full phase21 dispatcher remains open, with no successful partial phase21.
All29 CTests pass in Debug and Release, including the113 native output checks
and rollback cases. The asset-free Regional test and33 extractor checks pass.
Independent arithmetic, fixture and documentation review found no remaining
actionable issues.

## Remaining demographic work

After this prefix, `00459429` interpolates calendar-dependent industry targets,
consumes four feedback draws per industry, updates eleven smoothed industry
scores and quantities, and derives the industry concentration modifiers. Those
modifiers feed later pollution/demand passes; computing them before the current
period's demand would change the established phase order.

The population-zero branch clears all three20-cohort arrays. The nonzero branch
uses building counts and account rates, probabilistic cohort loss/aging/births,
and reconciles the census increase/decrease counters before recomputing selected
cohort summaries. The zero branch does not itself clear those saved summaries.
`industry.md` now captures that industry block through `00459B91`, including
calendar selection, repeated local modifiers and both draw streams. Its table
providers and isolated C++ translation are implemented. `cohorts.md` now records
the remaining cohort tail's native captures, divisor faults and exhausted loop;
its C++ kernel is implemented. Full phase integration remains open.
Neither this prefix nor the earlier demand kernel completes M1-30 or phase21.
