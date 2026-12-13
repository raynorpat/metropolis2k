# simcity2k

Reverse engineering and decompilation of SimCity 2000 for classic Mac OS.

- Primary target: `SimCity 2000 Demo.sit` (Mac, StuffIt 5)
- Second track: `SC2KDEMO.zip` (MS-DOS), used for data-format reference and cross-checks

Plans live in `docs/superpowers/plans/`, findings in `docs/findings.md`, generated
reports in `reports/`, tools in `tools/`, Ghidra scripts in `ghidra_scripts/` and
tests in `tests/`.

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
