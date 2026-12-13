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
ctest --test-dir build/sdl -C Release -R '^SDLDesktop$' --output-on-failure
build/sdl/bin/simcity2000_sdl
```

The desktop opens DEMOCITY.SC2. Use `--assets DIR` to relocate runtime data
and `--city FILE` to open another city. With `SIMCITY2K_DEMO=ON`, only the
demo city can be loaded and new/save commands are hidden. The SDL frontend
does not implement the timed Windows demo showcase.

Right-drag to pan, scroll to zoom and left-click to inspect or build.
Drag between tiles for zoning and transport. Use the sidebar to select
speed, rotate the view, show underground infrastructure or change data layers.
The File menu supports new cities and loading and saving by path. This is
a separate desktop frontend with a subset of the MFC dialogs.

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
