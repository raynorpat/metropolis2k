# M3 music playback

The desktop player uses the five IDs from simdemo.exe 0041EB12 in order.
CMake copies the supplied MID files beside the application under data_files.
No tracks are stored in Git. The desktop starts playback on launch and
repeats the playlist. Options > Music stops playback, releases the device
and starts again at the first track when reenabled. Smoke tests and the
headless runner never start audio. The [numeric callback](../m1/music-callback.md)
and simulation random streams remain independent.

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
  identifies the selected device type. Missing and invalid tracks are
  skipped. A pass with no playable files ends the worker.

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
hardware patches, WAV effects, original per-event music triggers and
listening tests on real devices remain open.

## Verification

```powershell
cmake --build build --config Release --target simcity2000_music_tests simcity2000
ctest --test-dir build -C Release -R "^Music$" -V
```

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
