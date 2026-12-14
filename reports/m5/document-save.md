# M5-04  Saving and reopening a city

With `SIMCITY2K_DEMO=OFF`, File > Save City and Ctrl+S save the active
city. A new city or the bundled DEMOCITY opens Save City As on first save.
Choose a separate .SC2 file. Save As prompts before replacing an existing
file and refuses the bundled fixture, scenario files and another open
document's destination. Loading the same path twice activates its open
document. The demo keeps restriction notice 83.

The document tracks edits, simulation progress, speed, city settings,
budgets and labels. Closing one of several windows leaves their shared
document open. On the final window, Yes saves, No discards and Cancel
keeps the city open. Cancelling the picker or encountering a write error
keeps the prior path and modified state. Only a successful publish adopts
the destination, restores the dated title and clears the modified flag.

The [snapshot rules](city-snapshot.md) still apply. Save is unavailable
during active scenarios, pending or active emergencies, and stopped or
busy simulations. Additional unmodeled chunks and edited labels over
23 bytes cause a recoverable error. View-only turns, zoom and pan remain
outside the city snapshot.

## Verification

`SaveLifecycle` copies the executable and assets into a private temporary
directory. It drives the MFC file dialogs, supplies scripted message-box
answers, checks the bundled bytes and verifies the resulting file set.
It covers a cancelled first save, Save As, overwrite refusal, a locked
destination, a second open city, duplicate views, final close and a new
city. A second process uses Load City twice, checks the road, sign and
paused clock, saves the changed speed and advances the simulation.

The test also runs the simulator against three saves from those processes.
It verifies five years of calendar advancement, the balances of the two
unbuilt cities and continued population and power in the edited city.
The saved files and bundled city must stay byte-for-byte unchanged.
Build both the simcity2000 and simcity2000_simulate targets for this test.

The dialog tests use the classic Windows picker. Interactive builds request
the system picker through MFC.

Run the non-demo check from the repository root with
`ctest --test-dir build/full -C Release -R SaveLifecycle --output-on-failure`.
`CommandRouting` and `DemoLifecycle` cover commands in both configurations.
