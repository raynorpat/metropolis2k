# Milestone continuation at the original reward offer

`BeginMilestoneProgression` and `ResumeMilestoneProgression` split the verified
milestone component at the original0040F806 call. Begin runs the threshold guard,
cursor24, index increment, notice insertion and newspaper-menu request. New
index4 returns NeedsDecision immediately before reservation code starts. Other
reached milestones perform their setter/refresh and complete normally. A threshold
miss completes without requests. Begin takes no city or RNG because this prefix
cannot mutate either owner.

`MilestoneContinuation` holds the stage and ordered staged requests. It cannot
be copied or moved, its fields cannot be rearmed by a caller, and its pending
state is bound to a stable candidate-state address. Beginning again while pending
or resuming against another state is rejected without changing the candidate.
Resume consumes a pending token before executing any fallible reservation work.
Both successful and failed continuations reject another resume. An initial token
also rejects resume. Only the exact original answer7 declines; other raw answers
follow the existing verified reservation behavior.

These are private-candidate operations for an enclosing transaction. They can
leave partial state/effects on failure, and that candidate must be discarded.
They do not publish effects, own a clock, choose an answer or implement a session
pending decision. Existing `UpdateMilestoneProgression` retains its all-owner
transactional wrapper and resolved-answer contract. Its threshold-miss path
validates and returns without copying/replacing the city or state; a long city
name's backing storage remains stable on that unchanged-city path.

## Native checkpoint evidence

`tools/probe_win32_milestones.py` now records its existing17196-byte owner/effect
packet at actual0040F806 entry, before any reservation instruction executes.
There is no adapter mutation or model prediction at the checkpoint. Of232
profiles,172 reach this offer and60 complete without a decision. Each reached
checkpoint is compared to the independent C++ Begin packet before resumption;
all232 final outputs still match the existing original fingerprints. Native
checkpoints and final outputs repeat exactly across four memory fills and repeat
runs. The final928-case corpus remains577 instructions and FNV1a `93C4ECC5`.
Original asset identity and packet fields remain those in [milestones.md](milestones.md).

The MilestoneContinuation CTest runs the existing fixture corpus through Begin,
checks every reached native checkpoint, rejects repeated Begin, resumes once,
compares the full result and rejects repeated Resume. Additional checks cover
wrong-owner resume and a failed missing-XUND continuation followed by attempted
resume. Asset-free mode directly exercises missing-table Begin and fresh/failed
Resume rejection. Type assertions prevent copying or moving a pending token.
The existing fully composed phase22 comparisons remain a separate gate.

```powershell
python tools/probe_win32_milestones.py --exe work/win95/simdemo.exe --out work/m1/milestones-native
ctest --test-dir build -C Debug -R '^(MilestoneContinuation|Milestones|Phase22)$' --output-on-failure
```

Session pending-candidate ownership, pacing changes while waiting, queued
resolution while paused and one-time terminal/effect publication are now
integrated in [session.md](session.md). This component remains independent of
the live clock and frontend publication policy.

All46 CTests pass in Debug and Release. The three focused asset-free suites
pass, including direct continuation rejection. The928-case milestone capture
retains `93C4ECC5`; the256-case joint phase22 capture retains `7B07ACF5`.
Fresh-context review on the same tier identified token-copy replay, threshold-
miss copying and missing asset-free API coverage. All were corrected; the
reviewer found no remaining issue on reconciliation.
