# Phase21 cohort population evolution

Status: native research and isolated C++ kernel for `00459B91..0045A250`, the
remaining cohort section of `00459429`. Full phase21 integration remains open.
The preceding regional and industry kernels are implemented separately.

## Native evidence

```powershell
python tools/probe_win32_cohorts.py --exe work/win95/simdemo.exe --out work/m1/cohorts-native
```

The probe pins the Win95 executable and executes original instructions, CRT
draws and x87 conversions. Only `0047F4AB` supplies a private CRT TLS pointer.
CW027F and FDIV workaround flag0 match the previously observed runtime profile.
Instruction boundaries are enumerated from the pinned image; writes are limited
to the explicit frame/callee stack, cohort arrays, census deltas, three summaries
and CRT state. Counts, accounts, population, scan totals, policy and pollution
inputs are read-only. The block stops before the parent function's epilogue.

There are65 fixture families, each repeated under four parent-frame fills
00/5A/A5/FF:260 repeated cases,500 distinct original instructions. Sixty-one
families produce244 defined264-byte outputs; three families fault at verified
zero divisors, and one reaches a1,000,000-instruction bound in the exhausted
population loop. Every frame fill agrees on outputs, draw counts, stage traces
and fault/limit sites. This establishes independence for this corpus, not an
unrestricted proof about arbitrary parent frames or floating-point status.
Memory reads are not allowlisted; the pointer-bound fixtures and immutable
input/write guards constrain the reached reads. Helper instruction lists use
the existing linear decoder through the first return, with every actually
reached instruction still checked against that list.
Negative controls reject an outside-root destination, changed image, source
alias, stale binary for an undefined case, unexpected divide fault and an
unexpected instruction-limit case. Stale-output rejection preserves the prior
manifest and all244 binary outputs. Python compilation and diff checks pass.

Packing is little endian:20 populationu32,20 supportAu32,20 supportBu32,
increase, decrease, selected population percent, selected supportB, selected
supportA, CRT state (six finalu32). Original arrays and binaries remain ignored
under `work/m1/cohorts-native`; no original asset table is needed by this block.

## Owners and input interpretation

| Native location | Reconstruction owner / use |
| --- | --- |
| `004B20B4` |20 cohort populationu32 |
| `004B20BC` |20 cohort weighted support totalsA, rawu32 |
| `004B3670` |20 cohort weighted support totalsB, rawu32 |
| `004B3674` | `census.population`, supplied scalar, never recomputed here |
| `004B30CC` / `004B3DA8` | current period `increase` / `decrease`, rawu32 |
| `004B30C8 +1A2/1AC/1B2` | signed16 tile counts for IDsD1/D6/D9 |
| `004B50CC +374/3E4/454` | signed32 account7/8/9 rates |
| `004B50CC +60` | signed32 account0 amount |
| `004B3028 +1C` | rawu32 scan slot7, abandoned units |
| `004B5510` | pollution sumu32 |
| `004B3640` | raw policy flags |
| `004B50B4` | saved `selectedSupportAverageB`, consumed before summary rewrite |
| `004B4060` / `004B4010` | saved selected percent / supportA summary |

The existing selected-summary names follow saved field ownership. The native
summary at50B4 divides the20BC supportA array;4010 divides the3670 supportB
array. Preserve the established address mapping rather than swapping arrays
to make the field names appear consistent.

All integer products/additions/subtractions below retain low32 bits unless
explicitly stated. Native unsigned DIV and signed IDIV are distinct. Integer
quotients truncate toward zero; signed16 counts are sign extended. Do not widen
products to64 bits or normalize the cohort sum to the supplied population.

## Zero population and setup

If the population scalar is zero, clear all three20-element cohort arrays,
consume no CRT draws and return. Census deltas and all three saved summaries
survive unchanged. Even malformed accounts/policies are not consumed on this
branch.

For nonzero population, calculate three raw32 support budgets:

* `child = signed(low32((countD6 /9) * rate8 *15)) /100`.
* `young = signed(low32((countD9 /16) * rate9 *50)) /100`.
* `birth = signed(low32((countD1 /9) * rate7 *25)) /100`.

