# Typed runtime state (M1-07, in progress)

The first implementation slice adds `SimulationState` with one `SimulationClock`,
signed32 treasury, a bounded count and 50 signed16 bond-interest records, their
active sum, and 16 accounting records with paired 12-month histories. This is
fiscal metadata decoding, not complete post-load simulation initialization.
The existing MFC document migration remains M1-10/13.

`0042812B` assigns MISC word5 to treasury, word6 to the bond count, words388..437
to the records, and words479..910 to the interleaved accounting data. Explicit
big-endian reads and two's-complement conversions preserve native widths without
mapping a C++ struct over file bytes. `004292BA` derives the signed active-record
sum. The sum is not principal debt. `0046440D` adds 10,000 currency units when
issuing a bond, appends its signed16 interest parameter and refuses another bond
at count50; the rate is exposed through the interest prompt (resource0x121).

Accounting records retain native integer amount/rate/accrual values and histories.
Their units depend on the account: a facility count, taxable quantity or signed
cash quantity cannot be treated as interchangeable. Effective percentage funding
and expense/settlement conversions remain the M1-07A/M1-30 contracts. This slice
does not enforce guessed per-account ranges or settle the budget.

Load builds a candidate and commits only after clock/version and bond-count
validation. It never mutates the caller's raw MISC input. Rejected loads preserve
fiscal values, arrays and pending clock work. Treasury accepts the full signed32
range, including negative cash; native16 bond narrowing is explicit, and unused
records remain retained while only active entries contribute to the sum.

The focused test first failed against an unimplemented loader, then passed.
Tests cover signed limits, interleaving of every accounting/history entry,
count bounds, native narrowing, raw input preservation and failed-load rollback.
Golden assertions match the original demo's file-open return: cash967006, no
active bonds, and the observed signed accounting values (including negative
account3 amounts). Independent review found no actionable issues.

Complete Debug and Release builds and all 14 CTests pass. The final strengthened
rollback assertions also pass in both configurations.

The next slice adds a `CitySettings` owner for the policy word, seven option
words (automatic budget, auto goto, sound, music, event suppression and two
newspaper options), and the newspaper selection. `0042812B` copies MISC1000
and1020..1026 at full32-bit width and narrows1027 to16 bits. These fields retain
stored bit patterns without bool normalization, guessed signed arithmetic or
new domain validation. Existing application settings are not yet migrated;
that remains part of the session/document migration.

The settings test failed first on the missing policy assignment, then passed
with loading implemented. It covers distinct high-bit option patterns, native
selection narrowing, unchanged input, rejection rollback and replacing existing
settings with a successfully loaded all-zero set. Complete Debug and Release
builds and all14 CTests pass for this slice.

The census-input slice adds saved population (word1035), its accumulated sum
(word16), eight scan words (380..387), and the first three signed16 demand values
(454..456). Population and scan words preserve all32 bits. Demand explicitly
narrows through the same two's-complement decoder used for bond records. Loading
does not perform the census pass, derive sector totals, replace population from
the scan sum, or clamp saved demand to the pass's -2000..2000 output range.
The other five values in454..461 are not labeled as RCI demand.

The census-input test failed first on missing population decoding. It now covers
high-bit population/scan values, all eight scan slots, signed16 demand extremes,
source preservation, failed-load rollback and replacement on a subsequent valid
load. The demo population assertion matches the previously captured original
file-open value9330. Complete Debug and Release builds and all14 CTests pass.
This verifies metadata decoding, not census evolution or derived initialization.

The industry slice decodes all eleven interleaved category records (91..123).
The constructor and paint recovery in `census-metadata.md` establishes their
industry order and percentage-point tax rates. Smoothed demand and tax rate
use explicit signed16 narrowing; quantity retains its32-bit pattern. Saved
account2 rate is not recalculated from industry rates. Tests failed first on
missing category loading, then passed for every record, high-bit quantities,
signed narrowing outside UI ranges, source preservation, rollback and reload.

