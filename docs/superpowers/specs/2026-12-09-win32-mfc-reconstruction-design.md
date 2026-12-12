# SimCity 2000 Win32 MFC Reconstruction Design

**Status:** approved design, M0 scope
**Date:** 2026-12-09

## Goal

Reconstruct the SimCity 2000 for Windows 95 interactive demo as readable, buildable C++ that preserves the original MFC document/view architecture and reads the demo's original data files at runtime. The end goal is full demo parity; this document specifies the first milestone (M0 Foundation) and the overall milestone decomposition.

## Source artifact

| Item | Value |
|---|---|
| Archive | `sc295dmo.zip`, 1,729,064 bytes, SHA-256 `607FC8923E694A347BB22185A607BD3456575ECFA5986C6D41466E60EF09CCD4` |
| Installer | InstallShield 3 (Win16 `SETUP.EXE`, payload `DATA.Z`) |
| Extractor | `unshield` 0.2.0 (Rust crate), `unshield extract DATA.Z <dir>` |
| Game executable | `simdemo.exe`, 1,203,712 bytes, SHA-256 `4AA2E3A2C11CEA2CEB0A2475042623BDCDDBBC631D4FC874BF51FADB4FD58FF0` |
| Format | PE32, i386, GUI, image base `0x400000`, linker 2.55 |
| Framework | Static MFC 3.x (`CSimcityDoc`, `CSimcityView`, `Afx*` `CRuntimeClass` metadata, `SIMVW.CPP` strings) |
| Imports | `KERNEL32`, `USER32`, `GDI32`, `WINMM`, `COMCTL32`, `comdlg32`, `ADVAPI32`, `SHELL32`, `WINSPOOL` |
| Extra binary | `D2HTOOLS.DLL`, Win16 NE Doc-To-Help WinHelp extension (for `.HLP` files; not imported by `simdemo.exe` and not needed) |
| Data files | `LARGE.DAT` 681,180; `SMALLMED.DAT` 246,572; `SPECIAL.DAT` 50,376; `TEXT_USA.DAT` 42,974; `TEXT_USA.IDX` 1,352; `DEMOCITY.SC2` 67,514; BMP/MID/WAV assets |

`DEMOCITY.SC2` in this build is 67,514 bytes and starts with a `CNAM` chunk; the Mac/DOS demo city is 67,436 bytes without `CNAM`, so the Win32 loader must accept optional `CNAM` and be validated against the Win95 `.sc2` file rather than assume the Mac/DOS copy. Record `sc295dmo.zip`, `simdemo.exe`, and `unshield` 0.2.0 in `reports/provenance.md`.

## Milestones

| Milestone | Deliverable | Exit condition |
|---|---|---|
| **M0 Foundation** | MFC shell, resources, asset loaders, map rendering, menus and basic input | Builds, launches, loads `DEMOCITY.SC2`, draws the city map |
| M1 Simulation | Monthly tick, zones, growth, power/water, land value, crime, pollution | Demo city evolves with plausible values |
| M2 Tools and UI | Tool palette, status bar, dialogs (budget, disasters, newspaper), scenario behavior | All demo menus/tools reachable and functional |
| M3 Audio | WINMM MIDI/WAV playback, effects and music | Demo music and effects play |
| M4 Parity polish | Demo limits, timing, input edge cases | Behavior matches the original demo in side-by-side checks |

Full parity is the program goal; each milestone gets its own implementation plan.

## M0 scope

In scope:

- CMake project generating a Visual Studio solution for **Win32 x86** with **static MFC** (`CMAKE_MFC_FLAG=1`, `/MT` Release / `/MTd` Debug) and **MBCS (`_MBCS`)** character set, matching the original's static linkage, 32-bit target, and Win95 ANSI string model.
- MFC document/view shell: `CSimcityApp`, `CMainFrame`, `CSimcityDoc`, `CSimcityView`, with message maps and startup matching the original's window/menu creation (confirm SDI `CFrameWnd` vs MDI `CMDIFrameWnd` from `simdemo.exe` `CRuntimeClass` metadata).
- Resource extraction pipeline: a build/configure-time tool extracts menu, dialog, string-table, icon, cursor, bitmap, accelerator, and custom type-240 resources from the caller-supplied `simdemo.exe` `.rsrc` into a git-ignored generated directory, preserving original IDs. Only the extractor script and clean-room `resource.h` IDs are committed—never extracted copyrighted art or strings.
- Data loaders (pure C++, no MFC dependency):
  - `CityFile`: big-endian `FORM`/`SCDH` container, optional raw `CNAM` (32 B), raw `ALTM` (32,768 B, 128×128 `uint16_t`), and RLE-decoded chunks (`MISC`, `XTER`, `XBLD`, `XZON`, `XBIT`, etc.); exposes a validated city model with map dimensions and tile arrays.
  - `SpriteBank`: Win95 self-contained `LARGE.DAT`, `SMALLMED.DAT`, `SPECIAL.DAT` (embedded index + encoded 8-bit sprites, format verified against `simdemo.exe`) and 256-color palette (`PAL_MSTR.BMP`).
  - `TextBank`: `TEXT_USA.DAT`/`TEXT_USA.IDX` lookup by id.
