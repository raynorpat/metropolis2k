# Census metadata recovery for M1-07

This is a static consumer audit of the original demo, not an executed census
comparison. It resolves which saved arrays must remain distinct before extending
`SimulationState`. Addresses refer to the preferred image base of the pinned
`simdemo.exe` identified in `oracle.md`.

## Three demand values and eleven category records

The MISC loader `0042812B` reads words91..123 as eleven interleaved records:

| Word within each record | Native destination | Width | Consumer evidence |
| --- | --- | --- | --- |
| 91 + 3i | pointer at 004B2FF4 | signed16 | Smoothed category input in 00459429 |
| 92 + 3i | pointer at 004B3FE0 | signed16 | Editable rate, UI clamps to 0..20 |
| 93 + 3i | pointer at 004B3FF0 | 32 bits | Category quantity distributed against sector total2 |

These are not three arrays of residential, commercial and industrial demand.
`00458959` updates the first three signed16 values at **004B54F8** instead,
clamping each result to -2000..2000. Those values are loaded separately from
words454..461. The remaining five entries of that eight-value block require
their own consumer audit; do not label the entire block as demand.

`00461ECE` changes one of the eleven rates, or all eleven together, from a
pointer interaction. Values below1 become0 and above19 become20. It then calls
`00464701(0)`. That helper adds a signed16 adjustment to every rate, clamps each
to0..20, and writes `(sum + 6) / 11` to account2's rate (account base +0x144).
Thus account2's displayed aggregate and its eleven component rates are separate
native fields. Loading does not call this helper, so a reconstruction must not
silently replace the saved account2 rate with a newly calculated average.

The default-city initializer `00409F06` writes0,7,0 to each corresponding
category record. These are new-city defaults, not permission to replace missing
or rejected saved MISC data with defaults.

`00459429` smooths the first component using four feedback-random draws and an
era-dependent table at004D12E8. After policy and city modifiers it subtracts the
second component, clamps nonpositive results to0, and distributes the positive
difference between current sector total2 and the sum of stored category
quantities among the eleven components. A negative difference reduces existing
quantities proportionally. This compares current quantities, not a saved previous
sector total. Both directions use CRT random rounding. The final
quantity percentages feed004B2028 and004B2DE8. Category labels, percentage units
for the editable rates, and exact signed/unsigned arithmetic at the distribution
boundaries still need instruction/resource verification. No implementation or
range rejection is justified by those unresolved details yet.

## Population and sector totals

At the start of `00458959`, scan slot0 becomes the sum of slots1..6. The new
population at004B3674 is slot0 multiplied by10; its previous value determines
separate increase/decrease counters. The new population is added to004B31F0.
The three runtime sector totals behind004B3530 are the pairs of scan slots
(1,2), (3,4), (5,6). Each feeds the corresponding accounting amount multiplied
by10, before additional adjustments involving004B20C4.

Consequently the scan/sector units and population units differ by a factor of10
in this path. This does not prove that all sector quantities represent residents
or jobs. Preserve that distinction until building/census recovery establishes
the sector labels and contributions. Derived sector totals are not directly
loaded from MISC; their initial lifetime still follows the initializer ordering
documented in `state-initialization.md`.

## Next implementation constraints

- Keep the eleven records, three demand values, scan slots, population and
  derived sector totals separate in the runtime model.
- Preserve loader narrowing independently of the ranges enforced by editing UI.
- Verify uncertain arithmetic in instructions before translating decompiler
  signedness or floating-point helper output into C++.
- Extend native scalar comparisons and transactional loader tests when these
  fields are implemented. No census simulation test was run for this audit.
