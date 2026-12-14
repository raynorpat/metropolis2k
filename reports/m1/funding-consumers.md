# Funding consumer inventory and output ownership

This audit distinguishes selected-rate arithmetic from accounting amounts,
forecasts and periodic support-state production. Together with `funding.md` and
the native conversion/predicate references, it supports M1-07A acceptance. It does
not establish complete indirect-alias or downstream pass recovery. The target is
the hash-pinned Win95 executable in `oracle.md`.

## Reproduction and coverage gap

Run `SurveyWin32Funding.java` in the existing read-only Ghidra project, passing
`work/m1/funding-consumers` as its output directory. It exports direct references
to accounting pointer004B50CC and police modifier004B2DDC. Then run:

```powershell
python tools/inventory_win32_funding.py --exe work/win95/simdemo.exe --references work/m1/funding-consumers/references.tsv --out work/m1/funding-consumers/encoded-inventory.json
```

The Ghidra export contains208 accounting-pointer references and10 modifier
references. Ten accounting references initially lacked function attribution.
Read-only exports of00413F77,00415CB8 and0041684C resolve those ten: respectively
policy/account3 recomputation, account8/9 dialog initialization, and account10..15
dialog initialization. These are not all read-only rendering paths:00413F77
changes account3 amount and refreshes availability.

The independent executable-section scan finds231 encoded accounting-pointer
addresses and10 modifier addresses.23 accounting uses are missing from the
Ghidra export. Supplementary native function surveys now attribute those23 plus
the initial10 unattributed references. All241 encoded uses have function
attribution across53 functions, recorded in `funding-consumers.tsv`. This resolves
the reference-export gap, not every indirect alias or downstream behavioral rule.
Do not label the original218-reference export alone as a complete inventory.
The comparison rejects any export row whose decoded instruction does not contain
the expected native address. A deliberately mismatched row was rejected before
output; input-overwrite and output-scope rejection checks also passed.

Previously missing encoded operand addresses (not function entries):

```text
00414BED 00414C26 004157FF 00415819 0041602B 004160A8
0041619D 004161C6 004164ED 004164FF 00416511 00416523
0041653C 00416559 00416FEF 00417069 0041902C 00419051
00461934 00461988 00464650 00464664 0046467E
```

The supplementary surveys are `funding-ui-consumers`,
`funding-missing-consumers`, `funding-missing-final` and
`funding-missing-handlers`, all under `work/m1`. Supply each through repeatable
`--survey` arguments and add `--require-attributed` to the inventory command.
The tool validates every supplied instruction against PE bytes and rejects
conflicting function assignments. This run verified1782 listing instructions
and reported zero unattributed uses. Without surveys the strict gate rejected
33 unattributed uses; a deliberately corrupted listing was rejected before
output. These checks do not update the read-only Ghidra project.

Regenerate the surveys with `SurveyWin32Schedule.java`, using these exact
output-directory suffixes and entry arguments:

| Directory under work/m1 | Entries |
| --- | --- |
| funding-ui-consumers | 413f77 415cb8 41684c |
| funding-missing-consumers | 414b4d 415707 415e5f 416397 416f43 4614f8 464558 |
| funding-missing-final | 418fb2 |
| funding-missing-handlers | 415785 41601f 41609c 416119 |

| Supplementary function | Missing operands | Effect |
| --- | --- | --- |
| 00414B4D | 2 | Financial display of current/projected and historical tax values |
| 00415785 | 2 | Financial display of bond account values |
| 0041601F /0041609C | 1 each | Publish edited account9/account8 rates |
| 00416119 | 2 | Financial display of account8/9 values |
| 00416397 | 6 | Initialize dialog copies of infrastructure rates |
| 00416F43 | 2 | Financial display of infrastructure accounts |
| 00418FB2 | 2 | Financial display of service accounts |
| 004614F8 | 2 | Read account2 aggregate selected rate during industry tax chart paint |
| 00464558 | 3 | Repay bond, debit cash and update account4 amount/rate |

No extra power/water capacity or station-strength formula appears in these
23 uses. Repayment and selected-rate edits are real state mutations and remain
required later work; they are not discarded as presentation effects.

## Recovered output distinctions

