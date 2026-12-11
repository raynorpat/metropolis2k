# Phase21 industry evolution

Status: native research gate for `004597C0..00459B91`, the industry section of
`00459429`. Table provision, C++ translation, cohort evolution and full phase21
integration remain open. The regional section preceding it is implemented in
`Regional.cpp`; cohort processing starts at `00459B91`.

## Native evidence

```powershell
python tools/probe_win32_industry.py --exe work/win95/simdemo.exe --out work/m1/industry-native
```

The probe pins the original Win95 image and runs actual calendar arithmetic,
feedback/CRT generators, x87 conversions, allocation and modifier calculations.
Only `0047F4AB` is adapted to return a private CRT TLS pointer. CW027F is supplied,
matching the original runtime profile observed in `finance-demand.md`. Instruction
boundaries are enumerated from the pinned PE; write guards restrict stack,
industry scores/quantities, modifiers and the two consumed random states.

Fifty fixtures run with four explicit parent-frame fills (00/5A/A5/FF), each
repeated:200 cases,317 distinct original instructions,196 defined100-byte
outputs. The remaining four are the same native zero-divisor fixture under
each fill. Every completed case consumes exactly44 feedback draws. CRT counts
in this corpus are0,10 or11. All four fills agree on published bytes, draw
counts, final working weights and the final reused local at EBP-18.

Output is little endian:11 smoothedi16,11 taxi16,11 quantityu32, pollution
modifieri16, peak modifieri16, CRTu32 and feedbacku32. Files and manifest remain
under ignored `work/m1/industry-native`. Inputs cover date boundaries, signed
elapsed remainders, upper-calendar fallback, expansion/contraction/equality,
zero desired weights, policy/increase/support branches, raw signed limits,
wrapped quantities/products, extreme sector totals and feedback seeds.

The probe accepts the native fault only for fixture41 at `00459B28`, with ECX0,
sectorFFFFFFFF, expected frame/stack and11/44 draw counts. It verifies the exact
196-defined/four-fault partition before publication. A stale binary for a fault
case causes rejection before old outputs change. Five rejection controls cover
outside-root output, wrong image, source alias, stale fault output and an
unexpected fault in another fixture. A sixth control rejects a negative,
unverified calendar-table row. Prior references remain unchanged. Python
compilation and independent native replay pass.

## Calendar and smoothing

The target table contains five rows of11 raw unsigned32 values at `004D12E8`:
1900,1950,2000,2050 and2100. The220-byte payload ends at `004D13C4`, SHA-256
`ea1792f6adbe96cd28a416b34eb61dbf8d6132df692f4a8f96ff77f731312d44`.
The last row is also addressed directly at `004D1398`.

The native row selector is:

`trunc((signed16(baseYear)-1900)/50) + trunc(signed16(elapsedYears)/50)`.

These divisions occur separately. Interpolation uses only signed
`elapsedYears %50`. For bucket0..3, each target is unsigned division by50 of
the low32 sum of `(50-remainder)*row[i] + remainder*nextRow[i]`. Products wrap
before division, including negative-remainder inputs. For bucket>=4, use row4
directly. Do not replace this with interpolation based on the combined displayed
year, clamp the signed remainder, or reject a high bucket that uses the native
fallback. For example, base1899/elapsed0 computes bucket0 through truncation;
base32767/elapsed32767 computes bucket1272 and safely selects the fallback.
Negative buckets have no native lower-bound check; this probe stops before
reading outside the verified target-table interval.

Each of11 industries then executes in order:

1. Draw four times through actual `0046F668`. Each result is the updated
   feedback stream's low seven bits. No CRT or game draw replaces these calls.
2. Multiply their sum by the raw target, retaining low32. Interpret this product
   as signed32 and divide by256 toward zero. Add three times the old sign-extended
   smoothed score, divide by4 toward zero, narrow to signed16 and store it.
3. Copy that stored score to the industry's local working slot. Apply the
   following modifiers in the current iteration, including their effects on
   other slots. Each multiplication uses native signed32 FILD, binary64 multiply,
   signed64 truncation and low32 result.
4. Subtract this industry's signed16 tax rate from its current working slot.
   If the signed result is positive, add it to the running raw32 desired total;
   otherwise store zero in the working slot.

| Condition | Slots changed during every iteration | Multiplier |
| --- | --- | --- |
| policy0x80000 | 0,1,2,5 | 0.9 |
| raw census increase nonzero | 4 | 1.1 |
| unsigned support B>130 | 6,9 | 1.2 |
| unsigned support B in101..130 | 2,5,7,8,6,9 | 1.1 |
| unsigned support B<60 | 6,9 | 0.8 |

