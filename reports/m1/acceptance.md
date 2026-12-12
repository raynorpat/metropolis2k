# M1 simulation review

The supplied demo starts in January 1982 at step 9,610. The interactive app
and CLI now share SimulationSession. One year later both produced the same
canonical gameplay bytes by SHA-256 comparison. The [replay measurements](replay-baselines.md)
cover a month, a year, a decade and a century.

## Reproduce

Configure the Win32 build with the supplied demo directory. From the repository
root, run these commands in PowerShell.

```powershell
cmake -S simcity2000 -B build -G "Visual Studio 18 2026" -A Win32 -DSC2K_DEMO_DIR=work/win95
cmake --build build --config Release
ctest --test-dir build -C Release -R '^(DemoSimulation|SimulationEvolution|SimulationPacing|LaunchSmoke.*)$' --output-on-failure
build/bin/Release/simcity2000.exe
```

For an interactive review, select Swallow, open a second city map and pan
one view. Pause after a month change and compare the two maps at the same
zoom and center. Home recenters at the current zoom. Closing the last view
and reopening the demo restores its saved calendar and buildings.

## What the tests establish

The [original dispatcher audit](schedule.md) establishes the 25-step cycle.
The entries below map each scheduled phase to the code exercised in this build.
The linked reference records describe the independently captured inputs and
limitations. Historical progress notes in them describe the state at the time.

| Phase | Implementation and evidence |
| --- | --- |
| 0 | [Phase0 and its callback driver](phase0-session.md) run budget effects, [cash settlement](monthly-finance.md), annual maintenance, newspaper and scan reset. The original guarded autosave stub has no state effect. |
| 1 | RebuildPower updates service flags and capacity. [Power](power.md), InitialUtilities and SimulationSession cover source order, queue behavior and publication. |
| 2 | RefreshStatistics updates maps at their native resolutions. [Statistics](statistics.md) covers the original traversal and scratch inputs. |
| 3–18 | GrowthScan visits all sixteen coordinate offsets. [Monthly integration](growth-session-month.md) verifies counter reset, coverage, changes, abandonment and subsequent census. Growth, transport, placement and removal tests cover individual branches. |
| 19 | DecayTraffic updates traffic. [Census and history](census-history.md) documents the aggregation order. The phase 19 total can differ from the current map after later traffic writes. |
| 20 | RebuildWater publishes supply and service after the power pass. [Water](water.md) covers 48 original fixtures including unpowered components. |
| 21 | [Phase21](phase21.md) composes census, demand, region, advisories, weather, unlocks and history. The native corpus covers 192 packets. |
| 22 | [Milestones and terminal handling](phase22.md) suspend for an actual choice. The app asks before reserving land. The CLI requires an explicit script answer. |
| 23 | [UpdatePhase23](phase23.md) supports numeric view inputs. The shared replay policy registers zero numeric windows. Live map paints read committed layers separately. |
| 24 | [UpdatePhase24](phase24.md) handles advice and event selection. LaunchSmokeTickFailure checks one error, rollback and no idle retries on a temporary fixture. |

SimulationPacing checks each of twelve monthly gameplay snapshots at all four
running speeds. The slower schedules periodically pause, receive eight beats
and resume. The test reconciles population with residential, commercial and
industrial scan units at phase 21, checks demand bounds and recounts all 256
building IDs excluding reserved zone 7 each month. It checks utility metrics
and host resource retirement. Original local power and water tests check the
actual tile flags. The long CLI runs check endpoints and replay equality.

LaunchSmoke runs the MFC application with hidden child windows. It exercises
the real timer and idle path, speed menus, modal timer coalescing, inactive
documents, two views, close and reload. It paints both view caches into
800 by 600 offscreen targets. Initial and evolved pairs must agree, contain
multiple colors and differ across the year. Panning and zooming one view must
leave the other unchanged. Each subsequent step checks the map update hint
against committed ALTM, XTER, XBLD, XZON and XBIT changes. An unchanged monthly
boundary must leave both caches alone.

## Resource measurements

An additional Release run sampled process counters approximately every 100 ms.
The machine also ran a build during this measurement. The 3,000-step run took
4.31 s with a sampled peak working set of 11,100,160 bytes and at most 84 handles.
The 30,000-step run took 31.16 s with a sampled peak of 9,646,080 bytes and at
most 82 handles. Private bytes went from 3,063,808 to 3,342,336 across the
240 samples of the longer run. These are observations under load. Sampling
cannot exclude every leak or measure the latency of individual UI messages.

## Build and verification record

Both full Win32 builds succeeded. Release passed all 129 tests sequentially in
110.88 seconds, including the two century runs. Debug passed 127 of 128 tests
in parallel. Win32TimerWait timed out and then passed three consecutive isolated
runs in 0.22 to 0.24 seconds without changes. The cause of that timeout remains
unconfirmed. A later smoke-only change separated the pan and zoom assertions.
After rebuilding both apps, LaunchSmoke passed in Debug and Release.

The tracked-file audit found no EXE, SC2, DAT, IDX, BMP, DMP, BIN, DLL, IDB, I64,
GZ or ZIP files. The replay evidence contains scalar summaries and digests.
Generated tables, original assets and complete gameplay payloads stay local.

## Limits for sign-off

The app adopts the same explicit 1/1/1 seeds, root cost 0 and logical budget,
newspaper and removal policy as the runner. The original scratch byte is
unresolved. Phase 23 can consume different random draws with native registered
windows. Desktop view-dependent draws, physical removal callbacks and independent
entity movement between ticks remain unverified in this profile. The existing
timer wait probe checks real MFC timer filtering separately. The normal city
profile does not play removal animations or run the original demo countdown.
The original pass comparisons support local claims. There is no matched
whole-year native capture proving identical long-term evolution.

## Sign-off

On 2026-12-12 the user accepted the review build at `c3e7767` and requested
the move to M2. M1 is closed with the limits above. The sign-off covers
the demonstrated simulation behavior. Outstanding compatibility questions
remain documented for later work.