The count divisions are signed, preceding multiplication. A policy40 bit adds
`signed(account0.amount)/400` to the birth budget with low32 wrap.
The newborn support coefficient starts85; bit200 replaces it with90,
bit400 adds5 and bit20 adds5. All bits are tested independently in that order.

## Loss and age progression

Loss visits cohorts1..19. For each nonzero population `n`, compute unsigned
`supportB/n`, multiply its quotient by100 in low32, interpret that as signed,
then divide by `5*i` signed. If the result is at least100 signed, skip loss.
Otherwise form unsigned `low32((100-result)*n)/24`, interpret the quotient as
signed and divide by100. Consume one CRT draw for stochastic rounding: add1
when CRT%100 is less than the signed remainder. Clamp the resulting rawu32 loss
to `n` with an unsigned comparison. If loss is nonzero:

* Remove unsigned `low32(supportA*loss)/n`, clamped to supportA.
* Remove unsigned `low32(supportB*loss)/n` without that extra clamp.
* Subtract loss from the population and add it to period.increase.

Compute the age-progression pollution adjustment as unsigned
`pollution / low32(scan7*10 + census.population +1)`. If its signed interpretation
is greater than3, replace it with3; large values with their sign bit set remain
raw negative values. A zero denominator faults at `00459DA6`.

Age progression runs backward: source cohorts18..0 move to destinations19..1.
For each nonempty source, divide its population by60 unsigned, always consume a
CRT draw for modulo60 rounding, and clamp the move to the source population.
For a nonzero move:

* Move unsigned `low32(supportA*move)/n` from the source. For destination1/2,
  add `35*unsigned_min(childBudget,move)` to the moved supportA. For destination3,
  add half the unsigned quotient `low32(unsigned_min(youngBudget,move)*movedA)/move`.
* If policy100 is absent, subtract the moved population from moved supportA.
  Add that raw total to the destination.
* Move unsigned `low32(supportB*move)/n` from the source and add
  `movedSupportB - pollutionAdjustment` to the destination. This may underflow;
  no saturation is present.
* Subtract/add the moved population from/to the source/destination.

## Births and reconciliation

Sum populations in cohorts4..8 with low32 wrap. Interpret this sum as signed and
divide by300 to form the birth count. Consume one CRT draw modulo300.
The comparison threshold is **not the remainder of this division**: instructions
`00459ED4..00459EDD` load the earlier pollution adjustment from EBP-10, multiply
it by−300 and add the summed population. Compare CRT%300 against the signed
low32 threshold and increment births if smaller. Preserve this native local
reuse rather than repairing it into conventional stochastic rounding.

If the raw32 birth count is nonzero, add it to cohort0 and period.decrease.
SupportB receives `35*births + (coefficient-35)*unsigned_min(birthBudget,births)`.
SupportA receives unsigned `low32(births*oldSelectedSupportB)/5`.

Compare period.decrease against period.increase unsigned. Equality leaves both
counters unchanged. If decrease is smaller, subtract it from increase and fill
cohorts from the remaining increase counter:

* Fix `chunk = (remainingIncrease >>4)+1` for the entire insertion phase.
* Repeatedly insert up to that chunk into cohorts4..7, then0..11. The first
  loop continues zero-sized writes after the counter reaches zero; the second
  checks the counter before each insertion and exits when it is zero.
* SupportB per person is `65-i`; supportA is `90-i`, except cohorts0/1/2 use
  17/52/87 on the second loop. Each product wraps low32.

If decrease is larger, subtract increase from decrease. Removal makes repeated
forward sweeps over0..19 until the remaining decrease reaches zero. Each sweep
captures its initial remaining value as a **signed32 FILD** input. For each
nonempty cohort, compute:

1. Denominator = unsigned `low32(currentRemaining + census.population)`.
2. Original x87 divides signed sweep-start remainder by this unsigned value,
   multiplies by the unsigned cohort population, then calls `__ftol` (low32).
3. If that result is zero, consume CRT and substitute1 only when `(draw&3)==0`.
4. Clamp the raw result to the cohort count and remaining decrease unsigned.
5. Remove supportB and supportA using separate operations:
   `(double(unsignedSupport) / double(oldCohortPopulation)) * removed`, then
   `__ftol`, subtracting low32 results. The denominator was stored as binary64
   before the removal. Native FDIV0/NaN conversion behavior must be preserved.
