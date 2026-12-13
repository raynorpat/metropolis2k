# M5 acceptance checks

Tested Win32 Release with the supplied Win95 assets in both CMake
configurations. The desktop tests use scripted Windows dialogs and
private temporary copies of the city files.

| Configuration | Release tests passed | Failures |
| --- | ---: | ---: |
| SIMCITY2K_DEMO=OFF | 163 of 163 | 0 |
| SIMCITY2K_DEMO=ON | 161 of 161 | 0 |

SaveLifecycle and ScenarioPicker are specific to the full build.
SaveLifecycle also passed separately after wiring the simulator path
through CMake.

## Desktop save continuation

SaveLifecycle starts the full application, writes SC2 files through its
document commands, then restarts and reopens an edited city. A fresh
simulator process loads each of three desktop saves and advances 1,500
steps. The test verifies calendar progression and compares the input
bytes before and after each run.

| Desktop save | Final year | Treasury | Population |
| --- | ---: | ---: | ---: |
| New Easy city | 1905 | $20,000 | 0 |
| Edited map started on Hard | 2055 | $8,500 | 0 |
| Edited DEMOCITY | 1987 | $968,261 | 9,780 |

The two generated cities have no development. Their exact balances check
the initial difficulty settings and five annual interest charges on Hard.
The edited city must retain population and power capacity. Its observed
totals are shown for reference.

## Long runs

SimulationEvolution runs the supplied DEMOCITY in separate processes
with identical seeds and compares the resulting gameplay hashes. The hashes also matched across the two builds.
Each ten-year run finished with 9,710 residents and
$969,722. All hundred-year runs finished with 9,980 residents and
$985,694. These runs start from the bundled city and do not reload.
[CityContinuity](city-continuity.md) covers repeated disk checkpoints
on both sides of annual settlement.

## Scope

- [Document saves](document-save.md) cover cancellation, write failures,
  duplicate views, first save, restart and protection of source files.
- [New cities](new-city.md) cover generation, the terrain tools and
  conversion from an editable map to a playable city.
- [Scenarios](scenario-play.md) use generated fixtures. No retail SCN
  was supplied. Exact artwork and unsupported disaster variants remain
  unverified.
- [Snapshots](city-snapshot.md) preserve modeled city fields. View-only
  navigation and random streams are outside the SC2 replay contract.

## Reproduction

From the repository root, with the two Win32 build trees configured
against the same assets, run the following commands in PowerShell.

~~~powershell
cmake --build build/full --config Release --parallel 3
ctest --test-dir build/full -C Release --output-on-failure
cmake --build build --config Release --parallel 3
ctest --test-dir build -C Release --output-on-failure
~~~