- Rendering (Win32 GDI, no MFC dependency): top-down 8-bit palettized `CreateDIBSection` + `BitBlt`, isometric back-to-front painter's-order terrain (`ALTM`/`XTER`) and building (`XBLD`) tile drawing for the loaded city, plus viewport scrolling/panning and zoom sufficient to display the demo map.
- Basic input and menus: mouse/keyboard plumbing, startup load of `DEMOCITY.SC2`, `File -> Exit` (Quit) path, window sizing and repaint.
- Error handling: `data/` loaders return structured error results; the MFC shell surfaces missing or corrupt data files in a clear message box and exits cleanly, with no silent partial loads.
- Tests: headless plain-C++ unit and golden tests for the city container, RLE decode, sprite index/decode, text lookup, and offscreen DIB frame render; a build smoke test; and a launch smoke test for `simcity2000.exe`.

These targets preserve source/ANSI/string-model fidelity with the original, not binary or OS compatibility: the rebuilt executable links the installed modern MFC 14.5 and is not intended to run on Windows 95.

Out of scope for M0: simulation tick, tools, budget/disaster dialogs, newspaper, audio, scenario logic, map rotation, underground view, palette animation, data overlays, `File -> Save`, and the Win16 `D2HTOOLS.DLL` WinHelp extension.

## Architecture

```
simcity2000/
  CMakeLists.txt
  app/        CSimcityApp, CMainFrame, CSimcityDoc, CSimcityView
  data/       CityFile, SpriteBank, TextBank, Palette
  render/     Dib, TileBlitter, MapRenderer
  ui/         Menu and command handlers, status bar
  sim/        City model types shared by M0 and M1
  tests/      loader and format tests
  resources/  clean-room resource.h and extractor script; generated .rc and icons/bitmaps live in build/ (git-ignored)
  data_files/ original demo data copied at build time (git-ignored)
```

Each unit has one responsibility and a narrow interface: `CityFile` returns a validated city model (or structured error), `SpriteBank` returns indexed sprites, `MapRenderer` draws a model through a Win32 GDI DIB, and the MFC view owns the window, message boxes, and input. `sim/`, `data/`, and `render/` stay free of MFC dependencies so M0 and M1 share one city model and tests run headless without MFC UI initialization.

## Data flow

1. `CSimcityApp::InitInstance` creates the main frame, document template and view, and triggers loading `DEMOCITY.SC2`.
2. The document opens `DEMOCITY.SC2` through `CityFile`, which validates big-endian `FORM`/`SCDH`, reads optional raw `CNAM`, then iterates chunks (raw `ALTM` and RLE-decoded tile/state chunks) into the city model.
3. The view asks `SpriteBank` for the tile sprites and `MapRenderer` draws them in isometric back-to-front order into a top-down 8-bit DIB using `PAL_MSTR.BMP`, then blits to the window with `BitBlt`.
4. Menu commands route through the frame to document/view methods; M0 implements startup load, repaint, and `File -> Exit` (Quit).

## Build

- CMake 3.25+, Visual Studio generator (e.g. `-G "Visual Studio 18 2026"`), `-A Win32`.
- Prerequisite: Visual Studio "C++ MFC for latest build tools (x86 & x64)" component installed.
- Static MFC via `set(CMAKE_MFC_FLAG 1)`, `CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>"`, and MBCS (`_MBCS`, `CharacterSet=MultiByte`). These settings are scoped to `simcity2000/app/CMakeLists.txt` so the test harness and future MFC-free libraries cannot inherit static MFC.
- Output `simcity2000.exe` in `build/bin/<Config>/`, with a post-build step copying `data_files/` to `$<TARGET_FILE_DIR:simcity2000>/data_files` (so both Debug and Release runs find assets).
- Game data and extracted `.rsrc` assets are never committed; a CMake configure/build step takes a caller-supplied directory (`-DSC2K_DEMO_DIR=<dir>`) to extract resources from `simdemo.exe` into `build/generated_rsrc/` and copy demo data files. Update `.gitignore` for `sc295dmo.zip`, `build/`, and `simcity2000/data_files/`.

## Reconstruction workflow

The binary is the specification. M0 starts a Ghidra PE project for `simdemo.exe` under git-ignored `work/ghidra/` and applies the same discipline as the Mac track:

