# Effective funding inputs (M1-07A complete)

M1-07A's early pure funding-input contract is complete. Police/fire strengths,
demographic coefficients and maintenance allocation predicates have native
reference evidence, tested loaded/default inputs and explicit read cadence.
The consumers' full map, demographic, maintenance and accounting updates remain
the later plan tasks; this completion does not claim a running city simulation.

The first implemented conversions are pure police and fire station strengths.
They read native selected rates, not monthly accrual or settled currency. Their
outputs are signed16 inputs to coverage spreading, not final byte-map values.
No coverage maps or accounting state are changed by these functions.

## Native contract

The phase2 statistics entry0045AD35 reads account5 rate (account pointer at
004B50CC +0x294) for police building0xD2 and account6 rate (+0x304) for fire
building0xD3. Both station cases require XZON bit0x80 in this caller. These
eligibility checks and spatial traversal belong to the later coverage pass;
calling the conversion alone does not establish an eligible station.

At0045B793 police computes `(signed16 modifier + 5) * signed32 rate`, retaining
the low32 bits of the product, then divides the signed result by2 toward zero.
The modifier is read from004B2DDC (MISC1039). At0045B7EC fire similarly computes
the signed32 wrapped product of rate and5, divided by2 toward zero.

If the station lacks XBIT0x40, the native path sign-extends the low16 bits of
that intermediate result **before** dividing by2 again. Coordinate bounds also
force this path when either coordinate is outside0..127. In either case the
coverage call at0045B83A passes an argument whose low16 bits are consumed as
signed by0045BE68. Powered and unpowered conversions therefore differ in
narrowing order; replacing this with a single floating-point funding multiplier
would fail signed limits and some overflow cases.

The police and fire layer pointers are004B2030 and004B3678 respectively.
0045BE68 spreads the strength;0045BE03 combines it with existing byte coverage
using its own signed16 addition and saturation. Those are separate contracts.
The rates are read when this phase2 entry reaches each eligible station, not
only during budget settlement. Accounting amount, rate and accrual remain
distinct. These conversion blocks do not read or write cash, bonds or accruals.

## Original instruction evidence

```powershell
python tools/probe_win32_funding.py --exe work/win95/simdemo.exe --out work/m1/funding/reference.json
```

The probe checks the pinned original executable hash, executes the actual
conversion instructions under Unicorn and stops before the coverage call. It
does not execute the full statistics pass, synthesize coverage results or stub
callees. The only allowed writes during execution are in the emulated stack.
The probe verifies call target-layer arguments and the signed16 strength against
an independent integer specification. It bounds each case to100 instructions.

128 cases passed: zero, intermediate/full and out-of-UI-range signed32 rates,
negative and extreme modifiers, powered/unpowered paths and invalid-coordinate
fallbacks. The valid-coordinate cases replay twice with identical results.
For modifier0/rate70, powered strength is175 and unpowered87. At modifier32767
and rate70, the corresponding results are-32628 and-16314, exposing native
narrowing. RateINT_MAX with modifier0 produces-3 and-1 respectively.

`Funding.cpp` reproduces the low32 multiplication with unsigned arithmetic and
explicit signed decoding, avoiding C++ signed-overflow behavior. It takes only
value inputs and has no access to mutable city state. The C++ test first failed
against stub conversions and then passed with the implementation. Original
reference vectors cover rounding, negative values, wrap and narrowing.

Complete Debug and Release builds and all15 CTests pass. Independent review
confirmed the conversion order against PE disassembly and exercised800 additional
deterministic randomized native conversions without finding a mismatch.

## Loaded and default input integration

The second slice loads MISC1039 into `policeStrengthModifier` with explicit
signed16 narrowing. State-based funding overloads read current account5/6 rates
on every evaluation. Tests cover the demo's loaded70/100 rates and modifier0,
selected-rate changes between evaluations, accepted signed modifier limits,
failed-load rollback, and preservation of cash/bonds/accruals during repeated
evaluation. A separate fixture supplies the native default100/100 rates and
modifier0; it does not claim to implement new-city initialization.

The default rates come from signed16 PE entries5/6 at004CE598;00409F06 assigns
those entries to account rates and resets004B2DDC to0. The extended native probe
reads those table entries and optionally decodes saved MISC input words:

