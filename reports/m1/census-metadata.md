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
quantity percentages feed004B2028 and004B2DE8. Exact signed/unsigned arithmetic
at the distribution boundaries still needs instruction verification before
implementing that pass. Metadata decoding preserves the native stored bits;
it does not impose the UI's editing ranges on saved records.

## Category UI evidence

A further read-only Ghidra survey recovered previously uncached functions
00460F8D (constructor) and004614F8 (paint). The constructor loads eleven labels
from RT_STRING IDs0x1A6..0x1B0 in this order: steel/mining, textiles,
petrochemical, food, construction, automotive, aerospace, finance, media,
electronics, tourism. The paint routine selects quantity for mode0, editable
rate for mode1 and smoothed input for mode2. In mode1 it converts each signed16
rate to text and appends the string at004D1744; direct PE inspection confirms
that string is a percent sign. Thus the second component is an industry tax
rate in percentage points. Account2's rounded aggregate rate remains separate.

Private survey output is under `work/m1/category-ui` and
`work/m1/category-constructor`. The first survey exported004614F8 then stopped
on an unrelated requested address with no exact function; the constructor
survey completed. No project changes were saved. Original strings and tables
remain in ignored local evidence, not reconstruction assets.

`SimulationState` now decodes eleven `IndustryRecord` values with signed16
smoothed demand and tax rate, plus a full32-bit quantity in native sector scan
units. It does not infer individual industry jobs or cash quantities, apply new
city defaults, recompute account2's rate, or execute the distribution pass.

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

## Twenty demographic records and saved summaries

A read-only Ghidra direct-reference survey of004B20B4,004B20BC,004B3670,
004B4060,004B4010 and004B50B4 exported89 references in11 attributed functions
under `work/m1/demographic-references`. The reusable `SurveyWin32References.java`
accepts explicit target addresses and pins the executable identity. This is a
Ghidra direct-reference inventory, not an exhaustive transitive consumer claim.

The loader reads MISC31..90 as20 interleaved records. Each contains a32-bit
population count and two32-bit weighted support totals in that order. Native
00459429 clears all three arrays when city population is zero; otherwise it
moves counts between records, removes associated proportions of the totals, and
adds counts/totals during demographic changes. These arrays are distinct from
the eleven industry records at MISC91..123.

The final block0045A1B6..0045A250 sums records4..10 into three separate scalars.
It divides totalB and totalA by the selected population count, then converts that
count to the native percent scale with100*count/(city population+1). Native DIV
instructions establish unsigned32 division. This documents scalar units and
relationships; overflow/zero-denominator behavior and full demographic evolution
remain later pass-recovery work. The precise support units and cohort labels
remain unresolved, so runtime fields use neutral supportA/supportB names.

The three scalars are saved independently in MISC17,18,19: selected population
percent, selected support averageB and selected support averageA. Load preserves
all saved bits and does not rebuild them from the records. Their saved values
may differ from the values that a later scheduled pass would produce.

`DemographicState` now owns these20 records and three summaries. Synthetic tests
first failed without decoding, then verify interleaving, distinct record values,
all population32-bit boundaries, high-bit support values, unchanged raw input,
transactional failure and zero reload. The freshly reverified native demo capture
matches all252 loaded bytes through FNV-1aFB977210 over interleaved little-endian
records followed by the three summaries. No demographic evolution is implemented
by this metadata decoder.

Complete Debug and Release builds each pass all15 CTests. All1036 cached native
00459429 instruction byte sequences were freshly matched to the original PE.
Independent review found no actionable issue in the decoder, tests or direct-
reference tooling. M1-07 remains open for other metadata and derived initialization.
