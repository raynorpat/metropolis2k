# Complete-month Session and cross-phase evidence

Task5 of the growth Session plan is complete. A new integration case in
`test_simulation_month.cpp` runs the actual Session for 50 completed steps,
275 through324: all25 phases of December1950 followed by all25 phases of
January1951. It checks each step, phase, fixed native call label and allfive
calendar fields, including the month/year boundary. Labels are recorded
independently of the dispatcher helper. No extra heartbeat means no extra tick.

The city has424 singleton RCI samples and one highway. Original providers select
class1 occupied and abandoned types and their weight; no lookup contents are
copied into the test. Samples are five cells apart so one abandonment's powered
flags cannot make a later sample reach transport. Difficulty1, Cheetah speed,
automatic budget, all required runtimes and explicit headless environments are
supplied. This is a controlled integration fixture, not a demo-city baseline.

All eight scan counters start with distinct nonzero values. Phase0 must clear
them. Each growth phase visits1,024 cells and must add its exact contribution.
The first month has three occupied samples per RCI zone per offset, plus an
abandoned count of offset+1, making all16 offset vectors distinct. A permutation
or repeated offset cannot silently produce the same trajectory. At the second
month's reset, the next contributions are classified from those known fixture
samples after actual evolution; the test does not reproduce growth decisions,
random draws, abandonment selection or transport search.

Phase21 consumes the accumulated occupied counts to produce population, census
sector units and population history. Its nonzero abandoned percentage must equal
100 * abandoned / (occupied + abandoned + 1), both in native004B31F8 and history
series12. Thus the eighth counter is consumed, not merely preserved. Finalized
counts must survive phases22..24, then the next phase0 must reset them again.

The headless consumer claims/resolves phase0 requests and the highway's
Center/Entry/Tail sequence. It pauses during one phase0 callback and one growth
Center. In-flight operations still finish, preserve Pause, and the following
attempt is Paused. Public counters and calendar remain committed before and
after callback resolution. Existing Phase22Session tests remain registered and
separately prove that an answered milestone decision stays paused until resume;
this controlled city does not encounter that decision. The existing mixed
callback/native references remain in the same test target.

Review identified three proof gaps: identical offset vectors, a circular call-
label expectation and no explicit use of the abandoned counter in phase21.
Distinct offset counts, fixed labels and the nonzero ratio checks resolve them.
Final review reports no material findings. Fixture iteration also corrected a
speed-label assumption, adjacent powered-flag interference and an unspecified
zero-divisor difficulty configuration; no production algorithm was changed.

Verification after the final code changes:

| Check | Result |
| --- | --- |
| Complete Debug build and CTest |109/109 passed,256.79s |
| Complete Release build and CTest, after Debug |109/109 passed,54.73s |
| Separate asset-free Session and callback driver |2/2 passed,0.33s |
| Focused final Session Debug | Passed,7.80s |
| Native references | Existing scheduled/leaf captures and their checked-in output hashes remain unchanged; full suites exercise their comparisons. |

The asset-free build intentionally cannot run this original-provider trajectory;
its Session tests assert the missing-assets load contract. An initial asset-free
build command used an obsolete target name; the corrected build passed before
those CTests ran. No stale executable was used after a failed build.

This completes the five-task growth Session plan's numeric/headless scope. It
does not prove a whole native multi-month replay, demo-city multi-year behavior,
frame movement, live Win32 callback execution or document/view publication.
M1-12's runner, live migration/publication and the remaining acceptance work
are still required by the milestone-wide plan. M1 is not complete.