| Consumer/producer | Observed state or output | Ownership |
| --- | --- | --- |
| 0042812B | Loaded account records and signed16 modifier | M1-07 |
| 00409F06 | New-city rates/defaults; modifier reset | M1-07/default initialization |
| 00413343/00413413/004134E3/004135B3/004136BE | User-selected funding rates, normally edited in steps of5 and clamped0..100 | M1-31/34 manual/automatic allocation |
| 004137B3 | Per-account derived forecast at record+0x6C, plus budget-window aggregates | M1-30/31/34; mutable accounting projection, not just text |
| 00414099/00414244/00413F77 | Policy account amount/projected amount and availability refresh | M1-08/30/31 |
| 004146CD/00415CB8/0041684C | Copy selected rates into dialog state | Future budget UI adapter |
| 00414AA0/00414AD8/00414B14/00416DC3..00416F04 | Publish edited tax/infrastructure rates | M1-31/34 |
| 0045AD35 | Read account5/6 rates and current modifier per eligible station at phase2 | Implemented pure Funding conversions; map consumer M1-22 |
| 00459429 | Read account7/8/9 rates in the nonzero-population branch at phase21 | Implemented coefficients; demographic consumer M1-30/35 support |
| 00440501 | Initialize individual XMIC record fields using selected account5/6 rates and a random helper | M1-08/36 support-record creation |
| 00440A94 | Scan XMIC slots1..149, updating eligible records, support scalars, modifier and other effects during guarded January phase0 settlement | M1-30..34 support production |
| 00414ED1/004623EE/00462D01 | Adviser/event selection from accounts and other city quantities | M1-30/40 attribution; not an extra coverage strength formula |
| 00463EEC | Accounting products, accruals, forecast/inventory lines, settlement and policies | M1-30..34 |

This table is a distinction ledger, not a claim that every indirect read or every
function in the reference export has been fully recovered. The accompanying
53-function ledger also attributes the amount-only and lifetime users.

## Modifier lifetime

All10 encoded modifier references match the Ghidra export. Four functions own
them:00409F06,0042812B,00440A94 and0045AD35. Initial loading preserves a signed16
word; it does not normalize it to the later producer's typical0/1 result.

00440A94 saves the old modifier locally and resets the native word. Its0xD8
XMIC branch adds a narrowed quotient to that word; the immediate contribution
uses the record's previous unsigned16 quantity and004B3030, divided using the
building0xD8 count normalized by16 (with a minimum divisor of1 in the record
calculation). The same branch separately reads account5 funding for other XMIC
fields. The final normalization writes0 when the normalized building count is
below1 or the signed modifier/count quotient exceeds79, and1 otherwise, before
subsequent advisory calls. This does not justify replacing the complete producer
with a function of account5's current rate alone.

The existing schedule puts this producer inside January/latch settlement at
phase0. Phase2 later reads the stored modifier alongside the selected police
rate. The loaded value, periodic producer and service read are separate events.
The producer also changes XMIC and other scalars; later implementation must
retain those effects and their random-call order. The present pure Funding
functions intentionally do not advance this producer or settle expense.
The saved old modifier is also used during that same update: the0xD2 record
branch forms a divisor from `max(5 - oldModifier, 1)`, combines the prior crime
sum/count quotient with a CRT random draw, stores a narrowed record+6 value and
contributes to the new004B3030 aggregate. Resetting the global at entry must not
erase this prior-value dependency.

## Later caller integration

The53-function ledger now includes amount-only, lifetime and allocation users.
It also exposes another effective funding path:00429D26 reads the low16 rate
words of accounts10..15 during staggered tile scans. These govern stochastic
infrastructure/underground decline, not a power-plant capacity multiplier.
Several branches skip the CRT draw when the rate equals100; other comparisons
use `draw %100`, and one includes the current weather quantity with `%50`.
One surface branch also requires even coordinates and an earlier feedback-RNG
gate. Their resulting mutations and random-call order must be retained.

The maintenance oracle now captures1001 predicate cases with native CRT counts
and state, and `MaintenanceFunding` implements explicit draw requests and
decisions. Connect their mutations during tile-scan/support implementation. The existence of later
infrastructure expense accounting is not an implementation of maintenance.
Continue tracing XMIC/support output feedback as needed by those consumers.
The original attribution audit changed no C++ behavior; the subsequent Funding
increment implements the pure maintenance predicates, not those mutations.
Independent review reproduced241/23, caught the XMIC slot-count correction and
an unnecessary probe dependency, and confirmed the modifier/forecast distinctions.
Both issues were corrected; the inventory was rerun successfully afterward.
The attribution follow-up passed independent review:241 operands,53 function
rows and1782 verified instructions agree with the regenerated inventory. The
maintenance mutation/caller integration remains a behavioral requirement,
not an unresolved function-address gap or a substitute for budget accounting.