MISC1039 now loads as the signed16 police strength modifier. Funding integration
tests cover both signed limits, explicit narrowing, failed-load preservation and
current-rate evaluation against the supplied demo. See `funding.md` for native
conversion evidence and the distinction between selected rate and strength.

The building-count slice loads MISC124..379 as256 explicitly narrowed signed16
tile counts. `RecountBuildingTiles` implements native0042969C: clear all counts,
visit all16384 XBLD tiles, exclude only XZON low-nibble7, and increment the
corresponding byte-ID count. Empty tile ID0 counts too; this is not an anchor or
facility recount. The maximum derived count is16384, within signed16 range.

Load does not call the recount. Native initial utility work precedes0042969C;
the same authoritative array holds the saved counts until the later initialization
sequence explicitly replaces them. No second runtime inventory is introduced.
Session/utility integration still has to preserve that ordering.

The test first failed on missing loaded counts, then passed with loading and
recount implemented. It covers every ID, native narrowing, rejection rollback,
high zone flags, low-nibble7 exclusion, the last tile, repeated clearing and empty
tiles. Input maps remain unchanged. The supplied demo's full256-count snapshots
match original runtime-load-13: FNV-1a over512 native little-endian bytes is
0x8CB6E5CC after MISC assignment and0x2199A53E after recount. The original capture
was reverified against the pinned executable/city and all256 native counts
before adding these golden expectations. This does not verify utility outputs
or unresolved scratch provenance.
Complete Debug and Release builds and all15 CTests pass for this increment.
Independent review confirmed the native count semantics and both snapshot hashes.
Its suggested explicit +32767 case was added and passes focused SimulationState
tests in both configurations, alongside the -32768 cases.

The weather-input slice adds one runtime owner for native bytes MISC24..27:
supportA (004B39E0), supportB (004B3A0C), supportC (004B3FD4) and the condition
index (004B400C).0042812B narrows each saved word to its low8 bits. Physical
units of the support values remain unresolved; these names do not assert
temperature, wind speed or rainfall units.

Known consumers distinguish their roles:004623EE reads supportA in event
eligibility;00458250 reads supportB for power tile0xC8 output and supportC for
power tile0xCC output;0045539D reads supportC for water capacity; the maintenance account12
predicate reads supportB. Phase21's00458959 updates the condition through the
season/state/random table and averages each support byte with a table byte.
That transition and its domain/index validation remain later recovery work.
This loader preserves all byte patterns, including condition255, rather than
inventing a normalization rule. It performs no lookup with that value.

Both the weather decode and loaded maintenance tests failed before assignment
was added. Tests cover high-word truncation, unsigned endpoints, untouched MISC,
rollback and replacement, plus native demo bytes133/6/15/3. The loaded account12
case uses rate50 and supportB25 with CRT draw41: the correct adjusted threshold
permits decline, while a substituted zero weather input would preserve it.
No weather progression, new-city default or live utility update is claimed.
Complete Debug and Release builds and all15 CTests pass for this slice.
Independent review confirmed the assignments, consumer roles and native snapshot
bytes without finding an actionable issue.

The graph-history slice decodes XGRP into16 series of52 signed32 samples in
native series-major order. Explicit big-endian reads share the byte decoder
with MISC; no C++ layout is mapped onto the file. All832 samples remain present
even if later history updates move a shorter window.

An absent XGRP produces zero samples because00425A40 explicitly clears its
0xD00-byte allocation. The existing original load-controls capture was reverified
against its fixture hash and confirms3328 zero default-history bytes. Candidate
initialization also clears a previous runtime history on a successful absent-
chunk reload; it does not create an XGRP chunk in the source CityModel.

The test failed first on missing present-history decoding, then passed. It
covers every sample, both signed32 limits, series/sample order, unchanged source data,
failed-load preservation and present-to-absent reload. The supplied demo matches
all native graph-history bytes through FNV-1a0xE099901D over3328 little-endian
bytes in runtime-load-13's `graphs-complete` snapshot.

