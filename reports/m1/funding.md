# Effective funding inputs (M1-07A, in progress)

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

## Remaining M1-07A work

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

This work does not complete the task. Audit effective inputs for the other
utility/service consumers before marking M1-07A complete.
The absence of direct accounting reads in the currently inspected power/water
entries is not a complete proof that their entire call graphs ignore funding.
No budget settlement, service map evolution or live simulation is claimed here.
