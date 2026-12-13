# SimCity 2000 Win32 MFC Reconstruction Implementation Plan

**Source spec:** `docs/superpowers/specs/2026-12-09-win32-mfc-reconstruction-design.md`  
**Driver:** `dev-spec-driven` + `dev-test-driven` (binary-as-specification via Ghidra)  
**Date:** 2026-12-09

## Overview

Reconstruct the SimCity 2000 for Windows 95 interactive demo (`simdemo.exe`) as readable, buildable Win32 x86 C++ using static MFC (`CMAKE_MFC_FLAG=1`, MBCS) while loading the original demo data files at runtime. This document provides a detailed, task-by-task execution plan for **M0 Foundation** and a structured milestone roadmap for **M1â€“M4** (each subsequent milestone receives its own detailed implementation plan upon passing the prior milestone's exit gate).

## Architecture Decisions

- **Binary is the specification:** Every class hierarchy, file format, and UI/rendering behavior is verified against `simdemo.exe` in a Ghidra PE32 project (`work/ghidra/`), tracing MFC 3.x `CRuntimeClass` and `AFX_MSGMAP` tables rather than assuming VC++ 4.0+ C++ RTTI.
- **MFC-free core:** `sim/`, `data/`, and `render/` have zero MFC dependencies (pure C++ plus Win32 GDI in `render/Dib`). Data loaders return structured errors; only `app/` shows `AfxMessageBox`. This allows headless plain-C++ unit, golden, and offscreen DIB render tests without MFC UI initialization.
- **No copyrighted assets in git:** Neither original demo data nor extracted `.rsrc` bitmaps/icons/strings are committed. A configure/build step takes `-DSC2K_DEMO_DIR=<dir>`, extracts resources from `simdemo.exe` into `build/generated_rsrc/`, and copies runtime data into `$<TARGET_FILE_DIR:simcity2000>/data_files`.
- **Win95 build fidelity:** Target Win32 x86, static MFC (`/MT` Release, `/MTd` Debug), and MBCS (`_MBCS`) so string APIs and resources align 1:1 with Win95 `simdemo.exe`.

---

## Dependency Graph (M0)

```text
Task 1: Provenance, .gitignore & demo extraction
    â”‚
    â”œâ”€â”€ Task 2: Ghidra PE import & MFC CRuntimeClass / AFX_MSGMAP survey
    â”‚       â”‚
    â”‚       â”œâ”€â”€ Task 4: Resource extraction pipeline (.rsrc -> build/generated_rsrc/)
    â”‚       â”œâ”€â”€ Task 6: Palette & SpriteBank loaders (LARGE/SMALLMED/SPECIAL.DAT)
    â”‚       â””â”€â”€ Task 7: TextBank loader (TEXT_USA.IDX / TEXT_USA.DAT)
    â”‚
    â””â”€â”€ Task 3: CMake + static MFC Win32 shell + CTest harness
            â”‚
            â”œâ”€â”€ Task 5: sim/ City model & data/CityFile loader (.sc2)
            â”‚       â”‚
            â”‚       â””â”€â”€ Task 8: render/ Dib, TileBlitter & MapRenderer (depends on 5, 6)
            â”‚               â”‚
            â”‚               â””â”€â”€ Task 9: MFC shell integration & menus (depends on 2, 3, 4, 8)
            â”‚                       â”‚
            â”‚                       â””â”€â”€ Task 10: M0 verification, smoke test & spec reconciliation
```

---

## M0 Foundation: Detailed Task Plan

### Phase 0.1: Environment, Provenance & Binary Ground Truth

#### Task 1: Workspace hygiene, provenance, and demo extraction
**Doubt:** no  
**Description:** Update `.gitignore` to exclude Win95 archives, CMake build trees, runtime data copies, and generated resources; record `sc295dmo.zip`, `simdemo.exe`, and `unshield` 0.2.0 in `reports/provenance.md`; extract `DATA.Z` into git-ignored `work/win95/` and verify expected file sizes and hashes against the spec.

**Acceptance criteria:**
- [ ] `.gitignore` ignores `sc295dmo.zip`, `build/`, `simcity2000/data_files/`, and `simcity2000/build/`.
- [ ] `reports/provenance.md` documents `sc295dmo.zip`, `simdemo.exe`, and `unshield` 0.2.0 with sizes and SHA-256 hashes matching the spec.
- [ ] Extracted demo files exist under `work/win95/` (`simdemo.exe`, `LARGE.DAT`, `SMALLMED.DAT`, `SPECIAL.DAT`, `TEXT_USA.DAT`, `TEXT_USA.IDX`, `DEMOCITY.SC2`, `PAL_MSTR.BMP`), and `git status` shows none of them as untracked (maps to M0 AC #6).

**Verification:**
- [ ] SHA-256 check on `work/win95/simdemo.exe` matches `4AA2E3A2C11CEA2CEB0A2475042623BDCDDBBC631D4FC874BF51FADB4FD58FF0`.
- [ ] `git status --short` reports only `.gitignore` and `reports/provenance.md`.

**Dependencies:** None  
**Files likely touched:** `.gitignore`, `reports/provenance.md`  
**Estimated scope:** Small (2 files)

---

#### Task 2: Ghidra PE import and MFC 3.x class/message-map survey
**Doubt:** yes  
**Description:** Import `work/win95/simdemo.exe` into a headless Ghidra project under `work/ghidra/`, run PE32 x86 analysis, and write a Ghidra script to locate MFC 3.x `CRuntimeClass` structs and `AFX_MSGMAP` tables. Record confirmed class hierarchy (including SDI `CFrameWnd` vs MDI `CMDIFrameWnd`), entry points (`CSimcityApp::InitInstance`, `CSimcityDoc`, `CSimcityView`), and loader/renderer candidate addresses in `reports/win32_functions.tsv`.

**Acceptance criteria:**
- [x] Ghidra project created under `work/ghidra/` (git-ignored) for `simdemo.exe` at image base `0x400000`.
- [x] `reports/win32_functions.tsv` exists with columns (`address`, `name`, `class`, `status`, `evidence`, `cpp_symbol`, `name_source`) and documents `CSimcityApp`, `CMainFrame`, `CSimcityDoc`, `CSimcityView`, plus confirmed base classes (`CFrameWnd` vs `CMDIFrameWnd`). `status` records behavioural confidence; `name_source` records `binary` vs `reconstructed`.
- [x] Initial function addresses identified for `.sc2` loading, `.DAT` sprite loading, `TEXT_USA` loading, and main map paint/blit routines.

**Verification:**
- [x] Headless Ghidra script runs cleanly and reproduces `reports/win32_functions.tsv`.
- [x] Manual spot-check: every `confirmed` row cites at least two agreeing signals (`CRuntimeClass`, `AFX_MSGMAP`, imports, strings, or resource IDs).

**Dependencies:** Task 1  
**Files likely touched:** `ghidra_scripts/SurveyWin32Mfc.java`, `reports/win32_functions.tsv`, `docs/findings.md`  
**Estimated scope:** Medium (3 files)

---

#### Task 3: CMake project, static MFC Win32 shell, and CTest harness
**Doubt:** yes  
**Description:** Scaffold `simcity2000/CMakeLists.txt` targeting Win32 x86 with Visual Studio generator, static MFC (`CMAKE_MFC_FLAG=1`, `/MT` Release / `/MTd` Debug), and MBCS (`_MBCS`). Add a minimal compiling `CSimcityApp`, `CMainFrame`, `CSimcityDoc`, `CSimcityView` skeleton (matching Task 2's SDI/MDI finding), an empty `simcity2000_tests` CTest target (no third-party or MFC dependency), and a post-build step copying `-DSC2K_DEMO_DIR` runtime assets to `$<TARGET_FILE_DIR:simcity2000>/data_files`.

**Acceptance criteria:**
- [x] `cmake -S simcity2000 -B build -G "Visual Studio 18 2026" -A Win32 -DSC2K_DEMO_DIR=work/win95` configures cleanly (verifying installed VS MFC x86 static libraries).
- [x] `cmake --build build --config Debug` and `--config Release` both produce `simcity2000.exe` and `simcity2000_tests.exe` with zero errors (maps to M0 AC #1).
- [x] `ctest --test-dir build -C Debug --output-on-failure` runs and passes.

**Verification:**
- [x] Build succeeds in Debug and Release.
- [x] `dumpbin /dependents build/bin/Release/simcity2000.exe` confirms no `mfc*.dll` or `vcruntime*.dll` dynamic dependency (static MFC + static CRT).
- [x] `simcity2000.exe` launches an empty MFC frame and exits cleanly when closed (maps to M0 AC #2).

**Task 3 launch evidence (2026-12-09):** A programmatic check (not visual sign-off) on Debug and Release confirmed the process stayed alive for 3 s with a visible top-level window titled `SimCity 2000`, and `WM_CLOSE` exited with code 0. The frame is intentionally empty until Task 4; a human should visually confirm the window.

**Dependencies:** Task 1, Task 2  
**Files likely touched:** `simcity2000/CMakeLists.txt`, `simcity2000/app/CMakeLists.txt`, `simcity2000/app/SimcityApp.h`, `simcity2000/app/SimcityApp.cpp`, `simcity2000/app/MainFrame.h`, `simcity2000/app/MainFrame.cpp`, `simcity2000/tests/test_main.cpp`
**Estimated scope:** Medium (5â€“6 files)

---

#### Checkpoint 1: Toolchain & Binary Ground Truth (After Tasks 1â€“3)
- [ ] Win32 x86 static-MFC MBCS executable builds in both Debug and Release
- [ ] Ghidra PE project and initial `reports/win32_functions.tsv` ledger exist
- [ ] SDI vs MDI confirmed from `simdemo.exe`
- [ ] `git status` contains zero copyrighted game files
- [ ] Review with human before proceeding to Phase 0.2

---

### Phase 0.2: Resources & Pure-C++ Data Loaders

#### Task 4: Build-time `.rsrc` extraction pipeline
**Doubt:** yes  
**Description:** Write a Python tool (`tools/extract_win32_rsrc.py`) that parses `simdemo.exe`'s `.rsrc` section and emits a compilable `.rc` script plus extracted `.ico`/`.cur`/`.bmp`/custom-type-240 payloads into `build/generated_rsrc/`, preserving original resource IDs. Commit only the extractor and clean-room `simcity2000/resources/resource.h` IDs; wire CMake to run the extractor from `-DSC2K_DEMO_DIR` and compile the generated `.rc` with `rc.exe` into `simcity2000.exe`.

**Acceptance criteria:**
- [x] Generated `.rc` compiles cleanly with MSVC `rc.exe` into `simcity2000.exe` (menus, dialogs, string tables, icons, cursors, bitmaps, accelerators, and custom type 240 preserved as raw `RCDATA`/type 240).
- [x] Launching `simcity2000.exe` displays the original menu bar and application icon (maps to M0 AC #2, #4).
- [x] No extracted `.rc`, `.ico`, `.cur`, `.bmp`, or string-table text is committed to git (maps to M0 AC #6).

**Verification:**
- [x] Unit test (pytest) for `tools/extract_win32_rsrc.py` on synthetic PE `.rsrc` fixture passes.
- [x] `cmake --build build --config Debug` links the compiled `.res` into `simcity2000.exe`.

**Task 4 evidence (2026-12-09):** `tools/extract_win32_rsrc.py` (stdlib-only PE32/resource-directory reader) emits `build/generated_rsrc/simcity2000.rc` plus 143 extracted payloads. `rc.exe` compiles the script with zero errors/warnings; the resulting exe contains 101 cursors, 35 dialog templates, 84 string tables, 35 bitmaps, 10 icons, 5 icon groups, 101 cursor groups, 7 menus, 1 accelerator table, and the 81-byte custom type-240 payload. A resource-only DLL comparison against `simdemo.exe` matched all 7 menus, all 1,048 strings (including the six `0xAE`/`0xA2` strings under `#pragma code_page(1252)`), all 35 dialogs (style, controls, and text; legacy fonts are normalized to `FW_NORMAL` 400), the accelerator table byte-for-byte, and every icon/cursor/bitmap load. All 380 emitted resources carry language `0x409` (read from the third resource-directory level, not the data entry's zero CodePage). The only deliberate omission is RT_VERSION (884 B), which is extracted to `version_1.bin` but not emitted because `rc.exe` requires a parsed `VERSIONINFO` tree; the generated `.rc` records this in a warning comment. Group icon/cursor IDs and all menu/dialog/string/bitmap/custom IDs are preserved; `rc.exe` reassigns only the internal RT_ICON/RT_CURSOR image IDs referenced from each preserved group (the groups themselves were verified to load). A fresh configure/build in both Debug and Release succeeded, and a programmatic launch check saw the visible frame, the seven original top-level menus (`&File`, `&Speed`, `&Options`, `&Disasters`, `&Windows`, `&Newspaper`, `&Help`), and non-null `WM_GETICON` handles before a clean `WM_CLOSE` exit (code 0). No generated asset is tracked.

**Dependencies:** Task 2, Task 3  
**Files likely touched:** `tools/extract_win32_rsrc.py`, `tests/test_extract_win32_rsrc.py`, `simcity2000/resources/resource.h`, `simcity2000/CMakeLists.txt`  
**Estimated scope:** Medium (4 files)

---

#### Task 5: `sim/` City model and `data/CityFile` loader
**Doubt:** yes  
**Description:** Define plain-data `CityModel` structures in `sim/` (128Ã—128 tile arrays for `ALTM`, `XTER`, `XBLD`, `XZON`, `XBIT`, `MISC` metadata, optional `CNAM` city name) and implement `data/CityFile` (pure C++, no MFC) to parse big-endian `FORM`/`SCDH` containers, optional raw `CNAM` (32 B), raw `ALTM` (32,768 B), and RLE-decoded chunks with structured error reporting (`chunk_id`, `offset`, `message`).

**Acceptance criteria:**
- [x] `CityFile` loads Win95 `DEMOCITY.SC2` (67,514 B, with `CNAM`) and Mac/DOS `DEMOCITY.SC2` (67,436 B, without `CNAM`) into a validated `CityModel`.
- [x] Malformed headers, truncated chunks, invalid RLE codes (`0`, truncated literal/repeat), and mismatched uncompressed sizes return structured errors without throwing unhandled exceptions or popping UI.
- [x] Unit and golden tests pass in `simcity2000_tests` (chunk count, dimensions 128Ã—128, city name, first tile values) (maps to M0 AC #3, #5).

**Verification:**
- [x] Write failing unit tests for RLE edge cases, missing/corrupt files, and `DEMOCITY.SC2` golden values first (TDD), then implement until green.
- [x] `ctest --test-dir build -C Debug -R CityFile --output-on-failure` passes.

**Task 5 evidence (2026-12-09):** TDD red runs failed the initial stub checks and the later padding/format regressions before the fixes; the finished loader passes 22 checks in Debug and Release. Win95 `DEMOCITY.SC2` reports 21 chunks, `CNAM` name `DEMOCITY`, `ALTM[0] = 4`, `ALTM[7738] = 3206`, `XTER[28] = 38`, `XBLD[15] = 6`, `XBIT[28] = 4`; Mac/DOS `Demo City` reports 20 chunks, no name, and the same tile values. Container/RLE errors cover malformed `FORM` size/type, short files, truncated chunk headers/payloads, RLE control `0`/`128`, truncated literal/repeat, malformed pads, and uncompressed-size mismatches, with `chunkId`/`offset`/`message` populated; `Format()` replaces non-printable ID bytes so the error is safe for `AfxMessageBox`. Both demo files chain chunks directly with no IFF pad after odd stored sizes; the loader detects padding instead of assuming it, and accepts padded odd chunks before known or unknown IDs plus a trailing pad at FORM end.

**Dependencies:** Task 3  
**Files likely touched:** `simcity2000/sim/CityModel.h`, `simcity2000/data/CityFile.h`, `simcity2000/data/CityFile.cpp`, `simcity2000/tests/test_city_file.cpp`, `simcity2000/CMakeLists.txt`  
**Estimated scope:** Medium (5 files)

---

#### Task 6: `data/Palette` and `data/SpriteBank` loaders
**Doubt:** yes  
**Description:** Verify the exact Win95 `LARGE.DAT`, `SMALLMED.DAT`, and `SPECIAL.DAT` index and pixel-encoding format in Ghidra (`simdemo.exe`), record the functions in `reports/win32_functions.tsv`, and implement pure-C++ `Palette` (`PAL_MSTR.BMP` 256-color `RGBQUAD` table) and `SpriteBank` loaders with bounds/truncation checks and structured error results.

**Acceptance criteria:**
- [x] `Palette` loads `PAL_MSTR.BMP` into 256 RGBQUAD entries and rejects missing/non-8-bit/truncated BMPs.
- [x] `SpriteBank` parses `LARGE.DAT`, `SMALLMED.DAT`, and `SPECIAL.DAT`, decodes indexed 8-bit sprites by sprite ID, and rejects truncated files or out-of-range offsets without partial loads.
- [x] Unit and golden tests pass for all three banks (sprite count, first sprite dimensions, pixel decode sanity, truncation failure) (maps to M0 AC #5).

**Verification:**
- [x] Write failing unit/golden tests first, then implement `Palette` and `SpriteBank`.
- [x] `ctest --test-dir build -C Debug -R SpriteBank --output-on-failure` passes.

**Task 6 evidence (2026-12-09):** TDD red run failed all 8 palette checks and the first SpriteBank decode before implementation; the finished loaders pass 8 palette and 22 sprite-bank checks in Debug and Release, and the test executable selects the `city`, `palette` or `sprites` suite through `argv[1]` so CTest reports the failing loader. Ghidra recovered the index at `0x004297EE` (big-endian count plus 10-byte `(id u16, offset u32, height u16, width u16)` records) and the decoder at `0x00471F56` (with clipped/mirrored variants dispatched by `0x00471B67`). The stream is `(count u8, command u8)` pairs: 0 no-op, 1 next row, 2 end, 3 skip, 4 literal indices padded to an even length; the encoder starts one row above the sprite. Transparency is positional, not index 0: skipped pixels stay unwritten while literal zero bytes are real colours (41,678 of 493,670 in `LARGE.DAT`), so sprites expose a per-pixel mask. Validated counts/first sprites are `LARGE.DAT` 501 / id 1256 32x17, `SMALLMED.DAT` 904 / id 14 8x5, `SPECIAL.DAT` 50 / id 701 64x42; every record consumes its stored span exactly, including the two-byte gap before `SPECIAL.DAT` data. Golden FNVs over pixels+mask match for the first, middle and last sprite of each bank, with IDs and dimensions asserted too, and duplicate IDs (LARGE 1204/1183, SMALLMED 334/335/834/835/6) resolve last-wins like the original table at `0x004B3DB8`. Error tests cover missing files, short/truncated indexes, offsets inside the index or past EOF, non-increasing offsets, zero dimensions, truncated literals/end markers, unknown commands, row/skip/literal overruns, truncated odd-literal padding and non-zero trailing bytes, all returning no partial bank. `PAL_MSTR.BMP` is a 101x101 uncompressed 8-bit BMP with 256 palette entries; the loader rejects non-`BM`, non-8-bit, partial-palette and truncated palette/pixel data. `Rgb` keeps PALETTEENTRY `(r,g,b,reserved)` order and `PaletteResult::ToRgbQuad()` provides Win32 `RGBQUAD` `(b,g,r,reserved)` order for Task 8's `BITMAPINFO`. The binary's exact palette-load call path remains unattributed.

**Dependencies:** Task 2, Task 3  
**Files likely touched:** `simcity2000/data/Palette.h`, `simcity2000/data/Palette.cpp`, `simcity2000/data/SpriteBank.h`, `simcity2000/data/SpriteBank.cpp`, `simcity2000/tests/test_sprite_bank.cpp`  
**Estimated scope:** Medium (5 files)

---

#### Task 7: `data/TextBank` loader
**Doubt:** no  
**Description:** Verify `TEXT_USA.IDX` / `TEXT_USA.DAT` indexing in `simdemo.exe` (recording the loader function in `reports/win32_functions.tsv`) and implement pure-C++ `TextBank` lookup by numeric text ID with strict bounds and truncation checks.

**Acceptance criteria:**
- [x] `TextBank` loads `TEXT_USA.IDX` (1,352 B) + `TEXT_USA.DAT` (42,974 B) and returns text strings by ID.
- [x] Missing IDs return not-found cleanly; truncated index/data files fail the load with a structured error.
- [x] Unit and golden tests pass for known demo text IDs and error cases (maps to M0 AC #5).

**Verification:**
- [x] Write failing unit/golden tests first, then implement `TextBank`.
- [x] `ctest --test-dir build -C Debug -R TextBank --output-on-failure` passes.

**Task 7 evidence (2026-12-09):** The TDD red run failed all 12 initial text-bank checks; the finished loader passes 13 checks in Debug and Release. Ghidra/REA decompilation of `0x004248BA` shows the whole loader/lookup: `TEXT_`/`DATA_` + `.IDX`/`.DAT` names from `PATHS`, the MFC `CFile` pair, a whole-file index read and a linear scan of 8-byte little-endian `(id u32, offset u32)` records that stops at the first match. There is no count/header; `TEXT_USA.IDX` is 169 records. Each text runs from its offset to the next record's offset (last to DAT EOF), with a NUL appended only for `TEXT` mode; the loader does not search for a terminator. IDs are not sorted (1222 is followed by 128), confirming the scan. The reconstructed `TextBank` stores the exact span, including embedded NULs (ids 1102, 1314, 1511, 1685), and exposes `GetText(id)` returning a found flag plus `string_view`. Golden checks assert `indexSize` 1,352, `dataSize` 42,974, 169 entries, the exact full strings for ids 500/1000/1001/1002, the out-of-order id 128, and missing ids 4444/9999. Synthetic error tests cover missing index/data files, empty index, non-multiple-of-8 index, empty data, a data file truncated before a referenced offset, an offset at/past EOF, and equal/decreasing offsets. The ledger row for `0x004248BA` now records the confirmed index, lookup and end-of-text semantics.

**Dependencies:** Task 2, Task 3  
**Files likely touched:** `simcity2000/data/TextBank.h`, `simcity2000/data/TextBank.cpp`, `simcity2000/tests/test_text_bank.cpp`  
**Estimated scope:** Small (3 files)

---

#### Checkpoint 2: Resources & Data Layer (After Tasks 4â€“7)
- [ ] Generated `.rc` compiles and links cleanly; zero extracted assets in git
- [ ] `CityFile`, `Palette`, `SpriteBank`, and `TextBank` unit & golden tests all pass in Debug and Release
- [ ] Ledger `reports/win32_functions.tsv` updated with all attributed loader functions
- [ ] Review with human before proceeding to Phase 0.3

---

### Phase 0.3: Rendering, MFC Integration & M0 Exit Gate

#### Task 8: `render/Dib`, `render/TileBlitter`, and `render/MapRenderer`
**Doubt:** yes  
**Description:** Implement Win32 GDI rendering (no MFC dependency): top-down 8-bit `CreateDIBSection` (`Dib`) initialized with `PAL_MSTR.BMP` via `BITMAPINFO`, `TileBlitter` for clipped 8-bit sprite blitting with transparency, and `MapRenderer` drawing `CityModel` in back-to-front isometric painter's order (`ALTM` elevation, `XTER` terrain slopes/water, `XBLD` buildings) with viewport pan/scroll offset and zoom state matching `simdemo.exe`'s projection math.

**Acceptance criteria:**
- [x] `Dib` creates a top-down 8-bit `CreateDIBSection` and blits cleanly to any `HDC` via `BitBlt`.
- [x] `MapRenderer` projects 128Ã—128 tiles in isometric back-to-front order with elevation and supports pan offset and zoom level selection (`LARGE.DAT` / `SMALLMED.DAT`).
- [x] Headless render test in `simcity2000_tests` loads `DEMOCITY.SC2`, renders one frame to an offscreen `Dib`, and asserts non-empty, non-uniform pixel output (maps to M0 AC #3, #5).

**Verification:**
- [x] Write failing headless render test and projection unit tests first, then implement.
- [x] `ctest --test-dir build -C Debug -R MapRenderer --output-on-failure` passes.

**Dependencies:** Task 5, Task 6  
**Files likely touched:** `simcity2000/render/Dib.h`, `simcity2000/render/Dib.cpp`, `simcity2000/render/TileBlitter.h`, `simcity2000/render/TileBlitter.cpp`, `simcity2000/render/MapRenderer.h`, `simcity2000/render/MapRenderer.cpp`, `simcity2000/tests/test_map_renderer.cpp`  
**Estimated scope:** Medium (6â€“7 files; split `Dib`/`TileBlitter` from `MapRenderer` if projection logic grows complex)

**Task 8 progress (2026-12-10):** The first planned slice is implemented:
`render/Dib` owns a top-down indexed DIB and memory DC, converts the master
palette to RGBQUAD order, preserves the previous surface on failed recreation,
and flushes GDI before returning from `BlitTo`. `render/TileBlitter` clips decoded
sprites, preserves literal index-zero pixels through the opacity mask, and
supports horizontal mirroring. The new `Render` CTest suite verifies padded
strides, recreation, a GDI RGB/orientation round trip, every clipped edge,
mirroring, extreme coordinates, and malformed sprite buffers. It failed against
the initial stubs, then passed with all five suites in Debug and Release. An
independent adversarial review found no actionable defects; GDI allocation
failure injection and handle-count stress coverage remain unexercised.

**Task 8 complete (2026-12-10):** `MapRenderer` implements the original default
orientation's diagonal painter order, packed ground/water elevations, terrain
slopes, exposed boundary faces, zones, mirrored transport and building anchors,
three zoom levels, and viewport translation with overflow-safe coordinates.
The original startup loads `SPECIAL.DAT` as well as `SMALLMED.DAT`/`LARGE.DAT`;
the medium renderer needs SPECIAL's otherwise absent transport/building IDs.
The API accepts that supplemental bank, with the selected primary bank winning
duplicate IDs. Its `MapRenderer` CTest suite contains seven cases: projection,
terrain/zoom, buildings/order, transport footprint, boundary/pan, errors, and
demo-city rendering. All six initially present cases failed against the stubs
before implementation; the completed suite and all five existing suites pass
in Debug and Release. All app and test targets build in both configurations.

At 1024Ã—768 the demo test observes small/medium/large non-background pixel counts
276,344 / 551,146 / 769,205 and verifies >16 colors, all 16,384 visited tiles,
and exact pixel translation under pan. Local previews at
`work/demo_zoom_{0,1,2}.png` were visually inspected; assets/previews remain
git-ignored. This is an offscreen reconstruction check, not Task 10's
side-by-side sign-off against the running original. An independent same-model
adversarial review found no concrete implementation defects; its transport and
bank-coverage finding is addressed by focused fixtures. The next task is Task 9
(MFC document/view integration). Existing uncommitted Ghidra helpers and
`reports/decomp_failures.tsv` changes remain untouched.

---

#### Task 9: MFC document/view integration, input, menus, and error UI
**Doubt:** yes  
**Description:** Wire `CityFile`, `SpriteBank`, `Palette`, `TextBank`, and `MapRenderer` into `CSimcityDoc`, `CSimcityView`, `CMainFrame`, and `ui/` command handlers. Auto-load `data_files/DEMOCITY.SC2` on startup, paint the city map in `CSimcityView::OnPaint`, handle window resize, keyboard/mouse scrolling and zoom, route menu commands (`File -> Exit` exits cleanly), and display `AfxMessageBox` with clear file/chunk error details followed by clean exit on any load failure.

**Note (from Task 4):** MFC's `CFrameWnd::LoadFrame(IDR_MAINFRAME)` expects the menu, accelerator, icon, and string resources all to use the same ID. `IDR_MAINFRAME` is 3 here, but the demo's only accelerator table is `IDR_ACCELERATOR` (2). Task 9 must load the accelerator table explicitly (for example `LoadAccelTable(MAKEINTRESOURCE(IDR_ACCELERATOR))`) or register an alias, rather than relying on `LoadFrame`'s implicit lookup.

**Acceptance criteria:**
- [x] Launching `simcity2000.exe` opens the MFC frame with original menus, loads `DEMOCITY.SC2`, and displays the isometric demo city map (maps to M0 AC #2, #3).
- [x] Scrolling/panning, zoom toggle, window resize/repaint, and `File -> Exit` all work without crash or leak (maps to M0 AC #4).
- [x] Missing or corrupt data files display a clear `AfxMessageBox` naming the file (or chunk ID + offset) and exit cleanly with non-zero status; unsupported custom resources are preserved and logged without failing startup.
- [x] Remove the temporary `CMainFrame::OnCreateClient` override from Task 3; with Task 4's menu resources the default `CMDIFrameWnd` path runs and Window-menu integration is verified (`m_hMenuWindow`, MDI child list, menu enable/update).

**Verification:**
- [x] Build succeeds in Debug and Release.
- [x] Manual check: launch `simcity2000.exe`, verify map renders, pan/zoom works, open menus, select `File -> Exit`.
- [x] Manual error-path check: temporarily rename `DEMOCITY.SC2` in `build/bin/Debug/data_files/` and confirm message box + clean exit.
- [x] Default `CMDIFrameWnd::OnCreateClient` path is active (the Task 3 override is gone) and the Window menu lists and activates MDI children.

**Dependencies:** Task 4, Task 7, Task 8  
**Files likely touched:** `simcity2000/app/SimcityApp.cpp`, `simcity2000/app/MainFrame.cpp`, `simcity2000/app/SimcityDoc.h`, `simcity2000/app/SimcityDoc.cpp`, `simcity2000/app/SimcityView.h`, `simcity2000/app/SimcityView.cpp`, `simcity2000/ui/CommandHandlers.cpp`  
**Estimated scope:** Medium (5â€“7 files)

---

**Task 9 complete (2026-12-10):** The app loads immutable palette/sprite/text
banks from its executable-relative `data_files` directory. Two original MDI
templates (3 and 77) create `CSimcityDoc` / `CMyMDIChildWnd` / `CSimcityView`;
the city document loads `DEMOCITY.SC2`, while each view owns its DIB/cache and
navigation. `CView::OnDraw` uses the normal MFC paint lifecycle. The temporary
`OnCreateClient` override is gone. `LoadFrame` establishes the default menu,
`GetWindowMenuPopup` identifies Windows by original Map command 32783, and the
main frame explicitly loads accelerator 2. Ctrl+M creates another view of the
same city; Windows lists and activates both views, and Map is disabled after
the last view closes. Unimplemented M1/M2 commands remain disabled.

Controls: arrows pan (Shift accelerates), middle-button dragging pans, mouse
wheel or +/- zoom about the pointer/viewport center, and Home recenters. These
M0 navigation bindings are reconstruction choices; exact original input timing
and parity remain M4 work. `MapNavigation` failed against the initial stubs and
then passed center/pan/resize/anchor/zoom-limit/overflow tests. All seven suites
and complete builds pass in Debug and Release.

Desktop verification using the Computer Use plugin confirmed both builds show
the city, keyboard and mouse-wheel zoom, Shift+Right pan, resize from 3826 to
1201 pixels wide with repaint, MDI child creation/list/activation, the disabled
empty-workspace Map command, and the Load City file picker/filter. Debug File
Exit and Release Ctrl+X both returned 0. Missing city, invalid MISC RLE, and
missing palette each showed the named file (MISC also chunk/offset 0x34) and
returned 1 after dismissal. The initial invisible-owner startup error was
reproduced and fixed by showing the frame before opening the city. All altered
runtime copies were restored and their hashes matched the originals. Custom
resource type 240/id 190 remains embedded and is logged with OutputDebugString.
Independent same-model review found no actionable defect. No GDI handle-count
stress measurement or physical middle-button drag was performed; ownership
remains with the tested RAII DIB and capture is released on button-up/loss.

**Resume at Task 10.** The launch-smoke CTest and side-by-side parity sign-off
are not claimed by Task 9.

#### Task 10: M0 launch smoke test, side-by-side check, and spec reconciliation
**Doubt:** no  
**Description:** Add a launch smoke test for `simcity2000.exe` (e.g., `--smoke-test` flag that runs MFC `InitInstance`, loads `DEMOCITY.SC2`, renders one frame, and exits with code 0) registered in CTest. Perform a manual side-by-side visual check against `simdemo.exe` for the M0 map screen, verify `git status` contains no copyrighted game data or extracted resources, and reconcile `docs/superpowers/specs/2026-12-09-win32-mfc-reconstruction-design.md` and `docs/findings.md` with what was built.

**Acceptance criteria:**
- [x] Full `ctest --test-dir build -C Release --output-on-failure` passes (unit, golden, headless render, and launch smoke test) (maps to M0 AC #5).
- [x] Side-by-side check against `simdemo.exe` confirms map geometry, palette, and menu layout match M0 expectations.
- [x] All 6 M0 acceptance criteria in the spec are verified and checked off; no copyrighted assets are tracked by git (maps to M0 AC #1â€“#6).
- [x] Spec and `docs/findings.md` reconciled with any discovered Win32/MFC nuances.

**Verification:**
- [x] `cmake --build build --config Release` and `ctest --test-dir build -C Release --output-on-failure` pass.
- [x] `git status` and `git diff --stat` confirm clean repo hygiene.

**Dependencies:** Task 9  
**Files likely touched:** `simcity2000/app/SimcityApp.cpp`, `simcity2000/CMakeLists.txt`, `docs/findings.md`, `docs/superpowers/specs/2026-12-09-win32-mfc-reconstruction-design.md`  
**Estimated scope:** Small (3â€“4 files)

---

#### Checkpoint 3: M0 Foundation Exit Gate (After Tasks 8â€“10)
- [x] `simcity2000.exe` builds cleanly on Win32 x86 with static MFC and MBCS
- [x] Launches, loads `DEMOCITY.SC2`, renders isometric city map, menus work, `File -> Exit` exits cleanly
- [x] All unit, golden, headless render, and launch smoke tests pass
- [x] Zero copyrighted data or extracted resources committed
- [x] Human review & sign-off before drafting the detailed M1 implementation plan (2026-12-10: user confirmed "review passes, looks good").

**Task 10 complete (2026-12-10):** `LaunchSmoke` runs `--smoke-test` from a
different working directory, requiring exit 0 and an explicit startup/render
success marker. It checks the actual MFC-loaded city document, view/child-frame
types, original menus and a nonuniform 640Ã—480 DIB. Missing/corrupt-city launch
cases use disposable runtime copies and require diagnostic exit 1 without
dialogs. Each child is limited to ten seconds; CTest allows 25 seconds. The
positive test initially timed out against the old executable. Review found an
additional MFC-originated dialog path; centralized `DoMessageBox` suppression
was verified REDâ†’GREEN through the missing-city test. Both full builds and all
ten tests pass. Neither configuration imports MFC/CRT DLLs.

The running original was temporarily configured under its own HKCU game
profile, loaded DEMOCITY and paused for comparison. Terrain slopes/elevation,
shorelines, river/bridges, trees, buildings and seven top-level menus agree at
M0 scope. The comparison found the black-versus-brown outside-map background:
`0x004243E4` initializes PALETTERGB(55,23,0), PAL_MSTR entry 130. A failing
navigation assertion preceded the correction; the updated interactive Release
frame was rechecked. The original profile was restored exactly against its
registry export, and its EXE hash still matches provenance. This is visual M0
comparison, not pixel-registration or M4 certification. Tool/status panels,
labels and animation remain outside M0. Existing uncommitted decompiler helpers
and failure-ledger edits remain untouched; no original assets/profile exports
are tracked.

**M0 accepted (2026-12-10).** The user reviewed the runnable milestone and
confirmed "review passes, looks good". The entry gate for detailed M1 planning
is satisfied.

---

## Roadmap: Milestones M1â€“M4

Each milestone below begins only after the previous milestone's exit gate is signed off, and gets its own detailed task-by-task implementation plan following the same binary-as-spec Ghidra workflow.

### M1: Simulation
- The user accepted the [M1 simulation build](../../../reports/m1/acceptance.md) on 2026-12-12. The [M1 plan](2026-12-10-m1-simulation.md) is closed with its documented compatibility limits.
- **Goal:** Monthly simulation tick, zoning, building growth, power/water distribution, land value, crime, and pollution.
- **Entry gate:** M0 Exit Gate passed; `sim/CityModel` holds the M0 tile/metadata arrays and will be extended with all M1 simulation arrays from `.sc2`.
- **Ghidra attribution targets:** Simulation tick dispatcher, power/water grid propagation, RCI demand and zone growth, land-value/crime/pollution/traffic map passes, budget/treasury update, PRNG (`reports/win32_functions.tsv`).
- **Planned workstreams:**
  1. **Simulation clock & tick loop:** Monthly/yearly calendar progression, pause/speed states, deterministic PRNG matching `simdemo.exe`.
  2. **Utility networks:** Power plant capacity + BFS/flood propagation (`XBIT` powered flags) and water pump/pipe propagation.
  3. **City statistics maps:** Traffic (`XTRF`), pollution (`XPLT`), land value (`XVAL`), crime (`XCRM`), police/fire coverage (`XPLC`/`XFIR`), population density (`XPOP`).
  4. **Zone & building evolution:** RCI demand model, `XZON`/`XBLD` growth/abandonment/rubble transitions.
  5. **Headless simulation tests:** Multi-year deterministic tick tests on `DEMOCITY.SC2` verifying plausible population, treasury, power, and map-stat evolution without crashes or NaNs.
- **Exit condition:** Demo city evolves over simulated months/years with plausible values verified by automated tick tests and live rendering.

### M2: Tools and UI
- **Verification complete.** See the [dialog follow-up](../../../reports/m2/interactive-dialogs.md) for subsequent work and remaining differences. See the [acceptance report](../../../reports/m2/acceptance.md), [M2 task plan](2026-12-12-m2-tools-ui.md) and [command inventory](../../../reports/m2/commands.md).
- **Goal:** Full interactive demo UIâ€”tool palette, status bar, dialogs (budget, disasters, newspaper, query/graphs), map controls (rotation, underground, overlays), and scenario behavior.
- **Entry gate:** M1 Exit Gate passed.
- **Ghidra attribution targets:** Tool palette window & hit-testing, tile editing (bulldoze, zone, road/rail/power/water placement, cost checks), dialog classes (`CDialog` subclasses and `DoDataExchange`/message maps), newspaper generator, underground/overlay renderers, scenario/demo triggers.
- **Planned workstreams:**
  1. **Viewport controls & rendering modes:** 90Â° map rotation, underground view (`XUND`), data overlays (power, water, crime, pollution, land value), animated palette cycling.
  2. **Tool palette & tile editing:** Floating/docked tool palette, cursor changes, drag-to-build / bulldoze with treasury validation and dirty-rect redraw.
  3. **Status bar & info dialogs:** Date/cash/population/demand bar, Query tool, Budget dialog, Graphs/Neighbors/City Map windows.
  4. **Disasters & Newspaper:** Fire/flood/riot/monster triggers, disaster state updates, newspaper dialog reading `TEXT_USA` / article templates.
  5. **Scenario & demo behavior:** Demo welcome/end dialogs (`TEXT` 4444/4446), disabled save paths matching the original demo.
- **Exit condition:** All demo menus, tools, and dialogs are reachable and functional without crashes.

### M3: Audio
- **Complete.** [MIDI playback](../../../reports/m3/music.md) uses WinMM with an optional DBOPL fallback. [WAV effects](../../../reports/m3/sound-effects.md) use the six supplied files. Music follows the demo's event requests. The user confirmed audible music and effects and signed off on M3.
- **Goal:** `WINMM` MIDI music and WAV sound effects playback matching the demo's audio triggers.
- **Entry gate:** M2 Exit Gate passed.
- **Ghidra attribution targets:** `WINMM` (`mciSendString`/`mciSendCommand`/`waveOut*`/`PlaySound`/`midiOut*`) call sites in `simdemo.exe`, sound effect ID table, music playlist/toggle state.
- **Planned workstreams:**
  1. **Audio subsystem (`audio/`):** Thin `WINMM` wrapper for WAV effects and MIDI music playback, cleanly degradable when no audio device is present (headless/CI safe).
  2. **Game event wiring:** Connect tool actions, disasters, advisor alerts, and menu music/SFX toggles to the original WAV/MID assets in `data_files/`.
  3. **Tests:** Unit tests for asset lookup and state machine (mute/unmute, missing device fallback) + manual audio verification.
- **Exit condition:** Demo MIDI music and WAV sound effects play reliably on Windows and respect mute/menu toggles.

### M4: Parity Polish
- **In progress.** [First visual pass](../../../reports/m4/visual-parity.md) covers disaster sprites, City Map layout, toolbox demand and newspaper dialogs.
- **Goal:** Demo time/feature limits, frame/tick timing fidelity, input edge cases, and side-by-side parity verification against `simdemo.exe`.
- **Entry gate:** M3 Exit Gate passed.
- **Ghidra attribution targets:** Demo timer/expiration checks, disabled menu/command guards, scroll/zoom/hit-test edge cases, remaining high-impact unattributed functions in `reports/win32_functions.tsv`.
- **Planned workstreams:**
  1. **Demo limits & guardrails:** Verify exact demo restrictions (save disabled, time/year cap, exit nag screen).
  2. **Timing & input fidelity:** Match simulation tick cadence, scroll acceleration, keyboard shortcuts/accelerators, and focus/activation palette handling.
  3. **Side-by-side parity sweep:** Structured checklist comparing `simcity2000.exe` against `simdemo.exe` across startup, map rendering, editing, simulation evolution, dialogs, audio, and shutdown.
- **Exit condition:** Behavior matches the original `simdemo.exe` in side-by-side checks with no critical divergences.

---

## Risks and Mitigations

| Risk | Impact | Mitigation |
|------|--------|------------|
| MFC 3.x (VC++ 2.x) lacks C++ RTTI, making class recovery harder in Ghidra | High | Write a dedicated `SurveyWin32Mfc.java` script in Task 2 to scan `CRuntimeClass` and `AFX_MSGMAP` structures directly; keep unattributed functions out of M0. |
| Extracted `.rsrc` uses legacy Win95 dialog/control syntax rejected by modern `rc.exe` | Medium | De-risk early in Task 4; normalize only incompatible legacy syntax in `tools/extract_win32_rsrc.py` while preserving all IDs and raw type-240 payloads. |
| Static MFC x86 component missing from local Visual Studio install | High | Verify in Task 3 immediately before writing loaders or UI code. |
| Win95 `LARGE.DAT`/`SMALLMED.DAT`/`SPECIAL.DAT` format differs from DOS `.HED`/`.DAT` | High | Verify directly against `simdemo.exe` disassembly in Task 2/Task 6 and lock down with golden tests before building `MapRenderer`. |
| Accidental commit of copyrighted assets or extracted `.rsrc` art | High | Enforce `.gitignore` in Task 1, generate all resources into `build/generated_rsrc/`, and check `git status` at every checkpoint. |
| Accepted trade-off: M1â€“M4 are roadmap-level until M0 exits | Low | Keeps M0 focused and avoids speculative task breakdown before `simdemo.exe` disassembly reveals exact M1â€“M4 class boundaries. |