Graph display maxima now follow00428D50: seed from the original PE minima at
004CF180, scan all52 signed samples, then replace maxima1..3 with maximum0.
The build-only extraction and availability contract is recorded in
`reports/m1/original-tables.md`. Initialization follows history loading; without
supplied tables metadata Load leaves maxima explicitly unavailable. An explicit
unavailable-table initialization fails without changing history or prior maxima.

Synthetic tests cover signed extremes, sample51, retained minima and independently
larger series1..3 overridden by maximum0. Loaded demo maxima match native
FNV-1a0x43753644; absent-XGRP maxima match0x24DFD0C9 over64 little-endian bytes.
Complete Debug and Release builds and all15 CTests pass. A separate build matrix
verifies enabled tables, disabled tables with a stale header retained, and rejected
unsupported input. No graph advancement or complete M1-07 initialization is claimed.

The XLAB slice now owns256 normalized25-byte runtime label records. Native
00427B8C caps the unsigned file length at23, moves that many bytes down from
position1, and writes a NUL at the resulting length. Bytes beyond that terminator
remain unchanged, including the last byte; embedded NULs do not shorten the copy.
The loader preserves all these native record bytes rather than discarding tails
through a string conversion. Original file XLAB and its presence stay unchanged.
Absent XLAB follows00427BFC's explicit clear of all6400 bytes, including when
reloading a previously populated runtime state.

Synthetic tests cover all256 records, lengths0/1/23/24/255/7, high bytes,
embedded NUL, failed-load preservation and present-to-absent reload. They first
failed on the missing normalization, then passed after implementation. The full
native demo record bytes match FNV-1a0x0FA1267E; the absent control matches
0xF4DEB1C5. Both original load captures were freshly reverified against their
binary/input hashes and all256 normalized records. The baseline capture has no
RNG initialization observations; those are required and verified in the separate
controls capture, not attributed to the baseline. Debug and Release each pass
all15 CTests after this slice.

The statistics-total slice retains MISC10..13 in `StatisticsTotals`: land value,
crime, traffic and pollution. Each preserves its native32-bit stored pattern;
unsigned storage does not prescribe every future consumer's signedness. These
are accumulators of native map scores, not currency, averages or fresh sums
computed from the loaded maps. The native scheduler refreshes them separately.

The producer00449DD0 resets traffic total004B52F4 and accumulates the decayed
64x64 XTRF values. Combined refresh0045AD35 resets pollution004B5510, land
value004B3040 and crime004B4054, adding their computed scores as it writes the
respective maps. Land-value accumulation follows its native eligibility branches;
loading must not replace this saved total with an unconditional map sum. The
979 instructions in the cached producer listings were freshly compared with the
pinned original executable. Individual consumer arithmetic and the full map pass
remain assigned to later statistics tasks.

The decoder test first failed without the four assignments. It covers each field
with0,0x7FFFFFFF,0x80000000 and0xFFFFFFFF, raw input preservation, failed-load
preservation and a subsequent zero reload. The freshly verified native MISC
snapshot supplies independent demo totals40477/2253/9592/9302 in field order.
All15 CTests pass in Debug and Release. Independent reviews of both the label
and statistics-total increments found no actionable defects.

The availability slice now decodes17 signed calendar years, the special-area
byte and MISC30's sign-extended slot5 mask into one `AvailabilityState` owner.
Its table-backed refresh reproduces0045A5E2 up to the first UI boundary, preserving
current slot5 and applying zero-year, policy and special-area rules. The derived
values remain explicitly unavailable without original table input; missing-table
initialization preserves existing state. See `reports/m1/availability.md` for the
native530-case reference, table provenance and input/output boundaries.

