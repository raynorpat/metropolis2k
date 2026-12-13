# M2-25 verification and review

See [the dialog follow-up](interactive-dialogs.md) for changes since this baseline.

The M2 verification work is complete. User review remains open before M3.
The runs cover the implemented Windows routes. The [reachability audit](reachability.md)
distinguishes working commands from dialogs checked only for creation
and teardown. Full functional parity across all 35 templates remains unproven.

## Reproduction

Use the [Win32 build settings](reachability.md#build-choices) with the
supplied demo directory. Run from the repository root.

```powershell
foreach ($config in "Debug","Release") {
    cmake --build build --config $config --parallel 4
    ctest --test-dir build -C $config -j 4 --output-on-failure
}
ctest --test-dir build -C Release -R "^(SimulationPacing|EditedReplay|MapRenderer)$" -V
```

The full Debug run passed 153/153. The final Release run passed 154/154,
including the Release-only SimulationEvolution checkpoints at 3,000 and
30,000 steps. The desktop checks also passed 10/10 with SIMCITY2K_DEMO
disabled in Release. The final Debug rerun passed 15/15 across the affected
desktop, rendering and replay paths.

## Replays from DEMOCITY.SC2

Both runs start at step 9,610 and end at 9,910. SimulationPacing compares
canonical gameplay state each month across Swallow, Turtle, Llama and
Cheetah. EditedReplay compares twelve monthly snapshots from two fresh
loads at Swallow and Turtle, including pauses on the Turtle run.

| After one year | Population | Treasury | Power capacity | Water supply |
| --- | ---: | ---: | ---: | ---: |
| Unedited | 10,300 | 967,281 | 704 | 1,478 |
| Edited | 10,090 | 967,121 | 704 | 1,235 |

While paused, build a road from (30, 47) through (35, 47), a power line
along row 50 over the same columns, and a pipe under the road. Zone
rows 48 and 49 light residential across those columns. Plant a tree
at (30, 51). The five charges are 60, 12, 18, 60 and 3. The treasury
falls by 153 without advancing the clock. The strokes cover 25 distinct
tiles. Both loads changed the same 370 tile positions when service flags
are included. These figures are regression baselines for the reconstruction.

## Windows walkthrough

* On the rebuilt Release app, the supplied Maxis title appeared behind
  the welcome buttons with black side margins on a wide display. Load
  Demo City replaced the title with the city. See [demo lifecycle](demo-lifecycle.md).
* Paused in January 1982 at population 9,330 and funds 967,006, zoomed
  in and compared frames at 29:54 and 29:50 on the demo countdown.
  Blue cars changed position on roads near the bridge and power plant
  while the date and funds stayed fixed. The app closed cleanly.
  [Road traffic](road-traffic.md) gives the zoom differences and pixel checks.
* The earlier walkthrough ran through May 1982, paused, opened City Map
  and selected Traffic. The main view followed the selection. Rotation,
  zoom out and underground mode exposed the rotated network. Closing
  the document returned to an empty workspace. Closing the frame exited.
* LaunchSmoke also checks both views after a statistics notification,
  advances a year and checks map refreshes against committed layers.

## Asset audit and open differences

The M2 diff from c3e7767 contains no binary changes. Git tracks no
files under work or build. The application copies TITLESCR.BMP from
the local demo directory during the build. No game artwork, executable,
audio, tile banks or saved city were added to source control.

Budget consolidates advisor and book functions. Sign editing, stadium
naming, query rename, alternative bridge choices and highway/ramp
construction remain incomplete. New maps use flat terrain and the city
palette. The original generator and dedicated editor remain outstanding.
The timed introduction and original illustrated and audio presentation
are absent. Scenario tests use controlled goals. Disabling demo limits
does not implement saving, retail SCN loading or tile-set import.
See the [per-dialog inventory](reachability.md) for the remaining
creation-only checks before deciding whether to accept M2.