6. Subtract removed people from the cohort and remaining decrease.

An empty sweep is not by itself proof of nontermination: random rounding can
make a later sweep advance. However, when all populations are zero and a
remaining removal exists, every subsequent sweep skips all mutations/draws.
Fixture64 demonstrates that exhausted state: after one birth draw, the native
loop remains between `0045A05C..0045A1B6`, with decrease1 and all populations0.
It reaches the instruction bound at `0045A19A` for every frame fill. Future C++
must reject an exhausted removal transactionally; it must not hang or silently
discard the remaining counter.

## Selected summaries and faults

For nonzero population, reset the three summaries and sum cohorts4..10 with
low32 wrapping. If selected population sum is zero, retain the raw accumulated
support totals and percent0. This can leave nonzero support summaries for empty
cohorts (fixture61), without any division.

Otherwise divide supportB sum by selected count into4010; divide supportA sum
by selected count into50B4; then unsigned-divide `low32(selectedCount*100)` by
`low32(census.population+1)` into4060. A zero last divisor faults at `0045A249`.

Fixtures58 and60 fault at459DA6 after4 CRT draws. Fixture59 reachesA249 after24
draws. Each native fault has partial cohort/counter/summary writes; no complete
264-byte output is published. The probe accepts only these case/site/draw
combinations, with zero ECX/EDX and the expected EBP/ESP. Translation must reject
transactionally rather than emit partial native state or invent a divisor.

| Fixture | Native FNV1a | Evidence |
| --- | --- | --- |
|0 baseline |1CFDAB10 |25 CRT draws; cohort sum returns3330 |
|1 zero population |C0982ADC |0 draws; summaries retained |
|2 empty arrays |D89EEDAE |1 birth draw; summaries zero |
|7 zero supportB |9EDBC3BA |39 draws; loss branch |
|15 combined policies |F0F77C99 |independent policy effects |
|21 pollutionFFFFFFFF |C7A63807 |pollution adjustment cap |
|26 increaseFFFFFFFF |C32B76AC |wrapping counter arithmetic |
|31 decrease1000 |12970811 |91 draws; repeated removal |
|33 increase500/decrease100 |A29A432F |cohort insertion |
|51 signed rate limits |AADCC72C |low32 signed budget products |
|54 supportAFFFFFFFF |9C05B1AF |unsigned support arithmetic |
|61 empty counts/raw support |4B7EF7DE |zero-count summary skips division |
|62 alternate seed/policies |88DF10CC |72 CRT draws |

## C++ translation

`Cohorts.cpp::UpdateCohortPopulation` implements this block with staged state and
CRT publication. It requires a current census period and round-to-nearest
floating point for nonzero population. The population-zero branch clears only
the cohort arrays before any dependency or FP-mode checks, matching its native
bypass. No original asset tables are needed. `/fp:strict` preserves division,
multiplication and binary64 rounding order.

The kernel preserves the supplied census scalar, raw counter residuals, existing
saved-summary mapping, the pollution-local birth threshold and low32 products.
It rejects reached integer-zero divisors and an exhausted removal loop without
committing any staged writes or CRT draws. It does not reject a merely empty
removal sweep while nonempty cohorts remain; later random rounding can advance.

`test_cohorts.cpp` checks all61 defined native264-byte fingerprints and all four
undefined fixture families, plus missing census and unsupported-rounding failures.
The checks run without original assets, exercise both signed rate extremes and
wrapping inputs, and verify unused game/feedback streams and selected immutable
inputs. Independent translation review found no actionable findings.
All31 CTests pass in both Debug and Release; the asset-free Cohorts target also
passes all native comparisons and rejection checks. No phase21 schedule entry
is enabled by this isolated kernel.

## Remaining work

Capture and compare the complete regional/industry/cohort function boundary
before composing these kernels into phase21. Independent probe/contract review
found no material mismatch with the listing. No RNG or calendar defaults
belong in the future phase integration. Full phase21 still needs its random
terrain/advisory/weather remainder and complete orchestration; M1-30 remains open.
