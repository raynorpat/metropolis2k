# M3 music playback

The desktop plays one track per accepted event. CMake copies supplied MID
files from SC2K_DEMO_DIR into data_files. No tracks are stored in Git.

## Event routing

The rotation in simdemo.exe 0041EB12 is 10001, 10004, 10008, 10012,
10018, then 10001 again. A direct cue replaces the current track and
leaves the rotation position alone. The sequence belongs to the application
and survives changes of document.

| Event | Behavior | Original code |
| --- | --- | --- |
| Startup | Request the next track if idle | 0041EB8F |
| City or editor entry, editor exit, return to city after a disaster | Advance if idle | 00476EB5, 0041E9FA with a nonzero argument |
| Deactivation, hide or minimize | Stop music and release the device | 004078DD, 00408231, 0040819B |
| Reactivation with a city | Advance if idle | 004078DD, 00408231 |
| Music off, then on | Stop, then advance the rotation | 0040BC58 |
| Enter disaster mode | Request 10004 on the transition, including a city loaded in that mode | 0044DEC6, 00476EB5 |
| About | Request 10001 on entry and again after 101 idle ticks of 50 ms | 00477A9E, 004784D4, 00478401 |
| Successful recreation facility | Request 10010 | 00432A85 group 14 |
| Manual or annual budget | One feedback draw selects 10016, 10005, 10002 or 10010 | 00463C4E |
| Playback completion | Close the finished track and wait for an event | 00407AAF, 0046F6C4, 0046F6ED |

The desktop uses application activation and minimize/restore messages for
visibility changes. A repeated direct request starts the track over.
The About timer follows the lifetime of the reconstructed modal dialog.

The supplied demo has the five rotation files. The four additional budget
and recreation IDs are optional at configure time. As in 0046FFF3, replacing
the current track stops it before attempting to open the new one. A missing
file therefore leaves silence until the next accepted event.

## Simulation inputs

The [monthly callback](../m1/music-callback.md) reads the live playback
flag. While idle it can draw a selector from 0 to 18. The original gate at
0046FF3A rejects these values because valid IDs start at 10000. The
simulation retains the draws without turning those selectors into songs.
Annual budgets reuse the existing phase 0 music selection. Manual budgets
consume one feedback draw even on cancel or mute. Ordinances bypass it.

Silent tests and the headless runner never open devices. The desktop
year comparison keeps the reference profile's fixed playback value of 1
so that the two simulations consume exactly the same random draws.

## Output selection

* By default the player tries WinMM MIDI devices reporting
  [MOD_SWSYNTH](https://learn.microsoft.com/en-us/windows/win32/api/mmeapi/ns-mmeapi-midioutcapsa).
  Microsoft software devices have priority. External MIDI ports are skipped.
* If none opens, or sending a short message fails, the current track
  starts from the beginning through DBOPL. Stereo 16-bit PCM at 44,100 Hz
  goes to the default waveOut device in four 1,024-frame buffers.
  If no output opens, the simulation continues silently.
* Launch with `--music=winmm` or `--music=opl3` to isolate one output.
  A forced device never falls back to the other. OutputDebugString
  identifies the selected device type. Each worker closes its output
  on completion or cancellation.

## Build and attribution

[rofl0r/dbopl](https://github.com/rofl0r/dbopl/tree/37d2e359c722872722b755c7beee19af126c65e9)
is vendored in simcity2000/thirdparty/dbopl at that revision. The DOSBox
sources and upstream README are unchanged. The directory includes the
GNU GPL version 2 text. The upstream source headers specify GPL-2.0-or-later.
The static DBOPL target is enabled by default. To omit that dependency
configure with `-DSIMCITY2K_DBOPL=OFF`. This switch is independent of
`SIMCITY2K_DEMO`.

The MIDI decoder supports formats 0 and 1, metrical divisions, tempo
changes, running status and merged tracks. SysEx payloads are skipped.
The OPL3 path maps general MIDI instrument families to original two-operator
patches across 18 voices. It handles pitch bend, sustain, expression,
volume and stereo pan. Percussion uses a simplified envelope. Exact
hardware patch matching remains open. The user confirmed audible music
and effects and signed off on M3. The WinMM run had audible output.
The offline DBOPL checks below cover all five tracks.

## Verification

```powershell
cmake --build build --config Release --target simcity2000_music_tests simcity2000
ctest --test-dir build -C Release -R "^Music$" -V
```

CommandRouting exercises the rotation, mute and activation gates with a
silent track recorder. BudgetDialog checks the playback input, the manual
draw, the annual cue before the dialog, cancellation and suppressed budgets.
Music checks rotation wraparound, fixed cues and the rejected ID range.
Music tests use fake output devices for priority, unavailability, send
failure, sticky fallback and forced modes. They check malformed input,
tempo changes and running status. With DBOPL enabled they also check pan,
note release and offline rendering through the last event of each track.

| ID | Channel messages | Seconds | Absolute PCM peak |
| --- | ---: | ---: | ---: |
| 10001 | 2853 | 57.12 | 23480 |
| 10004 | 2763 | 97.95 | 26646 |
| 10008 | 3480 | 186.83 | 23860 |
| 10012 | 2232 | 65.29 | 21024 |
| 10018 | 5836 | 102.91 | 28121 |