- import the PE32 i386 binary, recover `CSimcity*`/`Afx*` class hierarchies and message routing from MFC 3.x `CRuntimeClass` structs (`m_lpszClassName`, `m_pBaseClass`, `GetRuntimeClass`) and `AFX_MSGMAP` tables (linker 2.55 / VC++ 2.x predates MSVC C++ RTTI), and record class and function boundaries in `reports/win32_functions.tsv`;
- name a function only when a second signal agrees (`CRuntimeClass`/class membership, message map entries, imports, resource IDs, string references, call relationships);
- port one function at a time into the matching C++ class, with a test for data-format code and a compile check for UI code;
- keep a ledger row per function with evidence, status and the C++ symbol it maps to.

Functions that cannot be attributed stay out of M0 rather than being guessed.

## Testing

- A plain C++ test executable (no third-party dependency, no MFC UI dependency), run through CTest, covering `CityFile` chunk parsing (with and without `CNAM`), RLE edge cases, sprite index/decode bounds, and text lookup.
- Golden tests using `DEMOCITY.SC2`, `TEXT_USA.DAT`/`TEXT_USA.IDX`, `PAL_MSTR.BMP`, and the three sprite banks: expected chunk count, city dimensions, first tile values, first sprite dimensions, and sample text IDs.
- A headless render test in the plain C++ suite that loads `DEMOCITY.SC2` via `CityFile` and renders one frame through `MapRenderer` into an offscreen 8-bit `Dib`, verifying non-empty output.
- A launch smoke test for `simcity2000.exe` (bounded launch/exit or `--smoke-test` path) verifying MFC startup and `DEMOCITY.SC2` load, plus a manual side-by-side check against the original `simdemo.exe` for the M0 screens.

## Error handling

- `data/` loaders return structured error codes and messages (never call `AfxMessageBox` directly, so headless tests never block on modal dialogs); the MFC `app/` layer displays the message box and exits cleanly.
- Missing data file: message box naming the file, then exit.
- Invalid container or chunk: message box with the chunk id and offset, then exit.
- Truncated sprite or text file: fail the load rather than render partial data.
- Unsupported custom resource: keep the bytes and log, do not fail startup.

## Risks

- Static MFC 3.x code inflates the binary, and VC++ 2.x predates standard C++ RTTI; class recovery must trace MFC `CRuntimeClass` and `AFX_MSGMAP` tables rather than relying on Ghidra's C++ RTTI analyzer alone. Functions that cannot be attributed stay out of M0.
- The Win95 `.sc2` variant differs from the Mac/DOS demo city (`CNAM` present, different size); the loader must be validated against the Win95 file while still accepting `CNAM`-less cities.
- Extracting `.rsrc` from `simdemo.exe` must produce a clean `.rc` that compiles under modern `rc.exe` (e.g. custom type-240 resources and legacy Win95 dialog styles) without committing copyrighted assets.
- Full parity is a long program; M0 is deliberately a runnable slice, not a feature-complete game.

## Acceptance criteria for M0

1. [x] `cmake --build` produces `simcity2000.exe` on Win32 x86 with static MFC and MBCS.
2. [x] Launching the exe opens the MFC frame and menu bar.
3. [x] The app loads `DEMOCITY.SC2` and renders the isometric demo city map.
4. [x] Menus open; `File -> Exit` (Quit) exits cleanly.
5. [x] Unit, golden, headless render, and launch smoke tests pass.
6. [x] No original game data or extracted copyrighted resources are committed to the repository.

Verified 2026-12-10 with the caller-supplied demo directory: complete Debug and
Release builds and all ten CTest cases pass. `dumpbin` confirms PE32 x86 and
neither build imports MFC or CRT DLLs. Interactive startup/navigation/menus and
clean exit were checked in Task 9; Task 10 compared the running original's
paused DEMOCITY map with the reconstruction and corrected the outside-map
background to PAL_MSTR index 130 (RGB 55,23,0).

`--smoke-test` creates the real MFC document/view/template objects, loads runtime
assets and the demo city, renders that document to an offscreen DIB, checks its
tile count and nonuniform output, and exits without entering the interactive
message loop. Smoke failures, including MFC-owned message boxes, become stderr
diagnostics and exit status 1. CTest also checks missing and corrupt cities in
isolated temporary runtime copies; each child has a 10-second timeout. Normal
interactive errors continue to use message boxes.

The original's per-game HKCU registration/path profile was backed up for the
comparison and restored exactly afterward; its executable remained unchanged.
The visual check covers M0 map geometry, static palette and menu layout, not
pixel-registered or full-game parity. Original tool/status panels, labels,
traffic/animation, simulation progression and viewport/input timing remain in
M1–M4. Human review of this runnable M0 passed on 2026-12-10: the user
confirmed "review passes, looks good". The M1 entry gate is satisfied.

## M1 review build

The document now owns a simulation session, logical callback host and driver.
Views paint only committed map data. The same engine runs in the console
application. The [acceptance record](../../../reports/m1/acceptance.md)
describes the tested replay policy, original evidence and remaining desktop
differences. The M1 review is separate from the earlier M0 sign-off.
