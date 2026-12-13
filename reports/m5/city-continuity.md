# M5-07  Multi-year city continuity

## Bond correction

The monthly ledger at 00463EEC copies the outstanding bond count
(004B50E8, MISC 6) into account 4 after recording the current month.
The reconstruction instead copied the sum of active rates (004B3000).
The account rate already prices the principal at the average rate.
A single 3% bond therefore became three interest charges after the
first ledger update. The Hard fixture reproduced $800 in the first
year and $900 in subsequent years before the correction.

The native ledger probe supplies the raw word at 004B50E8. The C++
fixture now supplies those same bits through the count field. Its
reference input and output hashes are unchanged. The change affects
future postings. It does not rewrite earlier accruals or refund past charges.

## Five-year runs

CityContinuity uses the same profile seeds as desktop startup, suppresses
random disasters, declines special area offers and runs the headless
callback driver at Swallow speed. It plays 1,500 steps per run. For
the disk runs it saves to a private SC2 file, reloads into a fresh
session after 100 steps, then repeats immediately before and after
each January settlement. The repayment run also reloads after repayment.

| City | Year 1 cash | Year 2 | Year 3 | Year 4 | Year 5 |
| --- | ---: | ---: | ---: | ---: | ---: |
| DEMOCITY, first settlement 1983 | 967267 | 967540 | 967795 | 968096 | 968394 |
| Hard, one starting bond | 9700 | 9400 | 9100 | 8800 | 8500 |
| Easy, one issued bond | 29634 | 29234 | 19201 | 19201 | 19201 |

The Hard city starts with January interest already accrued (004266A2).
Its five balances match an uninterrupted control. In the Easy city,
issuing after the initial January posting and repaying after the third
January posting gives 11, 12 and 1 charged months at 4%. The final
payment covers the month already posted. Principal costs $10,000
on repayment. The subsequent two annual interest charges are zero.

The test reconciles every cash movement during simulation, checks
monthly service and demand ranges, and checks the saved accounts,
histories, debt, population, graph series, infrastructure and statistics
planes. DEMOCITY runs twice with the same checkpoints. The generated
cities remain unbuilt to isolate debt from development and services.

## Limits

SC2 does not persist the random streams. Fresh initialization also
rebuilds utilities. Changing the reload schedule can change later
population and cash flows. The test requires identical annual balances
for repeated DEMOCITY runs with the same schedule.

The budget dialog at 004137B3 sums scaled accruals before dividing by
12. January settlement at 00463EEC divides each account separately.
The displayed accrued estimate and actual payment can therefore differ
by a few dollars. The test bounds that rounding difference and requires
the actual treasury to match the per-account calculation exactly.
