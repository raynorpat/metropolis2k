# Monthly accounting ledger and policy selection

`UpdateMonthlyLedger` implements original00463FAC through exclusive00464303.
This is the common tail of00463EEC, after the conditional January settlement,
title refresh, XMIC producer00440A94 and low-funds callbacks. It is not a
replacement for that prefix. Phase0 remains gated until the complete budget,
settlement, newspaper and counter-reset boundary is implemented.

## Accounting order

For all16 records, store current amount/rate in the supplied month's histories,
then add the wrapped32 product of amount and rate to accrual. Histories and
accrual use the old amounts, before any forecast/inventory replacement below.
Month11 sets the full32 settlement latch to1; other months preserve its raw bits.
The kernel validates month0..11 rather than allowing malformed indices to
overwrite adjacent account fields.

Replacement amount 4 is the outstanding bond count at 004B50E8. Amounts5/6/7/8 are signed
building countsD2/D3/D1/D6 divided by9; amount9 is signed countD9 divided by16.
All divisions truncate toward zero. Amounts10..15 start at zero and collect
the original overlapping transport/infrastructure ranges:

| Account | Building IDs, inclusive |
|---|---|
|10|1D..2B,3F..46,4B,4C,5D..60; additionally250*(signed countEC/4)|
|11|61..6B,49..50|
|12|51..5C,6A,6B|
|13|2C..3E,45..48,6C..6F,4D,4E; additionally signed countED|
|14|signed countE9 plus signed interpretation of saved004B301C|
|15|3F..42|

Account3 is cleared and sums the enabled policy contributions0..19 from the
unchanged first three account amounts, population and raw feedback004B20C4.
The complete contribution switch is00424101. Doubled values, negatives and sums
wrap32 bits; signed division precedes negation where the native code does so.
Unrecognized upper policy bits are retained but do not contribute to this sum.
No cash settlement occurs in this block.

## Policy draw and notice

Nonzero event-suppression004B50D4 skips every policy draw. Otherwise the first
CRT draw must satisfy(draw&7)==0. Only then does a second draw form the signed
treasury threshold draw+50000. Treasury must be strictly greater. A passing
threshold consumes a third draw, selects draw%20, ORs its bit into policy state,
and calls the actual notice insertion contract with ID41 and that policy index.
Already-enabled selections still consume draws and insert a notice. The new
policy does not contribute to account3 until a later invocation.

The output records zero through three CRT draws and the selected policy even
when the bit was already enabled or notice insertion was suppressed. Missing
notice priorities fail only when insertion is reached and not bypassed by its
own resource/suppression flags. Accounts, latch, policies, notices, random state
and effects publish together; a late failure preserves all owners.

## Native evidence and tests

`tools/probe_win32_monthly_ledger.py` verifies original PE SHA256
4aa2e3a2c11cea2ceb0a2475042623bdcddbbc631d4fc874bf51fadb4fd58ff0.
It executes the entire common tail, real00424101 policy switch, real CRT and
real0046B500 notice insertion. Only the CRT TLS accessor is adapted. Code/write
guards reject unexpected execution/writes; account+108 canaries and the SEH
head must survive. The capture begins at the common tail's register initializer
and stops before saved-register pops. It deliberately does not run January's
earlier instructions or invent their outputs.

All324 synthetic profiles run with four stack fills and exact repeats:
1296 serialized cases,2592 executions,397 distinct instructions, combined
output FNV E13C08FD. Each input fingerprint includes all accounts, all signed
counts, calendar/latch, policy/random/treasury/support inputs and queue resources.
Each1824-byte output contains16 records'27 owned words, latch, policy bits,
CRT state, draw count, selection presence/value and all72 queue bytes.
Only paired input/output hashes are committed; generated captures stay ignored.

The C++ test matches every input/output pair. Fixtures cover all months,
signed/overflow account values, each isolated count ID, all20 enabled/selected
policy indices, preserved upper bits, already-enabled selections, strict
treasury equality and adjacent values, notice shifts/ties and suppression.
Additional API cases prove invalid-month rejection and rollback after missing
late notice resources. Tests first failed at the absent API before translation.

Review identified seed/treasury correlation and fixed-priority gaps in the first
300 profiles. The final24 profiles close those gaps; re-review found no further
issues. Native mutation controls independently show sensitivity:

| Change in private in-memory PE | Profile | Original output FNV | Changed output FNV |
|---|---|---|---|
|004642D8 JGE to JG, allowing treasury equality|301|5DA37ABE|B1173DAB, two draws become three|
|00464183 lower range51 to50|112|07F3A5A8|AF81F696|

The source executable is unchanged. This evidence proves the bounded monthly
tail, not annual settlement, interactive budget behavior or a complete month.

The asset-free MonthlyLedger test passes with the stale generated table header
retained. Python compilation and whitespace checks pass. No new original table
payload or implicit resource provider was added by this kernel.
After successful full builds, all63 CTests pass in Debug(79.35s) and
Release(23.01s).