`DemographicState` now owns20 saved population/support-total records and the
three independently saved selected-cohort summaries. It preserves their full32-bit
values and raw input, without recomputing averages during loading. The native demo
matches all252 bytes. `reports/m1/census-metadata.md` records consumer evidence,
unsigned summary arithmetic and the still-unresolved support units/cohort labels.

`MessageHistory` now retains the two native record groups from MISC916..999:
six five-byte article records and nine notice records, each with two16-bit fields
and four8-bit fields. Decoding performs explicit big-endian word reads followed
by low-width narrowing; no C++ record padding or native struct layout is mapped
onto the file. The field meanings and consumer signedness remain under recovery,
so unsigned storage preserves bits without inventing units or validation limits.

The synthetic test first failed on missing decoding. It covers every field,
distinct records, discarded high bits, zero/high-byte/halfword boundaries, final
record endpoints and the adjacent policy word1000, unchanged raw input, failed-load
preservation and zero reload. The full30 article bytes and72 notice bytes match
the freshly reverified native demo load snapshot through FNV-1a88D30269. Native
field snapshots end at the final selected field, so `misc-article_4.bin` and
`misc-notice_5.bin` contain the complete respective allocations. No record strings,
UI messages or original message tables are committed. Debug and Release each
pass all15 CTests; independent review found no actionable defect.

`reports/m1/metadata-remaining.md` now enumerates every remaining MISC input
range and the separate derived-initialization work. Raw retention of those words
is not treated as completed runtime ownership or an approved zero default.

`RegionalDemandState` retains MISC20..23,29 and the four interleaved neighbour
records at438..453. Native00459429 reads/updates the first two regional quantities
and controls and neighbour quantity arrays; the exact physical units and control
ranges remain explicit domain-recovery work. Native00458959 replaces004B2D94
with the first derived sector total after reading its prior value. The saved32-bit
value therefore remains separate from newly derived sector totals. Loading does
not execute either feedback pass or reconstruct neighbour display strings.

Each neighbour record owns a low16 kind and three full32-bit quantities. The
native zero-kind label path uses Ocean; other kinds take the resource-label path.
Core metadata retains the code bits without imposing string-resource bounds or
inventing physical quantity names. The synthetic decoder test first failed, then
passed with distinct rotated32-bit boundary values, low16 kind truncation, the
adjacent bond/demand boundaries, raw-input preservation, failed-load preservation
and zero reload. All72 loaded regional/neighbour bytes match the freshly verified
native demo reference through FNV-1aD3EB52E5. The hash packs regional quantitiesA/B
as little-endian32, controlsA/B as little-endian16, the previous sector total as
little-endian32, then each neighbour's kind16 and three quantities32 in record
order. Debug and Release each pass all15 CTests. Independent review found no
code or test defects; its documentation follow-up is reflected in this provenance
and MISC29's updated field-inventory attribution.

M1-07 remains open for the other counters,
ancillary histories/defaults and additional derived initialization. Initial
power/water and scratch values must follow the recovered initializer
order; the fiscal loader does not silently supply them. No claim of complete
M1-07 acceptance or city evolution follows from this slice.


## Water-surface level

MISC912 now loads transactionally into signed16 `SimulationState::waterLevel`.
Native0045551F sign-extends004B3418 for pump supply; terrain writers also use
this global to set ALTM water-height bits. Editor increase/decrease routines
0043954C/004395AE constrain edits to0..31, but loading only narrows low16 bits.
The decoder therefore preserves negative and out-of-editor-range saved values.
The native demo load snapshot contains4. Tests cover both signed boundaries,
high-bit truncation, failed-load preservation, zero reload and the demo value.
This establishes an input owner, not the complete post-load water initializer.

## Remaining saved controls and feedback

The final missing saved-input batch now has typed runtime ownership. Controls
retain mode/rotation/difficulty/milestone bits; support values with unresolved
meanings retain native-address names. Events retain pending/last/active fields
and004B341C. Census additionally retains the five entries beside RCI and the16
sector counters. The settlement latch remains a full32-bit nonzero gate.
These stored inputs are not normalized into Booleans or approved execution ranges.

