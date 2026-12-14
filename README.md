# simcity2k

Reverse engineering and decompilation of SimCity 2000 for classic Mac OS.

- Primary target: `SimCity 2000 Demo.sit` (Mac, StuffIt 5)
- Second track: `SC2KDEMO.zip` (MS-DOS), used for data-format reference and cross-checks

Plans live in `docs/superpowers/plans/`, findings in `docs/findings.md`, generated
reports in `reports/`, tools in `tools/`, Ghidra scripts in `ghidra_scripts/` and
tests in `tests/`.

## Headless build on Linux

Use a C++17 compiler, CMake 3.25 or newer, Ninja, Python 3 and OpenSSL
development headers (1.1 or newer). On Ubuntu the packages are
`build-essential cmake ninja-build python3 libssl-dev`. From the repository root
with the extracted demo in `work/win95`, run

```sh
cmake -S simcity2000 -B build/linux -G Ninja -DCMAKE_BUILD_TYPE=Release -DSC2K_DEMO_DIR=work/win95
cmake --build build/linux
ctest --test-dir build/linux -C Release --output-on-failure
build/linux/bin/simcity2000_simulate --help
```

Keep the original filename case on case-sensitive filesystems. Omit
`SC2K_DEMO_DIR` to build without game data. Tests that require the extracted
tables are then omitted or skipped, and live simulation requires a rebuild
with those tables.

The POSIX build supports city saves, CPU rendering with indexed pixels and
palette updates, MIDI parsing and optional DBOPL synthesis. The runner uses OpenSSL for
SHA-256. It takes shared advisory locks on inputs and rechecks their identity
and contents before publishing a report. Use a trusted local directory for
outputs because other processes can ignore advisory locks.

## Linux desktop with SDL3 and Dear ImGui

Install the headless prerequisites above and SDL 3.2 or newer with development
headers (`libsdl3-dev` on Ubuntu 26.04). CMake downloads Dear ImGui 1.92.5
and verifies its SHA-256. For an offline build, add
`-DFETCHCONTENT_SOURCE_DIR_IMGUI=/absolute/path/to/imgui-1.92.5`.

```sh
cmake -S simcity2000 -B build/sdl -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DSIMCITY2K_SDL3=ON -DSIMCITY2K_DEMO=OFF -DSC2K_DEMO_DIR=work/win95
cmake --build build/sdl --target simcity2000_sdl
ctest --test-dir build/sdl -C Release -R '^SDL' --output-on-failure
build/sdl/bin/simcity2000_sdl
```

The desktop opens the welcome screen. Choose Load City to open the supplied
DEMOCITY.SC2 or browse to another file. In full builds, `--city FILE` skips the
welcome screen. Use `--assets DIR` to relocate the city, graphics and audio
files. The build extracts toolbar icons, advisor portraits and UI strings from the
supplied demo executable. Keep the generated bitmaps and HelpImages.bin in the build tree.

Drag the ridged strip at the top of the floating toolbox to move it. Choose
Windows > Reset Toolbox Position to put it back. Right-click or hold a
toolbox button for choices. Left-drag to zone or lay
connections, right-drag the map to pan and scroll to zoom. Use Ctrl+P to
pause, Ctrl+1 through Ctrl+4 for speed, Ctrl+B for Budget and Ctrl+O for
Ordinances. The Windows menu opens City Map, Population, SimNation, Graphs
and Industry. The Newspaper menu controls subscriptions and opens issues.
Click the book beside a budget row to review its accounts or the speech
bubble for advice. Press F1 to search the text extracted at build time from
`SC2USA.HLP`. The viewer displays the original illustrations. Solid green
underlines open related topics and dotted underlines open definitions.
Use Back to return to the previous topic. WinHelp macros are not executed.

The file dialogs support folder navigation, filters and typed paths. Save
City As adds `.sc2` when no extension is given and asks before replacing a
file. The scenario chooser scans the game directory, its SCENARIOS and SCEN
subdirectories, and a sibling SCENARIOS directory. Select a scenario to
preview its time limit, summary and picture, or use Browse to add a file.

The SDLDialogs test exercises the help viewer, advisors, account books,
newspaper, bridge choices, team naming, scenario results, growth legend,
emergency dispatch and earthquake shake in both builds.
It also checks file selection in full builds. To capture sample dialogs as
BMP files, set `SC2K_DIALOG_SCREENSHOTS` to an existing output directory
when running `simcity2000_sdl --dialogs`.

With `SIMCITY2K_DEMO=ON`, Load Demo City starts the supplied city. New City
and Edit New Map remain available. Loading other cities or scenarios and
saving are restricted. The showcase counts 9,000 active 200 ms beats,
including paused simulation time. The map editor and modal dialogs suspend
the countdown. At five minutes remaining, a warning starts a sequence of
disaster requests spaced 20 seconds apart. Dismiss the final notice to
return to the welcome screen. The SDLCountdown test runs this lifecycle
with accelerated time using `--demo-lifecycle`.

SDL mixes WAV effects with MIDI music synthesized by DBOPL. Disable the
synthesizer with `-DSIMCITY2K_DBOPL=OFF` for effects only. The desktop can
run without a playback device. The SDLDesktop test uses SDL's dummy drivers
and software renderer. Run `build/sdl/bin/simcity2000_sdl --smoke` to check
the local display, simulation and playback device for about two seconds.

## Windows desktop build

The Win32 project in `simcity2000/` builds the MFC desktop app by default.
Pass `-DSIMCITY2K_WIN32_MFC=OFF` to CMake to omit the app, its resources
and desktop tests. The simulator, core libraries and non-MFC tests remain
available. Both configurations currently require MSVC and a Visual Studio
Win32 generator. The separate `SIMCITY2K_DEMO` option controls demo
restrictions when the desktop app is enabled.

The `WIN32` guard selects Windows services including WinMM sound and MIDI
output, GDI presentation, timers, file publication and hashing. Only the
desktop UI also requires `SIMCITY2K_WIN32_MFC`. MIDI parsing, song selection
and DBOPL synthesis do not depend on MFC or WinMM.

SimCity 2000 is copyright Maxis and Electronic Arts. No raw game files are
committed; `work/` is ignored for that reason.