```powershell
python tools/probe_win32_funding.py --exe work/win95/simdemo.exe --city work/win95/DEMOCITY.SC2 --out work/m1/funding/loaded-reference.json
```

All136 cases passed, including four default-input and four demo-input conversions.
The output records the city hash and labels host-decoded inputs separately;
neither the native loader nor new-city initializer executes in this probe.
Output cannot overwrite the supplied city, including an existing hard link.
Same-path and disposable hard-link rejection checks passed without changing
input bytes. Full Debug and Release suites pass all15 checks; the final added
modifier-limit assertions also pass in the focused Debug Funding test.
Independent review found no actionable errors in this integration slice.

## Utility computation audit

A read-only Ghidra export under `work/m1/funding-utility-audit` covers the
following call graph. All1376 exported instructions (4841 bytes) were compared
with the pinned PE and matched; calls were checked against the exported listing.

| Entry | Computational callees |
| --- | --- |
| Power00458117 | Network traversal00458250 |
| Power traversal00458250 | Queue0040F2A6/0040F2CC/0040F32C,0044890D, CRT random00479D15 |
| Water00454F2E | Network traversal0045539D |
| Water traversal0045539D | Queue0040F2A6/0040F2CC/0040F32C,0044890D |
| Queue initialization0040F2A6 | Queue push0040F2CC |
| Queue push/pop | No callees |
| 0044890D | A single RET in this demo |
| CRT random00479D15 | TLS accessor0047F4AB |

The queue is a512-entry ring of coordinate pairs; it does not read accounting
state. Power and water's computation bodies use their map layers, native counts,
weather/policy inputs and traversal counters, with no selected account-rate read.
Their callers do not supply a funding-derived strength argument. The random
routine uses its CRT TLS word; its TLS accessor's allocation/error paths are
runtime infrastructure, not additional utility capacity calculations. This
audit does not claim those runtime allocation/error callees were all exported or
executed. Within the recovered utility computations, no selected funding
multiplier is justified. Existing weather/policy effects still belong to utility
recovery and must not be removed on the basis of this finding.

## Additional service coefficients

The demographic entry00459429 reads more selected funding inputs. Native
instructions00459BCF..00459C68 calculate three signed32 coefficients before the
subsequent policy and demographic update logic:

| Account rate | Building-count entry | Initial count division | Factor |
| --- | --- | --- | --- |
| 7 (+0x374) | 0xD1 | signed16 count /9 | 25 |
| 8 (+0x3E4) | 0xD6 | signed16 count /9 | 15 |
| 9 (+0x454) | 0xD9 | signed16 count /16 | 50 |

For each, native code divides the count toward zero first, multiplies by the
selected signed32 rate and then by the factor with low32-bit wrap, then divides
the signed result by100 toward zero. These are coefficients consumed by later
demographic logic, not coverage bytes, annual expense or an established count
of people. Individual facility labels and later demographic units require their
own evidence; the table identifies the exact native entries without guessing.

The extended funding probe now executes this entire block, stopping before
policy logic. It allows only stack writes and captures the three outputs from
EAX and two native local slots.54 cases replay twice and match independent
integer calculations: incomplete footprints, multiples, signed16 extremes,
negative counts, signed32 rate extremes and independently varied account rates.
Together with the136 station cases, the command above now verifies190 cases.
This is bounded conversion evidence, not a completed demographic pass.
Independent review matched the utility listing to the PE, checked the three
coefficient outputs against disassembly and replayed all54 cases twice without
finding an error. No production C++ changed in this audit increment.

`DemographicCoefficients` now implements all three conversions with explicit
unsigned low32 multiplication and signed decoding before /100. The value-input
API takes counts in D1/D6/D9 order and rates in account7/8/9 order. Its state
overload reads current selected rates, while the caller supplies current tile
counts. It does not create a competing building inventory or derive demographic
units from the coefficients.

The original reads these rates at phase21 inside00459429, after00458959's
census work, when the nonzero-population branch reaches the conversion block.
The zero-population branch clears its demographic arrays instead. The helper
does not implement that branch selection; it exposes only the captured arithmetic
for the consuming pass. This differs from phase2's per-eligible-station reads.