Support B in60..100 applies none of its conditional multipliers. These are
local working weights: policy/tax adjustments do not overwrite the saved
smoothed scores or saved tax rates. The four binary64 multipliers at
`004C2908..004C2920` have SHA-256
`6da3afb0356ff16cc6774cd4cbceac5b47b7599538f514e325e613db046d0799`.

## Repeated modifiers and frame reads

The modifier block is inside the smoothing loop. Earlier slots are rescaled
again as later industries run. Later slots can be read before receiving their
own initialized score; observed slots are1,2,4,5,6,7,8,9. The capture hook marks
initialization at the actual `004598D2` store and records preceding slot reads.

All four supplied fills give identical final working arrays and exported state
for these fixtures. The source shows that each later slot is overwritten by
its own score before its tax/subtotal step. Transient pre-initialization reads
must be distinguished from a dependency of published state. A C++ implementation
can avoid undefined reads only after preserving this dataflow and verifying
its output against the captures; these tests alone do not establish arbitrary
parent-frame equivalence or CPU FP-status identity.

The desired total is accumulated when each industry's iteration runs. Later
rescaling of an earlier slot does not revise that accumulated contribution.
Consequently, the desired total can differ from the sum of final working
weights. At sector target500, fixture26's desired total is289 but final weights
sum to246; exported quantities sum to467. Fixture27 instead has304 versus323
and produces515 units. Baseline fixture0 produces501 through independent
probabilistic rounding. Do not force conservation or apply modifiers once in
a separate final pass.

## Allocation and concentration modifiers

The old industry total is the wrapping unsigned sum of eleven quantities.
Compare it with current sector2 units from the preceding census finalizer.

- If old total is greater, form low32 `(oldTotal-sector)*100`. For every
  industry, form low32 of that value times its old quantity, divide unsigned
  by old total, then interpret the quotient as signed32 and divide by100 toward
  zero. Subtract that signed amount through raw32 arithmetic. Consume CRT and
  subtract one more when `%100` is below the signed division remainder.
- Otherwise, if the accumulated desired total is nonzero, form low32
  `(sector-oldTotal)*100`. For each nonzero final working weight, form low32 of
  their product and divide unsigned by the accumulated desired total. Apply the
  same signed quotient/remainder conversion, add the quantity change and use a
  CRT draw for the possible extra unit. Even equality can consume draws when
  changes are zero. If all desired weights are zero, skip redistribution.

The native products here are32-bit IMUL followed by DIV with EDX cleared;
they are not full64 products. Fixture39 starts with eleven FFFFFFFF quantities
and sector0: wrapping products cause its exported total to remain FFFFFFF5.
Such a capture must not be replaced by a mathematically corrected64-bit rule.

The pollution-industry modifier uses low32 `(q0+q1+q2+q5)*100` divided unsigned
by low32 `(sector+1)`. If that quotient interpreted signed32 is below20, store
signed16 -1; otherwise truncate `(signedQuotient-20)/30` and narrow. The peak
modifier first selects the unsigned maximum of eleven individual low32
`quantity*100/(sector+1)` values; then a signed comparison below20 stores zero,
otherwise `(signedMaximum-20)/5` is narrowed to signed16.

SectorFFFFFFFF makes the first denominator wrap to zero at `00459B28`. Fixture41
faults after44 feedback and11 CRT draws, following partial score/quantity writes.
It has no defined100-byte result. Future C++ handling must fail transactionally
rather than publishing those partial writes or inventing a divisor.

| Fixture | Native FNV1a | Evidence |
| --- | --- | --- |
| baseline0 | 50A15483 | expansion;44 feedback,11 CRT |
| equal1 | F5B5085E | quantities unchanged; still11 CRT |
| contraction2 | 394B0925 | reduced total143 |
| zero weights7 | 2E5C5F4E | feedback seed0; no CRT |
| policy26 | E52033D2 | repeated0.9; total467 |
| increase27 | C785AA23 | repeated1.1; total515 |
| support101, case32 | 7A283343 | unsigned threshold branch |
| combined36 | 0108BA9A | policy/increase/high support |
| wrapped39 | BA4F7014 | low32 allocation products |
| large sector40 | 45CFB8C7 | overflow-sensitive expansion |
| raw feedback49 | 2318E1D1 | high input bits cleared by native feedback writes |

## Remaining work

Supply the target and multiplier tables through the original-data provider,
then translate the industry block with literal native-output checks. Calendar
inputs must come from the single live clock's value snapshot rather than a
second clock in simulation state. Preserve truncation, low-word narrowing,
running-total timing, both RNG streams and transactional failure behavior.

The20-cohort population work starts after this boundary. Its building/funding
inputs, loss/aging/birth calculations, population reconciliation, selected
summaries and complete draw traces remain separate recovery work. Full phase21
still needs its random terrain/advisory/weather tail and complete integration.
This research does not complete M1-30 or the overall M1 goal.
