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

M1-07 remains open for the other settings, counters, census/demand metadata,
ancillary histories/defaults and additional derived initialization. Initial
power/water, availability and scratch values must follow the recovered initializer
order; the fiscal loader does not silently supply them. No claim of complete
M1-07 acceptance or city evolution follows from this slice.