The new test failed first against stub conversions, then passed for original
literal output vectors spanning zero/incomplete footprints, independent rates,
negative counts, signed limits, wrap and truncation. Loaded-rate evaluation,
rate changes between calls and preservation of cash/bonds/accruals are covered.
The existing station tests also remain green after sharing the explicit signed32
decoder. Complete Debug and Release builds and all15 CTests pass.
Independent review found no actionable defects in these coefficients. Final
M1-07A acceptance also includes the maintenance contract documented below.

The consumer/ownership audit distinguishes periodic feedback from these early
pure inputs.00440A94 reads selected account5..9 rates while updating native
object/support records and resets/updates the police modifier004B2DDC. These
effects must be attributed under the phase/support research in M1-30 before any
claim that the complete simulation is wired. The pure conversion API does not
replace that producer or advance the underlying records.
The schedule evidence already places00440A94 under00463EEC's January/latch
settlement branch at phase0. Initial MISC loading, this periodic modifier producer
and phase2 modifier consumption are separate events. The consumer inventory
records these output and ownership distinctions rather than using task ownership
alone as evidence of behavior.
No budget settlement, service map evolution or live simulation is claimed here.

The concrete inventory and modifier-producer audit is now tracked in
`funding-consumers.md`. An independent scan exposed23 accounting-pointer uses
missing from Ghidra's direct-reference export. Supplementary PE-checked surveys
now attribute all241 encoded uses across53 functions. The audit also identifies
maintenance funding gates in00429D26. The maintenance increment below supplies
predicate cases and the pure decision contract; full scan integration is later work.

## Maintenance allocation predicates

`00429D26` reads the low signed16 bits of selected accounts10..15 during its
staggered tile scans (phases3..18). The funding predicate is reached only after
tile/underground eligibility and an earlier feedback-RNG gate. The captured
blocks do not replace those prerequisites or the subsequent mutation logic.

| Accounts | Native predicate entry | Funding rule |
| --- | --- | --- |
| 10 /13 | 0042A143 /0042A135 | Ordinary |
| 11 | 00429F37 | Preserve immediately when either coordinate is odd; otherwise ordinary |
| 12 | 0042A0CD | Weather-sensitive |
| 14 /15 | 0042AC1B /00429EC4 | Ordinary |

All rules preserve immediately at signed16 rate100 without a CRT draw.
Otherwise ordinary preservation requires `(CRT draw %100) < selectedRate`;
weather-sensitive preservation requires `(CRT draw %50) + unsigned weatherByte
< selectedRate`, using004B3A0C. Equality permits decline. Rates above100 still
consume a draw, even where the comparison necessarily preserves. Native loading
and these predicates do not clamp arbitrary saved rates to0..100.

```powershell
python tools/probe_win32_maintenance.py --exe work/win95/simdemo.exe --out work/m1/funding/maintenance-reference.json
```

The probe executes native selected-rate loads, conditional branches and the
original CRT random arithmetic. Its sole substitution is0047F4AB returning an
emulated scratch TLS pointer. It verifies the decision, number of CRT draws and
updated CRT state, stopping before mutation or an additional mutation draw.
Only stack and CRT-state writes are allowed, with100-instruction bounds. This
is a bounded predicate oracle, not a full tile-scan or original Windows run.
All1001 cases passed twice, including strict equality boundaries, high-word
narrowing, seven CRT seeds, all six accounts and weather/parity variants.
The final seeds produce native draws0,99,100, distinguishing optional zero draws
and the `%50`/`%100` boundary behavior.

`MaintenanceFunding` exposes `Preserve`, `DrawRequired` and `AllowDecline`.
The caller requests a CRT draw only after `DrawRequired`, then reevaluates with
that value; the helper itself changes no RNG, city or accounting state. It does
not determine tile eligibility or promise that a later mutation succeeds.
The three rules intentionally share the arithmetic used by the six accounts;
the consuming scan must select the correct account/rule from the native tile
classification and retain the original feedback gate and mutation order.

Tests first failed against a stub predicate and then passed. They cover rate100
short circuits, low16 signed narrowing, odd-coordinate exits, weather effects,
strict comparison boundaries and explicit draw requests. Loaded-rate checks
exercise all six accounts; the demo and native default table entries10..15 are
all100 and preserve without a draw. Full Debug/Release suites pass15 checks;
the final added boundary/loaded assertions also pass focused Funding verification
in both configurations. Independent code and acceptance review found no defect
and confirmed closure of the original M1-07A checklist without requiring later
consumer mutation wiring to be mislabeled complete.