Feedback words1036/1037 are signed16 industry modifiers, not a temporal economy
cycle. Native00459429 derives004B2028 from the share of four industry quantities:
it stores-1 below20, otherwise `(share-20)/30`. It derives004B2DE8 from the largest
of eleven shares: zero below20, otherwise `(peak-20)/5`. Native00458AA1 sign-extends
the latter, and0045AE75..0045AE93 incorporates004B2028 and the saved water-capacity
predicate into pollution's divisor base.00454F2E produces that predicate as0/1;
Load preserves all16 saved bits. These sources establish roles, not complete
producer arithmetic or later-pass implementation. Unknown feedback fields and
sector-mask bits remain preserved for their consuming contracts. Native00458F6A
sign-extends004B50E0 and the census tests its sector bits; the stored owner keeps
the16-bit mask without asserting a physical unit. The inventory retains the
historical field alias `economy_cycle` for1036 while its units column records
the recovered industry-peak role.

Packed viewport word1028 uses only low16. FFFF selects64,128. Otherwise x is the
low7 bits and y is the signed high byte, including negative values. Zoom narrows
to16 bits; centre coordinates retain signed16 values. This decoder does not apply
the values to the MFC viewport or validate a session's controls.

The whole native MISC assignment probe was rerun for all97 groups using demo,
sentinel and two independent bit patterns. The baseline original process load
capture was separately reverified (1045 assignments). Its new116-byte reference
packs native little-endian fields in MISC order: controls1/2/7/8; supports9/14/15;
pending28; last five entries454-array; latch911; supports913/914/1001; sixteen
sector counts; support1018; view x/y/zoom/centre x/y; feedback1032/1033/1034/
1036/1037/1038; event1040/1041/1042; predicate1043. FNV-1a is2F3F07AE. The ignored
`work/m1/remaining-metadata-reference.json` records exact source slices.

C++ tests first failed before decoding, then passed with rotated distinct32-bit
patterns, both signed16 boundaries, high-bit truncation, all array positions,
eight packed viewport cases, raw-input preservation, failed-load preservation
and zero reload. Saved retention now covers the native assignment block through
word1043. M1-07 stays open for domain units/ranges and complete derived/session
initialization, as listed in `metadata-remaining.md`.

Debug and Release each pass all17 CTests; the asset-free SimulationState check
also passes. Independent code/test review found no implementation defect. Its
semantic-provenance follow-up is recorded above with producer/consumer addresses.

Fresh PE comparisons matched the assignment and three cited producer/consumer
listings0042812B/00459429/00458959/00454F2E:2563 instructions,9036 bytes. The97-group
statement describes saved source-input coverage, not97 independent live native
destinations. Native remembered speed also consumes1019; the clock retains that
input, while its separate session lifecycle remains later work.

## Session clock ownership follow-up

SimulationState no longer owns a live clock. Load retains calendar validation,
and stores remembered MISC1019 speed at its separate native width. Session Load
initializes its one live pacing clock only on success. Metadata snapshots and
phase candidates therefore contain no copied pacing state. Clock pending-work
and failed-reload tests moved to the session owner; Funding has no clock to
advance. `session.md` records the foundation and its explicitly incomplete
phase/decision coverage.

## Census and history derived ownership

CensusPeriod now owns the three sector-unit sums behind004B3530 and the native
population decrease/increase values004B3DA8/004B30CC. It is disengaged after Load
until FinalizeCensus, retaining the unresolved-before-producer lifetime rather
than inventing a zero heap default. Traffic decay publishes the already saved
MISC12 traffic-total owner. Complete history updates the original graph samples,
maxima and MISC1001 owner with the native abandoned scan share. Only phase19 is
newly scheduled; phase21 remains gated on all earlier operations and RNG effects.
