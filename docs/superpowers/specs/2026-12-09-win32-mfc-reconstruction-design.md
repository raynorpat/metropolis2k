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
| Framework | Static MFC (`CSimcityDoc`, `CSimcityView`, `Afx*` RTTI, `SIMVW.CPP` strings) |
| Imports | `KERNEL32`, `USER32`, `GDI32`, `WINMM`, `COMCTL32`, `comdlg32`, `ADVAPI32`, `SHELL32`, `WINSPOOL` |
| Extra binary | `D2HTOOLS.DLL`, Win16 NE helper; not needed for M0 |
| Data files | `LARGE.DAT` 681,180; `SMALLMED.DAT` 246,572; `SPECIAL.DAT` 50,376; `TEXT_USA.DAT` 42,974; `TEXT_USA.IDX` 1,352; `DEMOCITY.SC2` 67,514; BMP/MID/WAV assets |

`DEMOCITY.SC2` in this build is 67,514 bytes and starts with a `CNAM` chunk; the Mac/DOS demo city is 67,436 bytes without `CNAM`, so the Win32 loader must follow the Win95 `.sc2` layout rather than assume the Mac copy.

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

- CMake project generating a Visual Studio solution for **Win32 x86** with **static MFC** (`/MT`), matching the original's static linkage and 32-bit target.
- MFC SDI application: `CSimcityApp`, `CMainFrame`, `CSimcityDoc`, `CSimcityView`, with message maps and startup matching the original's window/menu creation.
- Resource extraction from `simdemo.exe` `.rsrc` into a project `.rc` preserving menu, dialog, string-table, icon, cursor, bitmap and accelerator IDs. The custom resource type 240 is preserved as-is.
- Data loaders:
  - `CityFile`: `FORM`/`SCDH` container, `CNAM`/`MISC` and chunk iteration with the documented RLE scheme; exposes a city model with map dimensions and tile arrays.
  - `SpriteBank`: `LARGE.DAT`, `SMALLMED.DAT`, `SPECIAL.DAT`; sprite index plus pixel data and palette (`PAL_MSTR.BMP`).
  - `TextBank`: `TEXT_USA.DAT`/`TEXT_USA.IDX` lookup by id.
- Rendering: GDI DIB sections, 8-bit palettized blit, terrain and building tile drawing for the loaded city, view scrolling and zoom state sufficient to display the demo map.
- Basic input and menus: mouse/keyboard plumbing, File/Quit path, window sizing and repaint.
- Error handling: missing or corrupt data files produce a clear message box and a clean exit; no silent partial loads.
- Tests: unit tests for the city container, RLE decode, sprite index, text lookup; a build smoke test; a launch smoke test that loads `DEMOCITY.SC2` and renders at least one frame.

Out of scope for M0: simulation tick, tools, budget/disaster dialogs, newspaper, audio, scenario logic, and the Win16 `D2HTOOLS.DLL` path.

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
  resources/  extracted .rc and icons/bitmaps
  data_files/ original demo data copied at build time (git-ignored)
```

Each unit has one responsibility and a narrow interface: `CityFile` returns a validated city model, `SpriteBank` returns indexed sprites, `MapRenderer` draws a model through a DIB, and the MFC view owns the window and input. `sim/` holds plain data structures so M0 and M1 share one city model.

## Data flow

1. `CSimcityApp::InitInstance` creates the main frame, document template and view.
2. The document opens `DEMOCITY.SC2` through `CityFile`, which validates `FORM`/`SCDH`, reads `CNAM`, then iterates chunks and decodes the RLE spans into tile arrays.
3. The view asks `SpriteBank` for the tile sprites and `MapRenderer` draws them into a DIB using the palette, then blits to the window.
4. Menu commands route through the frame to document/view methods; M0 implements open/quit and repaint.

## Build

- CMake 3.25+, Visual Studio 18 generator, `-A Win32`.
- MFC static libraries from the installed ATL/MFC component; `UseOfMfc=Static`.
- Output `simcity2000.exe` in `build/bin`, with `data_files/` beside it.
- Game data is never committed; a CMake step copies the extracted demo files from a caller-supplied directory.

## Reconstruction workflow

The binary is the specification. M0 starts a Ghidra PE project for `simdemo.exe` and applies the same discipline as the Mac track:

- import the PE, let RTTI analysis recover `CSimcity*`/`Afx*` class relationships, and record class and function boundaries in `reports/win32_functions.tsv`;
- name a function only when a second signal agrees (RTTI/class membership, imports, resource IDs, string references, call relationships);
- port one function at a time into the matching C++ class, with a test for data-format code and a compile check for UI code;
- keep a ledger row per function with evidence, status and the C++ symbol it maps to.

Functions that cannot be attributed stay out of M0 rather than being guessed.

## Testing

- A plain C++ test executable with no third-party dependency, run through CTest, covering `CityFile` chunk parsing, RLE edge cases, sprite index bounds, and text lookup.
- Golden tests using `DEMOCITY.SC2` and the three sprite banks: expected chunk count, city dimensions, first tile values, first sprite dimensions.
- A headless launch test that constructs the document, loads the city, and renders one frame to an offscreen DIB.
- Manual side-by-side check against the original `simdemo.exe` for the M0 screens.

## Error handling

- Missing data file: message box naming the file, then exit.
- Invalid container or chunk: message box with the chunk id and offset, then exit.
- Truncated sprite or text file: fail the load rather than render partial data.
- Unsupported custom resource: keep the bytes and log, do not fail startup.

## Risks

- Static MFC code inflates the binary; class recovery relies on RTTI strings and the `CSimcity*`/`Afx*` names. Functions that cannot be attributed stay out of M0.
- The Win95 `.sc2` variant differs from the Mac/DOS demo city (`CNAM`, different size); the loader must be validated against this file, not the Mac one.
- The original `D2HTOOLS.DLL` is Win16; if M0 rendering depends on it, that path needs separate treatment. M0 targets GDI only.
- Full parity is a long program; M0 is deliberately a runnable slice, not a feature-complete game.

## Acceptance criteria for M0

1. `cmake --build` produces `simcity2000.exe` on Win32 x86 with static MFC.
2. Launching the exe opens the MFC frame and menu bar.
3. The app loads `DEMOCITY.SC2` and renders the demo city map.
4. Menus open; File/Quit exits cleanly.
5. Unit and golden tests pass.
6. No original game data is committed to the repository.
