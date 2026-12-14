# Findings

Every entry is an **observation** (read directly from a file or a tool run), an
**inference** (reasoned from observations), or an **unknown**. Each cites the
report or address it came from.

## Observations

- Ghidra 12.1.2 patched with language `68000:BE:32:MacTrap` (upstream PR #7126,
  MacTrap rule only). Backups: `68000.sinc.bak`, `68000.ldefs.bak` beside the
  originals; the durable diff is `patches/mactrap.patch` with notes in
  `patches/README.md`.
- The trap rule is semantic, not `unimpl`: `atrapm` executes
  `D0 = macTrapWord(word, D0, D1, D2, A0, A1)`, so the decompiler keeps the call
  site, its arguments and all code after the trap. An earlier `unimpl` rule made the
  decompiler emit `halt_unimplemented()` and truncate control flow at every trap; it
  was replaced. Evidence: `reports/ghidra_mactrap_smoke.txt` (both compiler specs).
- Only D0 is defined by the trap rule. D1, D2, A0 and A1 keep their pre-trap values
  in decompiled code, so treat those values as approximations after a trap: the
  Toolbox may have destroyed them. The `macTrapWord` arguments preserve the values
  as they stood before the call.
- `macTrapWord` is a synthetic userop with no memory effects, so the decompiler may
  fold a load across a trap: a global read before a trap and a re-read after it can
  collapse to one value even though the real trap may have written it (Toolbox
  globals, low-memory globals, trap dispatch). Dataflow around traps is approximate
  for memory as well as for D1/D2/A0/A1.
- Non-returning traps (`_ExitToShell` 0xA9F4, `_Debugger` 0xA9FF, `_SysError` 0xA9C9)
  are modelled as returning, so code after them is shown as reachable. Treat
  anything after those three as unreachable in reality.
- Name transliteration. The archive stores the application as
  `SimCity2000™ Interactive Demo` (U+2122, UTF-8 bytes `e2 84 a2`). `lsar` 1.8.1
  renders it as `SimCity2000T Interactive Demo` in `-l`, `-j` and `-L` output;
  `unar` writes the real U+2122 to disk. The CR in `Icon^M` is written as
  `Icon_.rsrc`. The console code page on this machine is 437, so printing the name
  to the console mangles it: read it from `reports/resources.json` (UTF-8), from
  `reports/mac_extracted_manifest.tsv`, or select it by file glob or Finder type
  `APPL`. Never copy it from the console or from `reports/mac_archive_listing*.txt`.
- Application shape. Finder type/creator `APPL`/`SCDD`. The archive entry is
  resource-fork only (flags `-R---`): `unar` writes no data-fork file for it at
  all, not even a zero-length one. The resource fork is 2,455,071 bytes; the
  AppleDouble v2 side-car is 2,455,153 bytes (82-byte AppleDouble header plus the
  fork). Evidence: `reports/mac_archive_listing.txt`,
  `reports/mac_archive_listing_verbose.txt`, `reports/mac_extracted_manifest.tsv`.
- Code resources seen. Parsing the application's AppleDouble side-car with the
  same algorithm as `tools/resfork.py` yields 14 `CODE` resources with IDs 0-9 and
  12-15 (IDs 10 and 11 are absent; this is not a contiguous 0-13 range) and no
  `cfrg` resource. Task 4's `reports/resources.json` inventory is the authoritative
  record. Evidence: direct parse of `SimCity2000™ Interactive Demo.rsrc`
  (2,455,071-byte resource fork) on 2026-12-08.
- `CODE 0` header and jump table. The 16-byte header is four big-endian longs:
  above-A5 size `0x820`, below-A5 size `0x706e`, jump-table length `0x800`,
  jump-table A5 offset `0x20`. The table body starts at resource offset 16, so
  entry *i* lives at resource offset `16 + 8*i` and maps to A5+`0x20 + 8*i`: the
  header is not part of the A5 area, and the fourth long is an A5 offset rather
  than a resource offset. The table holds 256 entries, all shaped
  `(routine_off, $3F3C, segment, $A9F0)`. Evidence: `work/rsrc/app/CODE_0.bin`
  (2,064 bytes, header `00 00 08 20 00 00 70 6e 00 00 08 00 00 00 00 20`),
  `reports/segments.json`, `reports/segments.tsv`.
- Loaded jump-table slots are 8 bytes: `[segment:2][4E F9:2][target:4]`. Callers
  that jump through the table (`JSR $42(A5)`) land on the `4E F9` at slot+2,
  while code that only wants the target address (`MOVEA.L $6C(A5),A0`) reads the
  long at slot+4. The image writes exactly that form: entry 4 at slot `0x10040`
  is `00 01 4E F9 00 11 02 D8`, `0x10042` is `4E F9`, and entry 9's target
  `0x110496` is the long at `0x1006C`. All 256 slots conform. Evidence:
  `reports/segments.json` (`slot_addr`, `jmp_addr`, `loaded`),
  `reports/segments.tsv`, byte checks on `work/ghidra/sc2k_68k.bin`.
- `CurrentA5`. The app loads A5 from the low-memory global `CurrentA5` at
  `0x904`, so the image stores `0x00010000` there. Globals below A5
  (`0x8F92..0xFFFF`) remain zero BSS placeholders (the app's initialised copy is
  not in CODE 0), and the jump table starts at `A5+0x20` and runs `0x800` bytes.
  Evidence: `reports/segments.json` (`current_a5_addr`), bytes at `0x904` in
  `work/ghidra/sc2k_68k.bin`.
- Routine offset bias is +4. A jump-table `routine_off` is relative to the
  segment's code start, 4 bytes past the resource base (the segment header), not
  to the resource base itself. Evidence: CODE 1 entry 0 has `routine_off 0x0c`;
  at resource offset `0x0c` the bytes are `00 00 01 5a` (not an instruction
  boundary), while at `0x0c + 4 = 0x10` they are `42 78 0a 4a` (`CLR.W $0A4A`),
  a real routine start; entry 1 lands at `0x294`, immediately after the `4E 75`
  RTS at `0x292`. Census over all 256 entries: 235 `4E56` LINK plus 1 `48E7`
  MOVEM prologue starts (236/256, 92%); bias 0 yields 1 `60xx` BRA and 255
  non-prologues. The plan's `entries[:12]` sample contains two LINK starts; the
  first thirteen entries (0-12) contain three, and the corrected count below
  covers all 256. The 20 non-prologue targets are enumerated below; they are
  leaf or hand-written routines, not random data. An independent cross-check
  finds 23/256 targets immediately preceded by an `4E 75` RTS; that is a general
  sanity signal over every entry, not a spot-check of one target. Evidence:
  `reports/segments.json` targets read from `work/ghidra/sc2k_68k.bin`.

The 20 targets that do not begin with `4E56` or `48E7`:

| entry | CODE | routine_off | target | first bytes |
| ---: | ---: | ---: | ---: | --- |
| 0 | 1 | 0x000c | 0x110010 | `42 78 0a 4a` |
| 1 | 1 | 0x0290 | 0x110294 | `20 5f 32 18` |
| 2 | 1 | 0x02a4 | 0x1102a8 | `20 5f 32 18` |
| 3 | 1 | 0x02b8 | 0x1102bc | `20 5f 32 18` |
| 4 | 1 | 0x02d4 | 0x1102d8 | `20 2f 00 04` |
| 5 | 1 | 0x030a | 0x11030e | `20 2f 00 04` |
| 6 | 1 | 0x032a | 0x11032e | `20 2f 00 04` |
| 7 | 1 | 0x034c | 0x110350 | `20 2f 00 04` |
| 8 | 1 | 0x036c | 0x110370 | `20 2f 00 04` |
| 9 | 1 | 0x0492 | 0x110496 | `22 6d 00 68` |
| 26 | 9 | 0x0000 | 0x190004 | `4a 78 02 8e` |
| 27 | 9 | 0x0378 | 0x19037c | `22 5f 20 5f` |
| 28 | 9 | 0x0386 | 0x19038a | `22 5f 20 5f` |
| 29 | 9 | 0x0394 | 0x190398 | `22 5f 20 5f` |
| 32 | 9 | 0x03f8 | 0x1903fc | `51 c1 60 02` |
| 33 | 9 | 0x03fc | 0x190400 | `50 c1 4e 56` |
| 36 | 9 | 0x04c4 | 0x1904c8 | `20 6f 00 04` |
| 37 | 9 | 0x04f0 | 0x1904f4 | `20 6f 00 04` |
| 222 | 13 | 0x680e | 0x1d6812 | `70 00 30 39` |
| 223 | 13 | 0x68d6 | 0x1d68da | `70 00 30 39` |

- Flat image. 13 CODE segments (IDs 1-9 and 12-15, not the contiguous 0-13
  range) are placed at `0x100000 + id * 0x10000`; the image is `0x1f1c88` bytes.
  After CREL relocation its SHA-256 is
  `A896EDE54659D87565B113E4D1DAA933473619990E7984F1062B0D10AF904DF5`;
  `reports/segments.json` records `crel_entries` (10,143 words, per segment),
  `crel_relocated` (9,905 A5), `crel_a4_entries` (238), `drel_present` and
  `drel_entries` (597). Relocation changes operands only: the 963 ASCII runs and
  6 token hits are unchanged. It holds 963 ASCII runs of 6 or more characters
  (`reports/strings.json`, with `length` per entry) and 6 four-character token
  hits (`reports/tokens.json`). All 256 loaded slots hold
  `[segment][4E F9][target]` and every target resolves to an existing segment.
  Evidence: builder summary and `reports/segments.json`.
- Strings versus tokens. Four-character chunk IDs are below `MIN_STRING = 6`, so
  `reports/strings.json` cannot see them. `reports/tokens.json` records every
  occurrence of `FORM SCDH CNAM XTER ALTM PICT TMPL SCEN` with address, segment,
  offset and the up-to-4 bytes before the token, which separates a string
  pointer from an instruction immediate. Only 6 hits exist, all in CODE 4 and
  all immediates; `CNAM`, `PICT`, `TMPL` and `SCEN` do not occur in the CODE
  segments at all:

| token | address | context | reading |
| --- | ---: | --- | --- |
| `ALTM` | 0x143058 | `f1 48 2f 3c` | `MOVE.L #ALTM,-(SP)` |
| `XTER` | 0x14307c | `f7 48 2f 3c` | `MOVE.L #XTER,-(SP)` |
| `FORM` | 0x1435aa | `ff fc 2d 7c` | `MOVE.L #FORM,-(SP)` |
| `SCDH` | 0x143602 | `ff fc 2d 7c` | `MOVE.L #SCDH,-(SP)` |
| `FORM` | 0x1436b2 | `00 88 0c ae` | `CMPI.L #FORM,(A6)` |
| `SCDH` | 0x14371c | `60 1c 0c ae` | `CMPI.L #SCDH,(A6)` |

The `FORM` at `0x1435aa` is the instruction immediate `2D 7C` + `FORM`, not a
string. Evidence: `reports/tokens.json`, `work/ghidra/sc2k_68k.bin`.

- Trap census cross-check. The Capstone wrapper (`tools/trap_census.py`,
  reusing the vendored macrecomp scanner) independently finds 256 A5
  jump-table entries, matching Task 6 exactly, and reproduces its per-segment
  entry distribution. It reports 223 distinct trap words over 2,845 sites
  (7.8% unique), below the scanner's 10-20% typical range and far below its
  40% "looks like data" gate. That gate has a 50-site floor, so it cannot
  certify individual segments: CODE 1 is 48.6% unique (18/37) and CODE 13 is
  40.0% (18/45), yet neither triggers it. The stronger positive evidence is
  the named-trap surface: 222 of 223 words carry a Toolbox name (2,843 of
  2,845 sites). Evidence: `reports/trap_census_capstone.json`,
  `reports/trap_census_capstone.txt`.
- CODE 8 is SANE/QuickDraw helper code, not embedded data. Its two trap words
  are exactly what a float-heavy segment produces. All 170 `0xA9EB` sites are
  the SANE call sequence `3F 3C <opword> A9 EB` (`move.w #opword,-(sp);
  _FP68K`), with 24 distinct opwords, all below `0x4000`; all 57 `0xA861`
  sites are `42 67 A8 61` (`clr.w -(a7); _Random`). Every floating-point
  operation funnels through `_FP68K`, and the segment's QuickDraw work adds
  `_Random`, so two distinct words is the expected profile; Task 8 must not
  distrust CODE 8 on that basis. The one unnamed word, `0xAA7E (null name)`
  (2 sites), is not a trap at all: both counted sites are the displacement
  word of `3F FD AA 7E` (`move.w (d16,PC),-(sp)`) in CODE 7, an operand the
  scanner failed to consume. Evidence: `reports/trap_census_capstone.json`,
  `reports/trap_census_capstone.txt`, byte scans of
  `work/rsrc/app/CODE_8.bin` and `work/rsrc/app/CODE_7.bin`.

- Task 8 import and decompilation. The CREL-relocated image was imported at base
  0 with `68000:BE:32:MacTrap` / `-cspec default` and the three post-scripts ran
  in one headless pass (124 s wall clock). The script log lines were:
  `Seed68k: A5=10000 over 110000..1f1c87, functions before: 485, created: 404, removed: 0, final: 889, seeded call targets: 12, unseeded: 0, entries without a loaded segment: 0`;
  `LabelTraps: 221 distinct traps, 2760 call sites`;
  `ExportDecomp: 873 functions exported, 16 failed`. The 485 is the function
  count at script start, after the first automatic analysis; a raw import has
  none. Of the 889 functions, 873 exported and 16 the decompiler refused; there
  are no external functions. 619 exports are code at or above 0x110000 and 254
  are loaded jump-table thunks; 14 of the failures are code and 2 are the stubs
  at `0x100a2`/`0x1029a`, so the totals are 633 code functions (619 exported +
  14 failed) and 256 stubs (254 exported + 2 failed). All 16 failures are listed
  in `reports/decomp_failures.tsv` (address, name, size, reason); every reason is
  `Low-level Error: Cannot properly adjust input varnodes`. The failure count is
  unchanged from the pre-CREL run (16 = 14 code + 2 stubs): none of the 14 code
  failures disappeared, and the three hidden routines below were absent rather
  than failing. 285 of the 873 exported C files contain at least one named trap
  pre-comment and 429 contain a `macTrapWord(` call (some thunk exports
  reproduce the target body); 2631 trap comments survive decompilation out of
  2760 census sites. Examples: `work/decomp/sc2k_68k.bin/00120642.c` (2682 B)
  carries `/* QDExtensions */`, `/* SetPort */` and `/* MoveControl */`;
  `00120302.c` (4527 B) carries `/* GetNextEvent */`; `0011042a.c` (1858 B)
  carries `/* NewPtr */` followed by `/* GetTrapAddress */`. The decompiled C
  exists only under `work/decomp/` (git-ignored) and is not committed. Evidence:
  `work/ghidra/task8_crel2.log`, `work/decomp/sc2k_68k.bin/index.tsv`,
  `reports/decomp_failures.tsv`.
- Four call-target functions hidden under string data were seeded without loss.
  Analysis had created 16-byte string items at `0x123D84`, `0x123E08`,
  `0x123E8C` and `0x123EDC`, each an `UNLK;RTS` epilogue (the previous
  function's) + an 8-byte literal (`PlaceFlo`, `PlaceRio`, `PlaceClo`,
  `KillFire`) + the next function's `LINK`. The targets are `0x123D90`,
  `0x123E14`, `0x123E98` and `0x123EE8`. `Seed68k` now requires a plausible
  entry (`4E56`, `48E7`, `2F0E`, `2F0F`, `4E71`, `4E75`), clears the whole item,
  disassembles the epilogue, recreates the 8-byte literal, and removes/recreates
  the previous function so its body reaches the `RTS`. The two previously
  truncated functions now end with `RTS`: `FUN_00123CE4` body
  `0x123CE4..0x123D87` and `FUN_00123E98` body `0x123E98..0x123EDF`. All four
  literals are 8-byte string data. 12/12 call targets have genuine prologues;
  seeded 12, unseeded 0. Of the twelve extra call-target functions, only these
  four were under string data; the other eight already had instructions
  (`0x121936`, `0x122222`, `0x1224AE`, `0x122778`, `0x1230C8`, `0x123CE4`,
  `0x123F42`, `0x124436`). Evidence: `task8_seedguard.log`, probe of the saved
  program, `index.tsv`.
- Decompiler failure diagnosis (Task 16 handoff). All 16 rows in
  `reports/decomp_failures.tsv` report `Low-level Error: Cannot properly adjust
  input varnodes`, which is function input-varnode reconciliation (stack or
  prototype), not the MacTrap pcodeop. Five of the 14 code failures contain no
  `atrapm` at all (`0x143438`, `0x192146`, `0x192CAE`, `0x192E36`, `0x192ECA`),
  so the pcodeop cannot be the cause; the 22-byte probe fails from odd stack
  pops. Read those functions from the listing; their C is not exported.
- Task 16 handoff warning. Any remaining small value `<=0x3108` in a CODE
  segment is an A4 string-pool offset, not an image address. The 238 A4 CREL
  entries and 597 DREL words are deliberately unapplied because the flat image
  has no A4 pool or `DATA_0`; the DREL offsets (up to `0xE4AB`) exceed
  `DATA_0`'s size (`0x385C`), so they cannot be applied blindly.
- CREL is the authoritative relocation. The resource fork ships `CREL_2..8` and
  `CREL_12..15` (10,143 entries) plus `DREL_0` (597 entries). The review's
  4-byte-offset description does not hold: each entry is a **16-bit word**; bit
  0 selects the base (0 = A5 world, 1 = A4 string pool), and `word & 0xFFFE` is
  the even offset of the 32-bit slot. This matches the OpenUA CREL/DREL
  documentation and the byte evidence. Validation across all 11 resources: every
  offset+4 fits its CODE segment; 9,905 words are A5 (8,279 values `>=0xFF000000`
  and 1,626 low values) and 238 are A4 (all low offsets `<=0x3108`). Of the
  1,626 low A5 values, 1,618 are the jump-table call operands the old Capstone
  heuristic found and 8 are CODE 5 slot pointers (`move.l #<slot>,-(sp)`); CREL
  relocates all 9,905. The 238 A4 entries are counted but not applied because the
  flat image has no A4 string pool; they are string-pool offsets, not
  `DAT_ffff` values. `DREL_0`'s 597 words are all A4 and are not applied because
  the `DATA_0`/`ZERO_0` A5 image is not part of the flat image (the application
  is resource-fork-only, with no data fork); `drel_present` is true and
  `drel_entries` is 597. Evidence: `reports/segments.json`,
  `work/rsrc/app/CREL_*.bin`, builder validation.
- Effect on pseudocode. Before CREL the exported C had 8,664 `DAT_ffff`
  occurrences in 514 files (the review's 7,301 is the same population under a
  narrower count); after CREL it has **0 in 0 files**. Examples:
  `FUN_001f0290` changed from `DAT_ffffce56`/`DAT_ffffd449` to
  `DAT_0000ce56`/`DAT_0000d449`, and `00120642.c` changed from
  `_DAT_fffffd66`/`_DAT_fffff0b8` to `DAT_0000fd66`/`DAT_0000f0b8`. Calls still
  link through the CREL-relocated stubs (`thunk_FUN_00192816` in
  `001f0290.c`). The census is unchanged. Evidence:
  `work/decomp/sc2k_68k.bin/001f0290.c`, `00120642.c`.
- Ghidra trap census (word-keyed) versus Capstone. Ghidra finds 221 distinct
  words over 2760 sites; Capstone finds 223 over 2845. The word-keyed delta is
  therefore -2 words and -85 sites, and every non-zero per-word delta is
  negative: no trap word appears only in Ghidra, while two appear only in
  Capstone, `0xA88F` (1 site) and `0xAA7E` (2 sites, the known
  `3F FD AA 7E` operand false positives). The largest per-word deficit is
  `0xA861 Random` at 47 sites (289 Capstone, 242 Ghidra); all other words differ
  by 6 or fewer. The deficit is concentrated in CODE 2 (-48 sites); CODE 1, 8,
  14 and 15 match exactly, and the remaining segments are 1-13 sites short
  (CODE 3 -9, CODE 4 -13, CODE 5 -2, CODE 6 -1, CODE 7 -2, CODE 9 -5,
  CODE 12 -2, CODE 13 -3). Interpretation: Capstone's scanner walks every byte
  linearly, so it counts `A8 61` byte pairs that Ghidra never decodes because
  analysis leaves that range undefined or as data; Ghidra counts only real
  `atrapm` instructions in the listing. CODE 8 matching exactly (227/227) shows
  the SANE-heavy segment is fully decoded, and the absent `0xAA7E` confirms the
  scanner's operand-swallowing limit documented above. The word key avoids the
  duplicate-name trap: `0xA060` and `0xA660` both print `FSDispatch` but are
  counted separately. The totals are unchanged by the CREL relocation, which
  changes operands only, and by the cleanup, which removed 0. Evidence:
  `reports/trap_census.tsv`, `reports/trap_census_capstone.json`, per-segment
  counts from the saved program.
- Flagged OS trap names. The old lookup canonicalised first, which mapped e.g.
  `0xA11E` (NewPtr) to the absent `0xA01E` and printed a `trap_XXXX` fallback.
  The lookup now tries the raw word, then the canonical word, then `word|0x0800`;
  the table keys these OS traps by the flagged word. All 221 words now carry a
  table name (zero fallbacks). Twelve words changed, 85 sites in total, and all
  now agree with Capstone: `0xA11A` GetZone (2), `0xA11E` NewPtr (49), `0xA122`
  NewHandle (4), `0xA146` GetTrapAddress (3), `0xA198` HWPriv (2), `0xA1AD`
  Gestalt (1), `0xA31E` NewPtrClear (8), `0xA346` GetOSTrapAddress (4), `0xA51E`
  NewPtrSys (1), `0xA746` GetToolTrapAddress (6), plus two that were previously
  named but wrong: `0xA207` GetVolInfo → HGetVInfo (1) and `0xA260` FSDispatch →
  HFSDispatch (4). The ten fallback words account for 80 sites; the other five
  sites are the two corrected names. The census stays word-keyed, so counts and
  the Capstone comparison are unaffected. Evidence: `tools/vendor/traps.json`
  raw keys, `reports/trap_census.tsv`, `reports/trap_census_capstone.json`.
- Epilogue name slots (CODE 4). A function often ends with `UNLK;RTS` immediately
  followed by an ASCII name slot and then the next function's `LINK`; the slot
  names the function that just returned, not the next one. Verified mappings
  (entry -> slot text): `0x142ff2` -> `DoLoad`, `0x143438` -> `GameRead`,
  `0x1434d0` -> `GameWrit`, `0x143576` -> `WriteHea`, `0x14363a` -> `ReadHead`,
  `0x143744` -> `CompGame` (slot text; the ledger names it `File_ReadChunk`). Slots are fixed at 8 bytes,
  so longer names are truncated (`GameWrit`, `WriteHea`, `ReadHead`) and short
  ones are space-padded (`DoLoad  `). Name-slot addresses (the `UNLK;RTS`
  epilogue is four bytes earlier): `0x143420`, `0x1434c8`, `0x14356e`,
  `0x143632`, `0x14373c`, `0x1438c0`. `0x1434d0` (`GameWrite`) and `0x143576` (`WriteHeader`) exist in
  CODE 4 but were never created as Ghidra functions: they are absent from both
  `index.tsv` and `reports/decomp_failures.tsv`. The first `FORM`/`SCDH` token
  pair (`0x1435aa`/`0x143602`) lies inside `0x143576` `WriteHeader`, so it is the
  write path; the read path is the second pair (`0x1436b2`/`0x14371c`) inside
  `0x14363a` `ReadHeader`. Evidence: bytes of `work/ghidra/sc2k_68k.bin`,
  `reports/tokens.json`.
- Top of the call graph. `0x110010` is the start-up/entry wrapper: it calls the
  code pointer at `DAT_0011000c + 0x10000` and then `_ExitToShell`; its only
  references are its own jump-table thunk `0x10022` and the relocation scanner
  `0x1101d2`. `0x120004` is the outer loop: it calls `0x120302`
  (`UI_PumpEvents`) inside `do { ... } while (true)`. Both are known top-of-graph
  functions and are not landmark rows in `reports/functions.tsv`. Evidence:
  `work/decomp/sc2k_68k.bin/00110010.c`, `00120004.c`, `index.tsv`.

- DOS demo archive. `C:\Users\raynorpat\Downloads\SC2KDEMO.zip` is 1,081,596 bytes,
  SHA-256 `59C80D3950D912806382A90ED212ED079BE137B11DB5FE406441B2F12C184F4A`
  (`reports/provenance.md`). `7z x` of the five named entries reported
  `Everything is Ok`; their sizes and hashes are in
  `reports/dos_extracted_manifest.tsv` and cover only files under `work/dos/`.
  `SC2000.EXE` 978,528 `C5AC691B…E893FE`, `SC2000.DAT` 1,446,237 `82CCA820…7C3F8A`,
  `SC2000.CFG` 303 `1AE18BA8…31E17`, `DEMOCITY.SC2` 67,436 `3701AFD5…DA6A2`,
  `README.TXT` 11,376 `73693C52…DA97D9`. The `VESA/` drivers and installers in
  the archive were not extracted and were not run.
- `DEMOCITY.SC2` is byte-identical to the Mac archive's `Demo City`: both are
  SHA-256 `3701AFD5DAFF72C77C772F23C328DF8533B667E1D34A8223790B43A5AD4DA6A2`
  and 67,436 bytes. This gives Task 14 a byte-identical reference copy
  (`3701AFD5…`) for validating the documented `.sc2` layout against the Mac
  `Demo City`. Evidence: `reports/dos_extracted_manifest.tsv`,
  `reports/mac_extracted_manifest.tsv` (`Demo City` row).
- Bounded DOSBox launch (2026-12-09). A subagent cannot see the emulator window,
  so this is not a visual confirmation. `DOSBox 0.74-3` (`scoop\shims\dosbox.exe`
  → `scoop\apps\dosbox\current\DOSBox.exe`, PE subsystem 2/GUI) was started with
  `-c "mount c work\dos" -c "c:" -c "SC2000.EXE"` and left running; after 20 s
  the process was still alive (pid reported by `Start-Process`), its window title
  read `DOSBox 0.74-3, Cpu speed: max 100% cycles, Frameskip 0, Program: SC2000`,
  and it was then terminated; no DOSBox process remained. With the default SDL
  driver, however, DOSBox exited immediately (~1 s) without a window, and an
  early launch in this session wrote this exact text to its `stdout.txt`:
  `Exit to error: Can't init SDL DirectInput::CreateDevice: Device not registered`.
  The 20 s run therefore used `SDL_VIDEODRIVER=windib`; a probe
  (`mount c .`, `echo HELLO>PROBE.TXT`, `exit`) created `PROBE.TXT`, proving DOS
  commands executed. No stdout/stderr and no SC2000 error was produced during the
  20 s run. A human must still run the interactive check once,
  `dosbox -c "mount c work\dos" -c "c:" -c "SC2000.EXE"`, and confirm the title
  screen appears. The observation is only that the program stayed resident for
  20 s; it does not establish that the demo is playable.
- DOSBox window capture (2026-12-09). A `PrintWindow` capture of the DOSBox
  window at about 15 s, using the same `windib` launch, showed the demo past the
  title screen: the DEMOCITY map frame (`Mar 1981 <DEMOCITY> $966,715`) and the
  Maxis welcome dialog. The image is not committed because it contains
  copyrighted game art. This confirms the demo reaches the map screen; a human
  should still do one visual run.
- DOS configuration (`work\dos\SC2000.CFG`): video `VESA Super VGA`
  (`VIDEONAME=VESA Super VGA`, `VIDEOCARD=ve:31`, lines 4-5), music `NONE`
  (`MUSICNAME=NONE`, line 8), sound effects `NONE` (`SFXNAME=NONE`, line 16),
  MIDI bank `GM` (`MUSICFILES=GM`, line 24).
- `work\dos\README.TXT` refers to the VESA drivers in the installed `SC2000\VESA`
  subdirectory (lines 66-70); the zip itself ships those drivers under `VESA/`
  at its root, and they were not extracted. The README also says the demo covers
  "importing cities from other versions of SimCity 2000" (lines 26-28) and that
  the installer defaults to `VESA SUPER VGA` when it detects VESA (lines 34-40,
  60).
- `SC2000.DAT` index (2026-12-09). The container opens with a run of 265
  contiguous 16-byte records at offset 0 and the first data offset is exactly
  `0x1090` (4240 = 265 x 16), so the index ends where the data begins. Each
  record is a 12-byte NUL/space-padded 8.3 name followed by a 32-bit offset.
  Little-endian offsets rise strictly (`MINE.PAL` `0x1090`, `ROADPAL.RAW`
  `0x1390`, `INDBIT.RAW` `0x13c0`, `LARGE.HED` `0x1c30`, `SMALL.HED` `0x4b10`,
  `LARGE.DAT` `0x79f0`, `SMALL.DAT` `0x7bb9d`, `CHICAM15.FNT` `0xa92db`,
  `TXT1004` `0xaa3cc`, `TXT4444` `0xaa454`, `TXT4445` `0xaa568`,
  `DOVER9.FNT` `0xaa633`), while the same bytes read big-endian do not, so
  `dosdat.pick` chose `"<"` on positive evidence rather than the fallback. The
  last entry is `TXT128` at `0x15fb5d` (1,440,605); the file is 1,446,237 bytes,
  so every offset is inside it. The report derives each payload size from the
  next offset (the last from EOF). All 265 names are unique printable ASCII; exact
  12-character names such as `CHICAM15.FNT` fill the field with no terminator.
  168 names have no dot (`TXT####` text resources) and the extensions seen are
  `PAL RAW HED DAT FNT`. This matches the community description (16-byte record,
  12-byte 8.3 name, little-endian 32-bit offset); it also confirms the DOS build
  does not use the Mac `TEXT_USA` name. The same validated index drives
  `python tools\dosdat.py extract work\dos\SC2000.DAT -o work\dos_files`, which
  writes all 265 payloads under git-ignored `work\`; the bare `python
  tools\dosdat.py <dat> -o <tsv>` form still writes the index.
  Evidence: `reports/dos_dat_index.tsv`, `tools/dosdat.py`.

- Cross-build string comparison (2026-12-09). `SC2000.EXE` holds 1,611 unique
  printable runs of 6 or more bytes (`work/dos_strings.txt`, git-ignored); the Mac
  CODE scan holds 963 (`reports/strings.json`), and **none** of them are equal.
  The Mac list is mostly 68k opcode and symbol noise: the only free text is
  `OPENWD`, `CLOSEWD`, `Licensed to Maxis, Inc` and the HALESTORM copyright, and
  the only readable English fragments are function names (`main`, `Quit`,
  `MouseEve`), so no game message is stored as a plain string in Mac CODE. The
  messages do survive in the resource fork: 397 of the DOS runs also occur
  byte-identically somewhere in the extracted Mac resources (294 in `STRS 0`
  alone, a 12,554-byte resource), and 528 unique Mac resource runs are substrings
  of the DOS text after whitespace normalisation. `reports/common_strings.txt`
  is therefore a header plus zero rows; the useful overlap is at resource level.
  Ten representative shared messages, all in the DOS EXE and in Mac `STRS 0`:
  `Reticulating Splines`, `Do You Want to Issue the Bond?`,
  `Citizens Demand Police`, `Residents Demand Zoo`,
  `Commerce Demands Airport`, `Industry Demands Seaport`,
  `Fire Protection Demanded`, `You Need $10,000 Cash`,
  `Pick a team and name it:`, `This is not an IFF File`. Exact matching
  undercounts in both directions because DOS runs are NUL-terminated and continue
  across sentences while Mac `STRS` entries are length-prefixed: the Mac has
  standalone `These outstanding bonds are killing us.` where the DOS run is the
  whole two-sentence advisor message, and the Mac stores
  `Unable To Load.  Old File Version =!` with two spaces where DOS has one.
  Asymmetry: the DOS-only save/load UI (`Game Saved As:`,
  `Overwrite existing file?`, `Bad DemoCity.sc2`, and `MiscRead`'s "Too Many
  Items") has no Mac string at all, consistent with a demo that cannot save.
  Evidence: `reports/common_strings.txt`, `work/dos_strings.txt`,
  `work/rsrc/app/STRS_0.bin`.
- The four-character IDs are a literal table in the DOS build (2026-12-09).
  `CNAM` and `ALTM` sit in a run of NUL-terminated names at
  `0xe1a4d`-`0xe1b0f`. Reading just the four-character entries gives `CNAM MISC
  ALTM XTER XBLD XZON XUND XTXT XLAB XMIC XTHG XBIT XTRF XPLT XVAL XCRM XPLC
  XFIR XPOP XROG XGRP`, then `This is not an IFF File`, `This is not a SimCity
  2000 File`, `FORM`, `SCDH`, `Unable To Load. Old File Version =`. The raw bytes
  are not contiguous: `MiscInfo` and `\nBad DemoCity.sc2\n` sit between `CNAM`
  and `MISC`, so the four-character list is an ordering, not literal adjacency.
  That order matches the physical chunk order in `DEMOCITY.SC2` (`MISC` at `0xc`
  through `XGRP` at `0xfcfb`), consistent with the table being the reader's
  accept list; the byte-identical demo city (recorded above) is the shared
  artifact. On the Mac the same IDs occur only as instruction
  immediates in CODE 4: `ALTM` `0x143058`, `XTER` `0x14307c`, `FORM`
  `0x1435aa`/`0x1436b2`, `SCDH` `0x143602`/`0x14371c`; `CNAM`, `PICT`, `TMPL`
  and `SCEN` are absent from Mac CODE. `CNAM` is in the DOS table but not in
  `DEMOCITY.SC2`; `SCEN` appears only inside the longer dialog names
  `SCENARIO`/`SCENRDLG`; `PICT` and `TMPL` do not occur in the DOS executable at
  all and are Mac resource types. Evidence: `reports/common_tokens.tsv`, bytes of
  `work/dos/SC2000.EXE` and `work/dos/DEMOCITY.SC2`.
- DOS asset names versus Mac resource types (hypotheses, not confirmed;
  2026-12-09). The DOS build keeps the same content under 8.3 container names:

  | DOS (`SC2000.DAT`) | Mac resource | reading | confidence |
  | --- | --- | --- | --- |
  | 168 `TXT####` | `TEXT` (167) | same text resources | high |
  | `LARGE.HED`/`LARGE.DAT`, `SMALL.HED`/`SMALL.DAT` | `SPRT` 128/129/130 `ShapeData` | sprite banks: HED is a 1,500 x 8-byte index, DAT the pixels | medium |
  | `MINE.PAL` 768 B | `pltt` 131 `Default Palette` or `pltt` 0 `Deette` | 256 x 3-byte RGB versus 4,112-byte Mac colour table | low |
  | `ROADPAL.RAW` 48 B | `clut` 500 `Animated Clut` / 501 `Slow animated clut` | 16 x 3-byte palette versus colour-animation table | low |
  | `CHICAM15.FNT`, `CHICAM12.FNT`, `DOVER9.FNT`, `DOVER7.FNT`, `6X13.FNT` | none | no `FONT`/`FOND` in the APPL resource list; Mac uses QuickDraw fonts | unknown |

  The `TEXT` pairing is the strongest: every Mac `TEXT` id has a matching
  `TXT####`, and the DOS build has one extra, `TXT1317` ("Click the DONE button
  when you are finished adjusting your city budget."). `TXT4444` is
  byte-identical to `TEXT 4444`; 37 of the 167 pairs match after whitespace
  normalisation, while others are edited wording (`TXT1001` says "minimal
  maintenance" where `TEXT 1001` says "small"), so treat them as the same
  resources revised between builds, not as identical files. The DOS copies live
  in the DAT, which is why they are absent from the EXE overlap above. For the
  sprite pairing, both HED files are exactly 12,000 bytes, i.e. 1,500 eight-byte
  records: record 0 is `ff ff ff ff ff ff ff ff`, a sentinel, so the offset
  records start at record 1 (`00 00 00 00 04 08 ff ff`, `2a 00 00 00 04 08 ff
  ff`, ..., a 32-bit offset plus a constant word). The three Mac `SPRT` blobs are
  215,252/512,176/49,604 bytes and need not preserve the DOS split. Mac `STR#`
  2000/2100/2200 query strings also share entries with the DOS EXE (`Road`,
  `Bridge`, `Residential`, `Medium`), but `STR#` 1000/1001 city and industry
  names do not occur in the DOS string scan, so that pairing is unresolved.
  Evidence: `reports/dos_dat_index.tsv`, `reports/resources.json`, payloads of
  `work/dos/SC2000.DAT` and `work/rsrc/app/*.bin`.
- Machine-readable text mapping (2026-12-09). `python tools\dosdat.py extract
  work\dos\SC2000.DAT -o work\dos_files` writes all 265 validated payloads
  (git-ignored; 1,441,997 bytes total), and `python tools\xref.py` builds two
  reports from them. `reports/text_mapping.tsv` has 168 rows, one per DOS
  `TXT####`: `identical` 7, `whitespace-equal` 30, `differs` 130, `dos-only` 1.
  `reports/shared_strings.tsv` has 397 rows of exact printable-run equality
  against the extracted Mac resources (`match_kind=exact`; 294 of the texts also
  occur in `STRS_0.bin`). Two caveats on the mapping: 53 of the 167 Mac `TEXT`
  files begin with four spaces, which `whitespace-equal` absorbs; and
  `TXT128` is the last index entry, so its 5,632-byte DOS size is the
  runs-to-EOF rule rather than the true text length, making its `differs`
  classification partly an index artifact. Evidence: `reports/text_mapping.tsv`,
  `reports/shared_strings.tsv`, `tools/dosdat.py`, `tools/xref.py`.
- Resource-type survey (2026-12-09). The single `APPL` fork holds **448 resources
  in 35 types** totalling **2,444,585 declared data bytes**. The resource fork is
  2,455,071 bytes; the 10,486-byte difference is the 256-byte header/reserved
  area, 1,792 bytes of per-resource length words and 8,438 bytes of resource-map
  and name tables. `reports/resource_types.tsv` is the full per-type table,
  sorted by `total_size`, and `python tools/rsrc_survey.py` regenerates it byte
  for byte (LF, trailing newline). A `#` preamble in the table states the
  classification, `sample_ids`, sort and size conventions. Of the 35 types,
  30 are documented Mac types and 5 are custom; the custom types hold 11
  resources and 997,999 bytes:

  | custom type | count | total_size | IDs |
  | --- | ---: | ---: | --- |
  | `SPRT` | 3 | 777,032 | 128-130 (`ShapeData`) |
  | `DATA` | 5 | 205,725 | 0, 1000-1003 |
  | `STRS` | 1 | 12,554 | 0 |
  | `ZERO` | 1 | 2,650 | 0 |
  | `SCDD` | 1 | 38 | 0 (`Owner resource`) |

  The `CODE` row is 14 resources, IDs 0-9 and 12-15, and the `TEXT` row is 167
  resources (IDs 128-4446), every one with a `TXT####` counterpart in
  `reports/text_mapping.tsv`; the 168th mapping row is the DOS-only `TXT1317`.
  Standard types here include the segment-loader `CREL`/`DREL`, the QuickTime
  music types `MIDI`/`SONG`/`INST`, the MIDI synthesiser driver `MDRV`
  ("MIDI Synth 3.26 7/15/93", not game data), the ResEdit templates `TMPL` 128
  (`INST`) and 129 (`SONG`), and the icon/colour-table families. The survey is
  offline and standard-library only. Evidence: `reports/resources.json`,
  `reports/resource_types.tsv`, `tools/rsrc_survey.py`.
- Custom-type mapping against the DOS build (2026-12-09). These are hypotheses
  unless stated otherwise; no Mac payload is byte-equal to a DOS asset.

  | Mac type | DOS candidate | Evidence | confidence |
  | --- | --- | --- | --- |
  | `SPRT` | `LARGE.HED`+`LARGE.DAT`, `SMALL.HED`+`SMALL.DAT`, `OTHER.HED`+`OTHER.DAT` | Same sprite-bank role and format. Each Mac `SPRT` starts with a 16-bit shape count (471, 857, 50 for IDs 129, 128, 130) followed by 10-byte records `(shape id:2, data offset:4, width:2, height:2)`; the first data offset equals `2 + 10*count` for 128 and 129 (`0x217c`, `0x1268`). Each DOS `HED` is 12,000 B = 1,500 x 8-byte offset records paired with a DAT pixel blob, and the size ranking agrees: Mac 512,176 > 215,252 > 49,604 and DOS `LARGE.DAT` 475,565 > `SMALL.DAT` 186,174 > `OTHER.DAT` 45,629. Counts, record width (10 vs 8) and bytes differ; comparing the payloads as aligned 10-byte windows leaves exactly one shared window, the `ff ff ff ff ff ff ff ff ff ff` sentinel. The many other aligned windows are common repeated pixel values, not evidence of shared structure, so this is a role/format pairing, not equality. Evidence: `work/rsrc/app/SPRT_*.bin`, `work/dos_files/LARGE.HED`, `SMALL.HED`, `OTHER.HED`, `reports/dos_dat_index.tsv`, `reports/shared_strings.tsv` | medium |
  | `STRS` | `SC2000.EXE` message pool | Same messages. 294 of the 397 exact DOS/Mac printable-run matches occur in `STRS_0.bin` (247 rows have `STRS_0.bin` as their first holder), including `Reticulating Splines` and `Citizens Demand Police`. `STRS` begins with two `00` bytes before the first length byte and some entries carry a trailing `00`, so it is approximately Pascal-string packed (first string `Version266.b100`); the DOS copies are NUL-terminated runs in the EXE, so the match is content equality, not file equality. Evidence: `reports/shared_strings.tsv`, `reports/common_strings.txt`, bytes of `work/dos/SC2000.EXE` | high |
  | `DATA` | none (partial `SC2000.EXE`) | Mac-only container. The start-up loader gets `ZERO` 0 at `0x11010a` and `DATA` 0 at `0x110118` and copies words from `DATA`; `0x17005c`, `0x170076` and `0x170090` load `DATA` 1000-1002, and `0x1703f0` loads `DATA` 1003. `DATA 1003` is a 182,297-byte tokenised newspaper-text database (3,297 printable runs, e.g. `-A spokesperson for the *`); `DATA 0` holds error/message tables. 118 exact runs from `DATA 0` and 12 token words from `DATA 1003` also occur in the DOS executable, but no DOS file carries either table. Evidence: `work/ghidra/sc2k_68k.bin` at the cited addresses, bytes of `work/rsrc/app/DATA_*.bin`, `reports/shared_strings.tsv` | unknown |
  | `ZERO` | none | Mac start-up data, not a DOS asset: 2,650 bytes, 84% zero bytes, loaded beside `DATA` 0 by the same `0x11010a`/`0x110118` loader. The type name and use fit an initialised/zero data segment. Evidence: `work/rsrc/app/ZERO_0.bin`, `work/ghidra/sc2k_68k.bin` | unknown |
  | `SCDD` | none | 38-byte Pascal owner/copyright string `SimCity2000™ .05 - © 1993 Maxis Inc.`; application metadata. Evidence: `work/rsrc/app/SCDD_0_Owner resource.bin` | unknown |

- City-file reference (2026-12-09). `DEMOCITY.SC2` is byte-identical to the Mac
  archive's `Demo City` (both 67,436 bytes, SHA-256
  `3701AFD5DAFF72C77C772F23C328DF8533B667E1D34A8223790B43A5AD4DA6A2`), so the
  documented `.sc2` layout in the OpenCity2k/SC2k-docs specification
  (`https://github.com/OpenCity2k/SC2k-docs/blob/master/sc2%20file%20spec.md`)
  is the authoritative reference for the Mac city parser. The file is an IFF
  `FORM` of `SCDH`: the length field is `0x00010764` (67,428 = file size - 8),
  and the 20 top-level chunks start at `0xc` and end at EOF (`0x1076c`):

  | chunk | offset | stored bytes | uncompressed |
  | --- | ---: | ---: | ---: |
  | `MISC` | `0xc` | 2,935 | 4,800 |
  | `ALTM` | `0xb8b` | 32,768 | 32,768 |
  | `XTER` | `0x8b93` | 8,854 | 16,384 |
  | `XBLD` | `0xae31` | 5,166 | 16,384 |
  | `XZON` | `0xc267` | 1,297 | 16,384 |
  | `XUND` | `0xc780` | 1,062 | 16,384 |
  | `XTXT` | `0xcbae` | 363 | 16,384 |
  | `XLAB` | `0xcd21` | 5,990 | 6,400 |
  | `XMIC` | `0xe48f` | 1,143 | 1,200 |
  | `XTHG` | `0xe90e` | 428 | 480 |
  | `XBIT` | `0xeac2` | 2,249 | 16,384 |
  | `XTRF` | `0xf393` | 399 | 4,096 |
  | `XPLT` | `0xf52a` | 610 | 4,096 |
  | `XVAL` | `0xf794` | 517 | 4,096 |
  | `XCRM` | `0xf9a1` | 215 | 4,096 |
  | `XPLC` | `0xfa80` | 158 | 1,024 |
  | `XFIR` | `0xfb26` | 136 | 1,024 |
  | `XPOP` | `0xfbb6` | 155 | 1,024 |
  | `XROG` | `0xfc59` | 154 | 1,024 |
  | `XGRP` | `0xfcfb` | 2,665 | 3,328 |

  The offsets and stored sizes are the compressed spans; `uncompressed` is after
  RLE decoding. Every chunk except `ALTM` (and the absent optional `CNAM`) is
  RLE-compressed: a first byte in 1-127 is a literal count, 129-255 repeats the
  next byte `value - 127` times (0 and 128 do not occur). Decoding all 20 chunks
  reproduces exactly the specification lengths above (for example `MISC`
  `81 00 02 01 22` -> `00 00 01 22`), so a Mac parser must decode rather than
  treat the stored spans as fixed-size arrays. `MISC` is at `0xc` and `XGRP` at
  `0xfcfb`, exactly the DOS reader's accept-list order (`MISC` through `XGRP` in
  the observation above), and `CNAM` is absent. The scenario-only `PICT`, `TMPL`,
  `TEXT` and `SCEN` chunk names in the specification are unrelated to the Mac
  resource types of the same names and do not occur in this city. Evidence:
  `work/dos/DEMOCITY.SC2`, `work/extracted/SimCity 2000 Demo Folder/Demo City`,
  `python tools/cityfile.py work/dos/DEMOCITY.SC2`,
  `reports/mac_extracted_manifest.tsv`, `reports/dos_extracted_manifest.tsv`.
- Optional resource conversion deferred (Task 14 Step 2). Nothing was downloaded
  or installed, so the survey stays offline and reproducible. The plan's optional
  step is to fetch a Windows build of resource_dasm from
  `https://github.com/fuzziqersoftware/resource_dasm/releases` into
  `tools/bin/` (git-ignored), convert `PICT`/`snd ` to PNG/WAV under `work/`, and
  compare them with the DOS art and audio. That remains a deferred convenience,
  not evidence used above.

- Systemless v0.131.0 ran the demo headless for 600 frontend ticks with
  `SYSTEMLESS_TRACE_TRAP_COUNTS=1` (`reports/systemless_run.txt`). The renderer
  selected `platform`; the launch used the archive's 68k-only
  `SimCity2000™ Interactive Demo`. The run completed with no startup error,
  6,506,362 instructions, `same_tick_frames=0` and
  `budget_exhausted_frames=0`; it reports 117 distinct traps over 17,220
  dispatches. The window trace creates the main `SimCity 2000` window and a
  `Map` window, so startup reached the title/early-map UI. No input was injected,
  so the demo never enters a city. The screenshot went to
  `%TEMP%\systemless_headless_9999.png` and is not committed.
- `[TRAP-HIST]` prints a canonical `tool`/`os` guess for each 12-bit index, not
  the exact trap word. A diagnostic rerun with
  `SYSTEMLESS_TRACE_ALL_TRAPS=1` logged `[ALL-TRAP] PC=$... trap=$....` for the
  same 17,220 dispatches, so the table below uses exact words. The guesses are
  misleading when the index is ambiguous or loses a bit: index `$01B` is
  `$A01B SetZone` (the printed tool guess `$A81B HCreateResFile` is wrong),
  `$11A` is `$A11A GetZone` (bit 8 is lost, so `$A91A SetWTitle` and `$A01A`
  are both wrong), `$04A` is `$A04A HNoPurge` (not `$A84A FracMul`), and `$746`
  is `$A746 GetToolTrapAddress` (not `$AF46`).

  | # | Trap | Word | Runtime calls | Static sites | Executed PCs | In census |
  |---:|---|---|---:|---:|---:|---|
  | 1 | `TickCount` | `0xA975` | 8,754 | 61 | 16 | yes |
  | 2 | `SystemTask` | `0xA9B4` | 2,896 | 11 | 1 | yes |
  | 3 | `GetNextEvent` | `0xA970` | 2,895 | 11 | 1 | yes |
  | 4 | `SetZone` | `0xA01B` | 526 | 2 | 2 | yes |
  | 5 | `GetZone` | `0xA11A` | 264 | 2 | 2 | yes |
  | 6 | `MoveTo` | `0xA893` | 192 | 189 | 18 | yes |
  | 7 | `RGBForeColor` | `0xAA14` | 188 | 77 | 17 | yes |
  | 8 | `LineTo` | `0xA891` | 140 | 28 | 14 | yes |
  | 9 | `Random` | `0xA861` | 131 | 242 | 13 | yes |
  | 10 | `QDExtensions` | `0xAB1D` | 110 | 224 | 70 | yes |
  | 11 | `Line` | `0xA892` | 79 | 14 | 6 | yes |
  | 12 | `HLock` | `0xA029` | 64 | 39 | 18 | yes |
  | 13 | `PenNormal` | `0xA89E` | 62 | 8 | 4 | yes |
  | 14 | `PenSize` | `0xA89B` | 62 | 4 | 4 | yes |
  | 15 | `FrontWindow` | `0xA924` | 58 | 10 | 4 | yes |

  All fifteen appear in `reports/trap_census.tsv`. The census counts static
  A-line call sites, not calls, so the two numeric columns are not directly
  comparable; presence is the meaningful test, and the ratio separates hot
  wrappers from cold drawing code. The top three traps account for 84.5% of all
  dispatches and the top fifteen for 95.4%.
- Runtime/static divergence. The run executed 492 distinct `(trap, PC)` pairs,
  about 18% of the census's 2,760 sites, as expected for a ten-second
  startup-only run. 106 of the 221 census words (722 sites, 26%) did not fire in
  this run. The largest cold word is `FP68K` (`0xA9EB`, 240 sites, 0 calls),
  followed by `PtInRect` (46), `SetPt` (36), `GetMouse` (29), `DrawChar` (27),
  `EraseRect` (24) and `CopyBits` (21); TextEdit, menu and control traps are
  likewise cold. These are modal editor, dialog, and redraw paths the title
  screen does not enter; the fifteen `Debugger` sites are guard stubs and should
  never fire. In the other direction, `SetZone` and `GetZone` have two sites each
  but 526 and 264 calls, and `TickCount` (61 sites) covers 8,754 calls; these are
  the allocator and event loop, not evidence of missing code. `MoveTo` has 189
  sites but only 18 were executed (192 calls); `Random` has 242 sites but 131
  calls from 13 PCs, and `QDExtensions` 224 sites but 110 calls from 70 PCs.
  Most call sites in the drawing and utility code belong to screens the demo did
  not reach.
- Runtime addresses are not flat-image addresses. `work/ghidra/sc2k_68k.bin` is a
  synthetic dump (`0x100000 + n*0x10000`, A5 at `0x10000`), not a memory map, and
  each Systemless run loads the CODE segments at different bases. Recover a base
  by matching `(trap word, PC-2)` against static `(word, segment offset)`; the
  offsets include the 4-byte CODE header, so a Ghidra address is
  `0x100000 + id*0x10000 + offset`. `tools/systemless_segments.py` performs the
  recovery and writes `reports/runtime_segments.tsv`. For this run the seven hot
  segments are CODE 15 `0x208398`, CODE 2 `0x20BBF4`, CODE 9 `0x214D98`, CODE 6
  `0x2E349C`, CODE 1 `0x49E1C0`, CODE 7 `0x5EB98C` and CODE 12 `0x2183F0`; they
  explain 17,038 of 17,220 dispatches; every dispatch whose PC falls in these
  seven ranges is accounted for, so the review's 17,039 appears to be a
  one-dispatch counting difference. The remaining 182 are outside the ranges:
  system trap stubs (`$31xxxx`), the segment loader (`$45xxxx`), and code in
  segments not mapped here (`$57xxxx`, `$5E6F80`/`$5E6F9E`). A fresh run may use different
  bases; recover them again rather than reusing these numbers.
- Runtime segment priorities (`reports/runtime_segments.tsv`). Start with CODE 2,
  the event loop: TickCount (2,897), SystemTask (2,896) and GetNextEvent (2,895)
  dominate its 8,753 dispatches. Then take CODE 6, title-screen/window drawing:
  TickCount (5,850), RGBForeColor (184) and MoveTo (149) in 6,823 dispatches.
  CODE 9 is the allocator (SetZone 526, GetZone 264; 846 dispatches) and CODE 15 a
  startup/drawing utility (QDExtensions 60, MoveTo 43, NewPtr 38; 391 dispatches).
  CODE 1 is resource loading (65), CODE 7 is Random-driven utility (140, of which
  131 are Random), and CODE 12 is window/menu bookkeeping (20). `cold_traps` is
  per segment: a word can be cold in one segment and hot in another (for example
  `Random` in CODE 2 versus CODE 7). Deprioritise FP68K (240 sites, mostly in
  CODE 8 and CODE 12, with 26 in CODE 7), TextEdit, menu and control paths until
  a screen that exercises them is reached.

### Function ledger: the first ten names

`ghidra_scripts/ApplyLedger.java` applies `reports/functions.tsv`. For every row
whose status is `confirmed` or `hypothesis` it finds the function at the hex
address, creates one only when the address starts with a known 68k prologue,
renames it to the ledger name, and writes a plate comment from `purpose` plus
`evidence`. The 2026-12-09 run reported `applied=10 missing=0`; `ExportDecomp`
then exported 873 functions (16 failed). All names appear in
`work/decomp/sc2k_68k.bin/index.tsv` except `File_LoadCity`, whose
decompilation still fails but whose name is visible in
`reports/decomp_failures.tsv`. Renames propagate to call sites: `UI_PumpEvents()`
now appears in `UI_RunMainLoop` (`00120004.c`) and `UI_HandleUpdateEvent()` in
`UI_PumpEvents` (`00120302.c`).

| address | name | evidence |
|---|---|---|
| `00110010` | `Init_Entry` | entry wrapper calls the body through a code pointer then `ExitToShell` (`0x9F4`); only its thunk `00010022` and the relocation scanner refer to it (hypothesis). |
| `00120004` | `UI_RunMainLoop` | `do { UI_PumpEvents(); ... } while(true)` after `thunk_FUN_001f0004`/`FUN_001216b6`; reached through thunk `0001015a` and the pointer call in `Init_Entry`; 8-byte name slot at `0x1200CC` reads `main    `. |
| `001200d4` | `Sim_QuitApplication` | `ExitToShell` (`0x9F4`) after the File-menu item 9 path in `FUN_00123fe6`; also called with error-message strings. |
| `00120302` | `UI_PumpEvents` | `GetNextEvent` (`0x970`) loop with a switch that calls `FUN_0012046a`, `FUN_00120844` and `FUN_00125e16` for mouse, key and update events. |
| `0012046a` | `UI_HandleMouseEvent` | mouseDown case 1; `FindWindow` (`0x92C`), `TrackBox` (`0x83B`), `SystemClick` (`0x9B3`), `MenuSelect` (`0x93D`), `TrackGoAway` (`0x91E`); slot at `0x120628` reads `MouseEve`. |
| `00120844` | `UI_HandleKeyEvent` | keyDown case 3; `MenuKey` (`0x93E`) plus `QDExtensions` (`0xB1D`) key decode; compares `DAT_00008fda` with `VERS`/`JOKE`/`INVE`/`LLIW`; slot at `0x120a38` reads `KeyEvent`. |
| `00125e16` | `UI_HandleUpdateEvent` | updateEvt case 6, called between `BeginUpDate` (`0x922`) and `EndUpDate` (`0x923`); `GetWRefCon` (`0x917`), `SetPort` (`0x873`), `DrawControls` (`0x969`), `DrawGrowIcon` (`0x904`); slot at `0x125f3e` reads `GameUpda`. |
| `00142ff2` | `File_LoadCity` | reads the header then `ALTM` (`0x143058`) and `XTER` (`0x14307c`); `DoLoad` slot at `0x143420`; decompilation fails, so it stays a hypothesis. |
| `0014363a` | `File_ValidateCityHeader` | `Read` (`0xA002`) then compares the first words with `FORM` (`0x464f524d`) and `SCDH` (`0x53434448`) at `0x1436b2`/`0x14371c`. |
| `00162c30` | `UI_DrawBevelBar` | fills then bevels a rect with `RGBForeColor` (`0xA14`), `FillRect` (`0x8A5`), `PenSize` (`0x89B`), `MoveTo` (`0x893`), `LineTo` (`0x891`) and `Line` (`0x892`); slot at `0x162d08` reads `GDrawBar`. |

CODE 6's runtime base in this run is `0x2E349C`; `offset = PC - 2 - base` and
the image address is `0x160000 + offset`. The drawing PCs `0x2E60DC`-`0x2E619E`
then land inside `UI_DrawBevelBar` (`0x162C3E`-`0x162D00`), with 27 dispatches
per drawing trap.

Rejected candidate: `FUN_00162d10` carries the epilogue slot `GDrawSin` and
draws a similar bevel. The discriminator is runtime density: its body receives
four `GetForeColor`/`FillRect` dispatches per trap against 27 for `UI_DrawBevelBar`,
and it adds an `InsetRect` step that `UI_DrawBevelBar` does not. `FUN_00162b10`/
`FUN_00162ba0` (`GDrawBut`) draw a centred label and call `FUN_00162c30` first,
so the bar drawing belongs to `UI_DrawBevelBar`.

### Name-slot scanner and the next fifteen names

`tools/name_slots.py` scans every `work/rsrc/app/CODE_<id>.bin` except CODE 0
with Capstone 5.0.6 (`CS_ARCH_M68K`,
`CS_MODE_BIG_ENDIAN | CS_MODE_M68K_000`, `skipdata=True`). Only decoded
instruction boundaries participate. An epilogue is a decoded `unlk` immediately
followed by a decoded `rts`, or a decoded `rts` alone; a `4E 75` embedded in a
name such as `DrawNumb` is skipped as slot data, not treated as a second
epilogue.

The slot starts four bytes after the epilogue start and is read as a fixed
8-byte **prefix**: all eight bytes must be printable, and the field is capped at
8 characters because the compiler truncates the name there. The old 9-12 byte
reading was unreachable and is gone; a probe of every epilogue found no real
slot longer than 8 bytes.

Ownership is decode-driven. A function starts at a decoded `link a6` / `movem`
prologue or at a known entry from `index.tsv` or `decomp_failures.tsv`; each
epilogue belongs to the nearest preceding start. A `movem` immediately after
`link a6` is the same prologue, so the entry is the `link`. A slot with another
epilogue before the next start is marked a mid-body false positive. This fixes
the five inversions and no longer rejects `KeyEvent`: its `4E56` is inside a
`cmpi.l` immediate, so no decoded prologue exists there.

`reports/name_slots.tsv` now has 530 candidates: 527 mapped, 3 rejected, 0
mapped-but-mid-body. Provenance and confidence are explicit: `entry_source` is
`index` (473), `inferred` (54) or `-` (3); `confidence` is high (387),
medium (50) or low (93). The low tier is 90 duplicate-text rows plus the 3
rejected candidates. Duplicate texts are real distinct functions, not aliases:
`renderSh` (14), `ScrollAc` (8), `houseWin`/`Dispatch`/`AverageU`/`CalcTile`/
`colorAni`/`GetDestD`/`UpdateHo`/`AddHiway` (3 each), and the pairs including
`StartFir`, `CompGame`, `GDrawBut`, `initTool`, `PrepareC`/`PrepareM`,
`UpdateHo`, `DrawAllL`/`DrawAllS`, the `Add*` and `Connect*` families.

False-positive classes, with the three live rejected rows:
- **Instruction coincidence.** `NuNz` at CODE 1 `0x110260`: the decoded `RTS`
  at `0x25c` is followed by `F4F8`; the printable `4E75 4E7A` text is at `0x260`
  and is itself instruction bytes, so the 8-byte field is not printable and the
  row is rejected. `NuNV` at CODE 13 `0x1d6768` is the four bytes `4E 75 4E 56`
  (`RTS; LINK A6`), so it is an instruction boundary, not a name.
- **String after a branch.** CODE 9 `0x35da` is
  `UNLK;RTS; BRA.S; "SSoundMusicSys "`; the slot offset `0x35de` starts on the
  branch bytes (`60 6c`), so the field is printable but not identifier-like and
  is rejected.
- **Mid-body false epilogue.** No live row survives the decode-driven walk: the
  old count came from treating `4E75` inside slot text as another epilogue.
  `tests/test_name_slots.py::test_mid_body_epilogue_is_rejected_but_the_real_end_still_maps`
  keeps the guard.
- The scan cannot prove that a hit is a name rather than a coincidental ASCII
  run; every proposal still needs code evidence.

The 2026-12-09 apply run reported `applied=25 missing=0`; `ExportDecomp` then
exported 873 functions (16 failed, unchanged). The 15 new names:

| address | name | one-line evidence |
|---|---|---|
| `00120778` | `UI_IsCommandKeyDown` | `GetKeys` (`0x976`) tests keyMap[0] bit 7; slot `0x120792` `isCmdDow`. |
| `0012079a` | `UI_IsShiftKeyDown` | `GetKeys` bit 0; slot `0x1207b6` `isShiftD`; called by `0x120cee`. |
| `001207be` | `UI_IsOptionKeyDown` | `GetKeys` bit 2; slot `0x1207da` `isOption`; called by `0x120cee`. |
| `001207e2` | `UI_IsKeyPressed` | `GetKeys` indexed bit test for the key-code argument; slot `0x12083c` `isKeyPre`; called by `0x120cee`. |
| `00120e62` | `UI_SetGameCursor` | `SetCursor` (`0x851`) only on a changed id; slot `0x120e98` `SetGameC`; called by `0x120642`/`0x120cee`. |
| `00120ea0` | `UI_ShowGameError` | Searches the `0x28`-entry table at `DAT_0000902a` and calls `UI_MessageDialog`; slot `0x120f0e` `GameErro`. |
| `00120f16` | `UI_CenterWindow` | `MoveWindow` (`0x91b`) + `ShowWindow` (`0x915`) from screen/window rects; slot `0x120f8e` `CenterWi`; called by the four dialog constructors. |
| `001213ba` | `UI_MessageDialog` | `NewCWindow` (`0xa45`) + `DrawString` (`0x884`) + `DisposeWindow` (`0x914`); slot `0x1214ca` `MessageD`; called by quit, key and error paths. |
| `00162a94` | `UI_FillRect` | `GetForeColor`/`RGBForeColor`/`FillRect`; slot `0x162aba` `GFillRec`; 8 CODE 6 dispatches. |
| `00162b10` | `UI_DrawButton` | `UI_DrawBevelBar` + `StringWidth`/`MoveTo`/`DrawString`; slot `0x162b98` `GDrawBut`; 100 CODE 6 dispatches. |
| `00162e0c` | `UI_InvertRect` | `QDExtensions` pixmap access and byte remap `0x24-b` for colours `0x89..0x9b`; slot `0x162f1a` `GInvertR`; 99 CODE 6 dispatches. |
| `0016308a` | `Sim_GetNewThingSlot` | Scans the stride-3 table at `DAT_0000fd50` for a zero byte; slot `0x1630bc` `GetNewSl`; called by the four `MakeNew*` functions. |
| `00163880` | `Sim_GetRandomDirection` | `Random` (`0x861`) masked to 0..7; slot `0x1638bc` `GetRandD`; called by `SimPlane` `0x164a76`. |
| `001f01f4` | `Init_Toolbox` | `InitGraf`/`InitFonts`/`InitWindows`/`InitCursor`/`InitMenus`/`InitDialogs`/`TEInit`; slot `0x1f0212` `initTool`. |
| `001f0a38` | `Init_StatusWindow` | `NewCWindow` inside `QDExtensions` plus `UI_DrawBevelBar`; slot `0x1f0b1a` `initStat`; called by `0x1f03a2`. |

Rejected name-slot candidates where code disagreed:
- `SaveDial` at `0x1216ae` maps to `0x1216a6`, but that body is empty (`return;`),
  so the slot alone would invent a save dialog that is not there.
- `GameSong` at `0x160330` is now `Sound_PlayGameSong` (`0x160298`); it calls
  the named `Sound_DispatchCommand`, so the old “no sound trap” rejection no
  longer applies.
- `GDrawSin` at slot `0x162e04` (function `0x162d10`) draws a similar bevel but
  has only four dispatches per trap against 27 for `UI_DrawBevelBar`; it is left
  unnamed, as discussed above.

The decode-driven mapper corrects five old inversions. The old range end was the
next indexed entry, which is not the owning function when an unlisted function
sits between entries:

| slot | text | old function | corrected function | source |
|---|---|---|---|---|
| `00121e0a` | `StartHur` | `00121936` | `00121bca` | inferred |
| `00142c70` | `TransitB` | unmapped | `001428b2` | index |
| `001455d6` | `FillOutM` | `00144cda` | `00145538` | inferred |
| `00145c02` | `OldLoadD` | `0014563c` | `00145af0` | inferred |
| `0018452a` | `CalcCity` | `0018402a` | `0018416a` | inferred |

Eight slots that the old 10-row unmapped set could not assign now map:
`Emergenc` -> `00121936` (index), `DrawNumb` -> `00134e78` (index),
`NumberWi` -> `00134e9c` (index), `BudgNumW` -> `00135134` (index),
`TransitB` -> `001428b2` (index), `AddOldTi` -> `00144cda` (inferred),
`SmoothMa` -> `0014563c` (inferred), `Inventio` -> `0018402a` (index). The
remaining two (`NuNz`, `NuNV`) are instruction coincidences and stay rejected.
`KeyEvent` at `0x120a38` now maps to `00120844` with high confidence; it is no
longer rejected by the `4E56` inside its `cmpi.l` immediate.

**Ranked worklist.** Work the highest-confidence, non-duplicate slots first, in
the plan's module order: event loop (CODE 2), start-up (CODE 15), simulation
(CODE 3/8/13), tiles (CODE 5/8/13), files (CODE 4), drawing (CODE 6/12), sound
(CODE 6/12). Use the `entry_source` and `confidence` columns: high rows are
index-endorsed function ends, medium rows are unlisted functions recovered from
their decoded prologue and need code confirmation, and low rows are duplicates
or rejected candidates. Duplicate texts (`renderSh`, `StartFir`, `AverageU`,
`CalcTile`, and the rest) are distinct functions: use traps, constants and
callers to separate them, never the text alone.

### Batch 3: another twenty-five names

The ledger is now 50 rows. This batch named 25 functions, all `confirmed` with a
slot plus an independent code signal; no `low` or duplicate-text row was used.
Distribution: 8 in CODE 2 (event/menu/dialog), 4 in CODE 15 (start-up/windows),
4 in CODE 3/8/13 (terrain/simulation/tiles), 3 in CODE 5 (tile editing), 3 in
CODE 4 (files) and 3 in CODE 6/12 (drawing).

| address | name | slot | independent signal |
|---|---|---|---|
| `0012010a` | `UI_SetGameMenu` | `0x1202fa` `SetGameM` | `GetMenuHandle`/`EnableItem`/`DisableItem`/`DrawMenuBar`; called from menu handler and disaster start |
| `00120cee` | `UI_HandleCursor` | `0x120db2` `HandleRe` | `GetMouse`/`LocalToGlobal`/`FindWindow` plus modifier keys and `UI_SetGameCursor` |
| `00120f96` | `UI_WaitForPress` | `0x120ff8` `WaitForP` | `GetNextEvent`/`StillDown`/`FlushEvents` loop |
| `00121000` | `UI_SetFont` | `0x12101e` `SetFont` | `GetFNum`/`TextFont`/`TextSize` |
| `00121026` | `UI_YesNoDialog` | `0x1211ee` `YesNoDia` | `NewCWindow` + `UI_DrawButton` + modal event loop |
| `001211f6` | `UI_AboutDialog` | `0x1213b2` `AboutDia` | `GetPicture`/`DrawPicture` + `TENew`/`TESetText`/`DisposeWindow` |
| `001216b6` | `UI_HelpDialog` | `0x121816` `HelpDial` | `NewCWindow`/`GetResource` + TextEdit + event loop |
| `00123fe6` | `UI_HandleMenuSelection` | `0x1243e8` `MenuEven` | `GetMenuItemText`/`CheckItem`/`HiliteMenu`/`OpenDeskAcc` |
| `001f0004` | `Init_Application` | `0x1f01a6` `initiali` | `Init_Toolbox` + `MaxApplZone`/`MoreMasters`/`SetApplLimit`/`GetMainDevice` + init chain |
| `001f096c` | `UI_BlackOutScreen` | `0x1f0998` `BlackOut` | `SetPort` + `FillRect` |
| `001f0b22` | `Init_TerrainWindow` | `0x1f0bd8` `initTerW` | `GetNewCWindow`/`GetPicture`/`SizeWindow` |
| `001f0c44` | `Init_MapWindow` | `0x1f0e6e` `initMapW` | `GetNewCWindow`/`DrawPicture` + `UI_InvertRect` |
| `00132af6` | `Sim_MakeWater` | `0x132c4a` `MakeWate` | 128x128 water-level loop + tile counts |
| `00132c52` | `Sim_RaiseSeaLevel` | `0x132c92` `RaiseSea` | increments sea level, calls `Sim_MakeWater` and redraw |
| `00180afc` | `Sim_PutBuilding` | `0x180ce6` `PutBuild` | `Random` + building/occupancy bits + tile placement |
| `001d4276` | `Tile_AddZone` | `0x1d440c` `AddZone` | checks funds `DAT_0000efd4` against cost `DAT_0000c1f6`, then fills the zone rect |
| `001507b6` | `Tile_AddTree` | `0x150890` `AddTree` | `Random`/Shift + tree tile placement |
| `00150cee` | `Tile_AddBuilding` | `0x150ecc` `AddBuild` | funds and size-table checks + building placement |
| `00153ade` | `Tile_Demolish` | `0x154f88` `Demolish` | clears `DAT_0000ed68`/`f548`/`f54c` footprint words, including 2x2, and schedules dirty rects |
| `00142f38` | `File_Init` | `0x142f6c` `initFile` | `NewPtr` 0x12c0 + file-system init |
| `00142f94` | `File_LoadGame` | `0x142fea` `LoadGame` | calls `File_LoadCity`; failure shows HelpDialog and quits; direct caller `0x13463c` via thunk `0x104a2` |
| `00143a9a` | `File_ReadMiscInfo` | `0x144440` `MiscRead` | chunk reader `0x143744` with `0x4D495343` (`MISC`); decompiler displays truncated `0x4d49` |
| `00162ac2` | `UI_FrameRect` | `0x162b08` `GFrameRe` | `UI_DrawBevelBar` + `InsetRect` + bevel helper |
| `00162f22` | `Sim_NewThing` | `0x16300c` `NewThing` | free-slot scan + thing record + dirty tile |
| `001c0004` | `UI_DrawHouses` | `0x1c00f2` `DrawHous` | `FillRect` + zoom-dependent draw routines |

Batch-3 apply result: `ApplyLedger` reported `applied=50 missing=0`;
`ExportDecomp` exported 873 functions with 16 failures at that point (874 after
batch 4 created `0x121bca`). Ghidra thunk aliases
mean a ledger name can appear on both the function and its jump-table thunk in
`index.tsv` (for example `0001036a` and `00162a94`); that is an alias, not a
name collision.

Rejections and deferrals:
- `SaveDial` at `0x1216ae` maps to `0x1216a6`, whose body is an empty `return;`;
  there is no save dialog to name.
- `SaveGame` at `0x144cc2` maps to `0x144cba`, also an empty `return;`. Together
  with `File_LoadGame` this supports the observation that the demo is read-only.
- `GameSong` at `0x160330` is now `Sound_PlayGameSong` (`0x160298`); the
  earlier “no sound/MIDI trap” note was superseded by the batch-5 sound-layer
  naming.
- `GDrawSin` at `0x162e04` (function `0x162d10`) is a bevel variant already
  deprioritised in the batch-2 worklist; it remains unnamed.
- `StartHur` at `0x121e0a` is the hurricane sweep at `0x121bca`, not the
  dispatcher: it runs four-direction 128x128 map sweeps and calls `0x123f42`
  (which calls `Tile_Demolish`) and thunk `0x151274`. The dispatcher is
  `0x121936` (slot `Emergenc`), which reads `DAT_0000d444`/`DAT_0000fe12` and
  calls `0x122778`, `0x1224ae` and `0x122222` by disaster code. Batch 4 names
  the two functions; the earlier rationale was wrong.
- Duplicate texts (`renderSh`, `StartFir`, `AverageU`, `CalcTile`, the `Add*`
  families, etc.) were excluded as the worklist requires; they need per-instance
  code evidence.

Structure worth Task 17 noting: the dialog layer now has About, Help and YesNo
constructors plus `UI_FrameRect`; the edit layer has `Tile_AddZone`,
`Tile_AddTree`, `Tile_AddBuilding` and `Tile_Demolish`; the file layer has
`File_Init`, `File_LoadCity`/`File_LoadGame` and `File_ReadMiscInfo`; and the
two empty save functions confirm the demo cannot write a city.

### Batch 4: gap targets and twenty-five more names

The ledger is now 75 rows (73 confirmed, 2 hypothesis). Batch 4 added 25 names,
all confirmed, starting with the review's gap targets and then filling the
under-covered simulation, tile, file and drawing modules.

| address | name | slot | evidence |
|---|---|---|---|
| `00121936` | `Sim_StartDisaster` | `0x121ba2` `Emergenc` | reads `DAT_0000d444`/`DAT_0000fe12` and calls `0x122778`/`0x1224ae`/`0x122222` by disaster code. |
| `00121bca` | `Sim_StartHurricane` | `0x121e0a` `StartHur` | four 128x128 sweeps call `Sim_DamageTile` `0x123f42` and thunk `0x151274`; created by `ApplyLedger` from an inferred prologue. |
| `00143744` | `File_ReadChunk` | `0x1438c0` `CompGame` | shared chunk reader called by `File_LoadCity` and `File_ReadMiscInfo` with `0x4D495343` (`MISC`); decompilation still fails (380 bytes). |
| `00123f42` | `Sim_DamageTile` | `0x123fde` `Disaster` | reads the tile/building id, calls `Tile_Demolish`, and records the strongest hit in `DAT_00009f14`/`DAT_0000a066`. |
| `00132c9a` | `Sim_LowerSeaLevel` | `0x132cda` `LowerSea` | decrements `DAT_0000fdfc`, calls `Sim_MakeWater` and redraws. |
| `0013463c` | `UI_StartDialog` | `0x1347c4` `StartDia` | `NewCWindow` + four `UI_DrawButton`; button 0 calls `File_LoadGame`, button 3 calls `0x1347cc`, other branch `0x1347dc`. |
| `00144c74` | `File_BootUpGame` | `0x144cb2` `BootUpGa` | calls `File_LoadCity`; failure shows HelpDialog and quits. |
| `00132ce2` | `Sim_MakeStream` | `0x132e4a` `MakeStre` | random-walk water path, `Random` + `0x132e52`. |
| `00133a3a` | `Sim_SmoothTerrain` | `0x133b32` `SmoothTe` | first pass copies `f148` to `e568`; second pass averages each tile with four neighbours. |
| `00133b3a` | `Sim_MakeCoast` | `0x133c04` `MakeCoas` | random water line across the map via `0x1d6798`. |
| `00133c0c` | `Sim_MakeRiver` | `0x133d0e` `MakeRive` | random-walk nine-tile channel (seven contiguous ±3 plus two at ±4) down the map. |
| `00180e52` | `Sim_GrowBuilding` | `0x181438` `GrowBuil` | growth-only: calls `Sim_PutBuilding` with `…0003` growth variants. |
| `00181440` | `Sim_AbandonBuilding` | `0x181616` `AbandonB` | chooses abandoned variants and calls `Sim_PutBuilding` for 1x1/2x2/large footprints. |
| `00150898` | `Tile_AddTrees` | `0x1509e6` `AddTrees` | 20 random tree placements with bounds/occupancy checks. |
| `00150f06` | `Tile_MakeBuilding` | `0x15126c` `MakeBuil` | footprint validation, tile placement and invalid-placement dialog. |
| `001519ba` | `Tile_PlaceTile` | `0x151c0c` `PlaceTil` | maintains the per-type tile counters in `DAT_0000f0a6`. |
| `0015500a` | `Tile_FindCorners` | `0x155262` `FindCorn` | aligns a footprint origin against the corner words in `f544`/`f548`/`f54c`. |
| `001d0912` | `Tile_AddBridge` | `0x1d0ed6` `AddBridg` | reads tile ids from `f748` and structure/flags from `f348`, then places; shared by the AddRoadB/AddRailB/AddWireB wrappers. |
| `001d5f84` | `Tile_AddTunnel` | `0x1d6330` `AddTunne` | `f348`/`f948`/`f748`/`f148` terrain checks, then tile placement and dirtying. |
| `001630c4` | `Sim_UpdateThings` | `0x163286` `SimThing` | loops the thing table and dispatches to the per-type updaters. |
| `001632b0` | `Sim_DrawThing` | `0x1635b2` `DrawThin` | switches on thing type and calls the sprite renderers. |
| `00163dac` | `Sim_DirtyThing` | `0x164090` `DirtyThi` | projects the thing rectangle and unions it into the dirty region. |
| `001c0e7c` | `UI_DrawUnderground` | `0x1c13a2` `DrawUnde` | underground-layer tile projections and sprite helpers. |
| `001c3694` | `UI_ZoomMap` | `0x1c376a` `ZoomMap` | toggles the zoom flag, resizes/repositions the map window. |
| `001c3772` | `UI_ShowSmallMap` | `0x1c37fe` `ShowSmal` | moves, sizes and shows the small-map window. |

Batch-4 apply result: `ApplyLedger` reported `applied=75 missing=0`;
`ExportDecomp` exported **874** functions with 16 failures. The export count is
one higher than batch 3 because `0x121bca` was an unlisted function created by
the ledger; `0x143744` remains a decompiler failure. Ledger names are unique
and none starts with `FUN_`, `thunk_FUN_`, `LAB_` or `DAT_`. The thunk-alias
note from batch 3 still applies: a name can appear on both the function and its
jump-table thunk in `index.tsv`; that is not a collision.

Module gaps after batch 4: the event/disaster path, terrain generation,
tile-editing, bridge/tunnel placement, thing update/draw and the map zoom layer
are now mapped. Known gaps for batch 5: `0x154f90` (`DirtyClo`, repeatedly
called by `Tile_Demolish`), the three disaster starters `0x122778`/`0x1224ae`/
`0x122222`, and the AddRoadB/AddRailB/AddWireB wrappers at `0x1d0004`/`0x1d002c`/
`0x1d0054`. The second `CompGame` at `0x1438c8` and the empty save paths remain
unresolved.

### Batch 5: the 100-name gate, sound included

The ledger is now 100 rows (86 confirmed, 14 hypothesis), so the plan's
100-name gate is reached. Batch 5 named 25 more and filled the batch-4 gaps:
the dirty-rect helper, the three disaster starters, the three bridge wrappers
and a 10-function sound layer.

| address | name | slot | evidence |
|---|---|---|---|
| `00154f90` | `UI_ExpandDirtyRect` | `0x155002` `DirtyClo` | expands `DAT_0000e4ba/e4be/e4c0` from tile screen extents in `DAT_0000bbc4`; called by `Tile_Demolish`. |
| `00122778` | `Sim_StartFire` | `0x122864` `StartFir` | ring search for an unoccupied tile >5, then fire placement `0x123c16`; called by `Sim_StartDisaster`. |
| `001224ae` | `Sim_StartRiot` | `0x1225f2` `StartRio` | ring search over bands 0x1d-0x2b/0x3f-0x46/0x4b-0x4c/0x5d-0x60, writes tile `0xfd`; called by `Sim_StartDisaster`. |
| `00122222` | `Sim_StartMassDisaster` | `0x1222a8` `StartMas` | loops `(DAT_0000f042/10000)+5` times and calls `Sim_StartRiot` at offsets -0x10..+0xf. |
| `001d0004` | `Tile_AddRoadBridge` | `0x1d0024` `AddRoadB` | only calls `Tile_AddBridge(param_1)`; no type argument, so hypothesis. |
| `001d002c` | `Tile_AddRailBridge` | `0x1d004c` `AddRailB` | only calls `Tile_AddBridge(param_1)`; hypothesis. |
| `001d0054` | `Tile_AddWireBridge` | `0x1d0074` `AddWireB` | only calls `Tile_AddBridge(param_1)`; hypothesis. |
| `0019094a` | `Sound_Init` | none | resets sound globals and allocates the voice tables; `Sound_Shutdown` is called only on the allocation-failure path. |
| `00190b04` | `Sound_Shutdown` | none | sends `SoundDispatch` 0xA800 stop commands and disposes the sound buffers. |
| `001907ac` | `Sound_ProcessMIDIEvent` | none | parses MIDI note/controller events and queues voices via `0x190666`/`0x1906be`. |
| `001905dc` | `Sound_UpdateEffects` | none | expires and plays the 0x32 queued voices in `DAT_0000fe34`/`fe38`. |
| `00191440` | `Sound_DispatchCommand` | none | dispatches sound command numbers to the init/play/volume/song helpers. |
| `001910aa` | `Sound_StartMusic` | none | calls `Sound_Init`, sends SoundDispatch command `0x19` with a resource id and sets `DAT_0000fe6a=100`. |
| `00192cec` | `Sound_PlaySong` | none | selects a song resource via `0x191f14` and plays it through `0x1927a8`/`0x192146`. |
| `00192d5c` | `Sound_StopSong` | none | stops the current song and clears its playing flag. |
| `00160298` | `Sound_PlayGameSong` | `0x160330` `GameSong` | checks free memory and calls `Sound_DispatchCommand` with the song id. |
| `00160338` | `Sound_PlayGameMusic` | `0x160360` `GameSoun` | checks free memory and calls `Sound_PlaySong`. |
| `00180cee` | `Sim_PutChurch` | `0x180e4a` `PutChurc` | places a 2x2 church footprint and sets `f548`/`f54c`/`ed68`. |
| `0018161e` | `Sim_BreakBuilding` | `0x18170a` `BreakBui` | converts a building to rubble variant `0x10004` with orientation handling. |
| `00181800` | `Sim_AddStructure` | `0x182142` `AddStruc` | reads `f348` flags, writes `f548`/`f54c`/`ed68` while adding structure tiles. |
| `001c43e6` | `UI_DrawStatus` | `0x1c4644` `DrawStat` | draws the status window picture/text with `GetPicture`/`DrawString`. |
| `001d6338` | `Tile_GetBestDirection` | `0x1d638a` `GetBestD` | returns the dominant 4-way direction from a coordinate delta. |
| `001d6392` | `Tile_GetNextBestDirection` | `0x1d6402` `NextBest` | returns the next-best direction with tie handling. |
| `00134ec4` | `UI_DrawDollar` | `0x134ee2` `DrawDoll` | formats via `UI_CashToString` and draws with `DrawString`. |
| `00134f14` | `UI_CashToString` | `0x134fb8` `CashToSt` | formats a signed integer as `$` with thousands separators. |

Sound-layer mapping: CODE 9 owns the subsystem (`Sound_Init`, `Sound_Shutdown`,
`Sound_ProcessMIDIEvent`, `Sound_UpdateEffects`, `Sound_DispatchCommand`,
`Sound_StartMusic`, `Sound_PlaySong`, `Sound_StopSong`); the game wrappers in
CODE 6 are `Sound_PlayGameSong` (`GameSong`) and `Sound_PlayGameMusic`
(`GameSoun`). `Sound_Init` calls `Sound_Shutdown` only on the allocation-failure
path; the normal path calls `0x190758`. The no-slot sound names are
`hypothesis` because they are role-level: trap words, globals and call sites,
without an epilogue slot. More generally, a function with no independent name
slot or other corroboration stays `hypothesis` even when it has an exported
body and traps; that is why the eight CODE 9 sound functions are hypotheses
despite rich bodies.

The batch-4 corrections are in `00a7837`: `File_ReadChunk` is now a
hypothesis with the same evidence class as `File_LoadCity`; `Tile_AddBridge`/
`Tile_AddTunnel` cite `f748`/`f348`/`f948` correctly; `Sim_GrowBuilding` is
growth-only; `Sim_MakeRiver` is nine tiles wide; `Sim_SmoothTerrain` has one
copy pass and one averaging pass; `File_LoadGame`'s `0x104a2` is a thunk alias
of `UI_StartDialog`; `UI_LoadGameDialog` was renamed to `UI_StartDialog`; and
the plan's `0x143744` slot is annotated with the descriptive `File_ReadChunk`.

Batch-5 apply result: `ApplyLedger` reported `applied=100 missing=0`;
`ExportDecomp` exported **874** functions with 16 failures. The ledger has 100
sorted, unique names; none starts with `FUN_`, `thunk_FUN_`, `LAB_` or `DAT_`.
Remaining gaps: the second `CompGame` at `0x1438c8`, the empty save paths, and
deeper sound internals such as `0x1916ce`, `0x191900`/`0x191934`, `0x192dc4`,
`0x192f7a` and `0x193008`, which need per-call evidence before naming.

## End form

**Decision:** the end form for this engagement is the **annotated
decompilation**: the flat-image pipeline, the MacTrap Ghidra language, the
100-function ledger, and the exported C under `work/decomp` (not committed). A
source port or mechanical lift is explicitly **deferred**, not started.

**Rationale:** the decompiler output is usable and trap-preserving; the
100-name ledger already covers the event/menu/dialog, start-up/window,
simulation/terrain, tile editing, file loading, thing update/draw, map zoom, and
sound layers; the runtime run validates the hot paths; the 16 decompiler
failures and duplicate-slot gaps are known and bounded.

**Coverage numbers:** 874 exported functions, 16 failures, 100 ledger rows
(86 confirmed / 14 hypothesis), 105 tests, 17,220 runtime dispatches mapped
17,038/17,220.

**What a port would need:** a Toolbox substitute layer (QuickDraw,
Window/Menu/Dialog, Resource Manager, Sound, File Manager) or a static
recompilation approach; `tools/cityfile.py` and the ledger provide the data and
function map; the 16 failed exports and duplicate-slot functions must be
resolved first.

**Next steps if work resumes:** name the remaining duplicate slots and deeper
sound internals, resolve the 16 failures, and continue the ledger in module
order.

**Known gaps:** sound is barely exercised at runtime; the duplicate `CompGame`
at `0x1438c8` remains unnamed; the save paths (`SaveDial`/`SaveGame`) are empty;
16 decompiler failures remain; and the 238 A4 CREL entries plus 597 DREL words
are unapplied by design because the flat image has no A4 pool or `DATA_0`
image.

## Inferences
- The epilogue name slot is a whole-binary convention, not only CODE 4. The
  decode-driven scanner (`tools/name_slots.py`, `reports/name_slots.tsv`) finds
  530 candidates in every CODE resource except CODE 0: 527 map to a function
  (473 index, 54 inferred) and 3 are rejected. Treat every proposed name as a
  `hypothesis` until code evidence (traps, constants, call relationships) agrees.

## Unknowns
- Runtime trap `$A807 SndNewChannel` (1 dispatch, guest PC `$0031B67C`) is absent
  from every extracted resource: a byte search of all 448 files finds `A8 07`
  only inside a 4-byte operand in the MIDI driver
  (`MDRV_11_MIDI Synth 3.26 7_15_93.bin`), never as an instruction. It is also
  absent from both static censuses. Its PC lies in the runtime trap-stub/patch
  region `0x31B53C`-`0x31F086` (23 distinct PCs, 121 dispatches); the best-fitting
  CODE segment explains only 2 of those 23, and the region holds single two-byte
  A-line instructions (`A04A`, `A064`, `A029`, `A055`, `A746`, `A800`, `A807`),
  i.e. emulator trap-table machinery, not compiled code. Do not inspect "the
  disassembly around the Sound Manager calls" at this address. The static sound
  entry to study is `SoundDispatch` (`0xA800`, seven sites, four dispatches
  across three PCs).
- Runtime trap `$A9F0 LoadSeg` (9 dispatches, PCs `$0045602A`-`$004567D2`) is
  also absent from both censuses, but by construction: the vendored scanner
  consumes `3F3C <seg> A9F0` jump-table entries as load stubs
  (`tools/vendor/scan_traps.py`), and the runtime PCs are in the segment-loader
  range rather than the app's CODE resources. This is not evidence of missing
  game code, but the loader itself remains outside the census.

## Win32 MFC survey (2026-12-09, Task 2)

All addresses below are virtual addresses in the preferred image base
`0x400000`. The survey is reproducible with
`ghidra_scripts/SurveyWin32Mfc.java`; its output is
`reports/win32_functions.tsv`. The ledger separates two dimensions:
`status` records behavioural confidence (`confirmed` when two signals agree),
while `name_source` records whether the displayed name is `binary` (from a
`CRuntimeClass`, message map or other binary structure) or `reconstructed` (a
clean-room C++ name inferred from behaviour).

### Observations

- Project and import. `analyzeHeadless` imported `work/win95/simdemo.exe` as
  `PeLoader` / `x86:LE:32:default:windows` into
  `work/ghidra/win32/SimcityWin32` at base `0x400000`; analysis took 98 s. The
  image is PE32 i386 GUI with sections `.text` `0x401000`, `.rdata` `0x4BB000`,
  `.data` `0x4CE000`, `.idata` `0x4D7000`, `.rsrc` `0x4DB000`, `.reloc`
  `0x526000`. The entry point is CRT `mainCRTStartup` at `0x47C01B`, which calls
  `WinMain` `FUN_00493E40`.
- `CRuntimeClass` layout. The 24-byte release layout from the plan fits all 77
  detected records exactly: `+0x00` name pointer, `+0x04` object size, `+0x08`
  schema (`0` or `0xFFFF`), `+0x0C` create-object pointer (0 or `.text`),
  `+0x10` base-class pointer, `+0x14` next-class pointer. `m_pNextClass` is 0 in
  every record; the apparent seventh field at `+0x18` is the first field of the
  next adjacent record (for example `CSimcityDoc` at `0x4CE568` is immediately
  followed by `CSimGraphData` at `0x4CE580`). No 28-byte variant is needed.
- Class hierarchy (confirmed by name pointer + base pointer + object size):

  | CRuntimeClass | class | base |
  |---|---|---|
  | `0x4CE010` | `CMainFrame` | `CMDIFrameWnd` (`0x4D2AC0`) |
  | `0x4CE568` | `CSimcityDoc` | `CDocument` (`0x4D3168`) |
  | `0x4CE580` | `CSimGraphData` | `CDocument` |
  | `0x4CE6D8` | `CSimcityView` | `CView` (`0x4D2A48`), not `CScrollView` |
  | `0x4CE8B8` | `CEngine` | `CDocument` |
  | `0x4CEEC0` | `CMyToolBar` | `CControlBar` |
  | `0x4D27D8` | `CGameDialog` | `CDialog` |
  | `0x4D2820` | `CMyMDIChildWnd` | `CMDIChildWnd` (`0x4D2AD8`) |
  | `0x4D2AC0` | `CMDIFrameWnd` | `CFrameWnd` (`0x4D2A30`) |
  | `0x4D2A30` | `CFrameWnd` | `CWnd` |
  | `0x4D2A48` | `CView` | `CWnd` |
  | `0x4D3168` | `CDocument` | `CCmdTarget` (`0x4D2BF0`) |
  | `0x4D2BF0` | `CCmdTarget` | `CObject` (`0x4D2B28`) |
  | `0x4D34F0` | `CWinApp` | `CWinThread` (`0x4D3518`) |

  The survey found 77 class records in total, including the MFC library classes
  (`CObject`, `CCmdTarget`, `CWnd`, `CDC`, `CFile`, exception classes and the
  Win95 common-control wrappers).
- SDI versus MDI: **MDI is confirmed.** `CMainFrame` bases `CMDIFrameWnd`, and
  `CSimcityApp::InitInstance` at `0x476077` constructs two `CMultiDocTemplate`
  objects (`FUN_004986AA`) with the class triple `CSimcityDoc` /
  `CMyMDIChildWnd` / `CSimcityView` and resource IDs 3 and `0x4D`, registers
  both, then creates the main frame through the `CWnd` vtable (`LoadFrame`-like
  call with flags `0xCF8000`), `ShowWindow`, `UpdateWindow`, and
  `DragAcceptFiles`. `CMyMDIChildWnd` itself bases `CMDIChildWnd`.
- App object and `InitInstance`. The `CWinApp`-derived object is the global at
  `0x4B6A70` (BSS). Static init at `0x47606B` loads that address into `ECX` and
  jumps to the constructor `CSimcityApp::CSimcityApp` at `0x475B4C`; the
  constructor writes vtable `0x4C68F8` (reference from `0x475C06`). `AfxWinMain`
  (`FUN_00493E40`) reads the app pointer from `DAT_004B8800` and calls vtable
  slot `+0x30`; the slot resolves through thunk `0x401672` to `0x476077`.
  There is no `CRuntimeClass` record or name string for the app class, so the
  name `CSimcityApp` is inferred from the two sibling classes, not read from the
  binary.
- Message maps. `AFX_MSGMAP` is 8 bytes and `AFX_MSGMAP_ENTRY` is 24 bytes, as
  specified. `GetRuntimeClass` and `GetMessageMap` are adjacent
  `MOV EAX,imm32; RET` stubs, which makes the class-to-map correlation
  mechanical. Confirmed maps emitted for their classes: `CMainFrame`
  `0x4BB000` (32 entries), `CSimcityDoc` `0x4BB798` (53), `CSimcityView`
  `0x4BC210` (95), `CGameDialog` `0x4C58F0` (14), `CMyMDIChildWnd` `0x4C5C48`
  (2), plus the app map `CSimcityApp` `0x4C6590` (18, stub `0x475B46`). The
  survey detected 64 maps in total. The `CSimcityView` map uses
  `nCode = 0xFFFFFFFF` on its `ON_COMMAND`-style entries, so a scanner must not
  reject that sentinel.
- Loaders.
  - `.sc2`: `FUN_00427284` (`CityFile::Open` candidate) opens the path through
    the MFC `CFile` wrapper (`0x491301` -> `CreateFileA` `IAT 0x4D7A60`) and
    calls `FUN_004273D9`, which reads 4-byte chunk IDs and lengths and compares
    them with `CNAM` (`0x4CF1F4`), `ALTM` (`0x4CF28C`), `XTER` (`0x4CF284`) and
    the other map chunks. `FUN_00427F9B` reads the file header and compares it
    with `FORM` (`0x4CF10C`) and `SCDH` (`0x4CF104`). `FUN_00426A53` is the
    handler for command `0x8021` in the app message map `0x4C6590` (stub
    `0x475B46`); it references `democity.sc2` (`0x4CF1E4`) and the
    `PATHS`/`CITIES` path components and calls `FUN_00427284`. It writes
    `this+0x320`, `this+0x32C` and `this+0x334`, beyond the 100-byte
    `CSimcityDoc` object, so it is not a `CSimcityDoc` method; the ledger names
    it `CSimcityApp::LoadDemoCity` and keeps it `hypothesis` because the command
    name is uncertain.
  - `.DAT`: `FUN_004297EE` selects from the CString array at
    `0x4B2D60 + 0xC*bank`, initialized with `large.dat` (`0x4D1E9C`),
    `smallmed.dat` (`0x4D1E8C`) and `special.dat` (`0x4D1E7C`), opens the
    selected file through `CFile`, reads a 16-bit sprite count then
    `count * 10` bytes of records, and builds the index at `0x4CF2D0` plus the
    decoded record table at `0x4B3DB8`.
  - `TEXT_USA`: `FUN_004248BA` references `TEXT_` (`0x4CF138`), `DATA_`
    (`0x4CF148`) and `PATHS` (`0x4CE3A8`), opens the `.DAT`/`.IDX` pair and
    scans 8-byte index records for a requested text ID. `FUN_004785A5` reads the
    `LOCALIZE`/`LANGUAGE` setting and defaults it to `USA` (`0x4D29F4`); the
    exact suffix construction and text-ID semantics are left for Task 7.
- Rendering.
  - `CSimcityView::OnDraw` at `0x40ADB6` is the view vtable slot `+0x9C`
    (vtable `0x4BCD18`), calls the CDib blit helper `0x466C74`, and then
    `PatBlt` for the remaining area. `CSimcityView` bases `CView`, not
    `CScrollView`.
  - `MapRenderer::DrawMap` candidate `FUN_00429D26` walks the two 128x128 map
    planes `XTER` (`0x4B2DF0`) and `XBLD` (`0x4B50F0`), decodes sprites from
    the `0x4B3DB8` table, and calls the sprite/terrain helpers. The C++ name is
    reconstructed; the role is inferred from the map planes and the render
    loops.
  - `CDib` methods confirmed by imports and body: `InitPalette` `0x464C83`
    (`CreatePalette`, `GetDeviceCaps`), `Create` `0x46545B`
    (`CreateDIBSection`, `GetPaletteEntries`, 8-bpp `BITMAPINFO` whose height
    is `this+0x18 * heightScale`; the DIB is top-down only when
    `this+0x18 == -1`), `Create(BITMAPINFO*)` `0x465302`, `Blit` `0x466CAE`
    and `BlitFull` `0x466E06` (`BitBlt`, palette selection), and `LoadBMP`
    `0x465921` (`_lopen`/`_lread`/`_llseek`).
- Tooling. The script reports 77 `CRuntimeClass` records, 64 `AFX_MSGMAP`
  records and 228 `MOV EAX,imm32; RET` stubs, and writes 100 ledger rows
  (97 `confirmed`, 3 `hypothesis`; 83 `name_source=binary`, 17
  `name_source=reconstructed`). `checkCall` resolves `JMP` thunks, so calls
  such as `CityFile::Open` -> `CityFile::Load` are verified through
  `0x40263F`. It re-validates every landmark function against at least two
  signals and downgrades the row to `hypothesis` when a check fails; the
  current hypothesis rows are `CSimcityApp` (class name not in the binary),
  `CSimcityApp::LoadDemoCity` (command name uncertain) and
  `MapRenderer::DrawMap` (reconstructed name).

### Inferences

- M0 should scaffold `CMainFrame` as `CMDIFrameWnd`, not `CFrameWnd`, and use
  two `CMultiDocTemplate` instances with `CSimcityDoc` / `CMyMDIChildWnd` /
  `CSimcityView`, matching the original resource IDs 3 and `0x4D`.
- `CSimcityView` is a plain `CView`; the MDI child frame
  (`CMyMDIChildWnd`) is separate. Scroll/zoom state is therefore manual in the
  view, not inherited from `CScrollView`.
- The Win95 city parser is the same big-endian `FORM`/`SCDH` walker used by the
  Mac/DOS parser, with the added `CNAM` branch; `DEMOCITY.SC2` in this build is
  67,514 bytes, starts with `FORM` + length, then `SCDH`, and has `CNAM` at
  offset 12.
- `CDib` is the rendering seam to port: 8-bit top-down DIB, palette from the
  application palette object, `BitBlt` SRCCOPY, and a separate `PatBlt` fill for
  the area outside the map.

### Unknowns

- The literal class name `CSimcityApp` is absent from the binary; no
  `CRuntimeClass` or printable name string exists for it. The object, vtable and
  `InitInstance` are proven, but the name remains an inference.
- `FUN_00426A53` (`CSimcityApp::LoadDemoCity`) is identified by the app message
  map entry `0x8021`, but the exact command name and the lifetime of the
  `this+0x320`/`this+0x32C`/`this+0x334` fields are not proven; keep the row
  `hypothesis` until a resource ID or menu command names it.
- `MapRenderer::DrawMap` and the `CDib` method names are clean-room C++ names,
  not binary symbols; only their addresses and behavior are proven.
- `PAL_MSTR` / `PAL_MAC` / `PAL_LOAD` do not occur as literal strings. Palette
  loading probably goes through `CDib::LoadBMP` with a path assembled at
  runtime, or through the `.rsrc` palette resource; Task 6 confirmed the
  `PAL_MSTR.BMP` file layout and implemented a strict 8-bit BMP loader, but the
  binary's exact palette-load path remains unattributed.
- `nCode = 0xFFFFFFFF` in `AFX_MSGMAP_ENTRY` is accepted as a sentinel but its
  exact MFC 3.x meaning was not investigated.

### Win32 shell and build (Task 3, 2026-12-09)

- Launch evidence. A programmatic check launched both Debug and Release
  `simcity2000.exe`, waited 3 seconds, confirmed the process was alive with a
  visible top-level window titled `SimCity 2000`, then sent `WM_CLOSE`; both
  exited with code 0. The frame is intentionally empty until Task 4 supplies the
  original resources and menus. This is not visual sign-off: a human should
  confirm the window.
- Win95 fidelity. The build preserves source/ANSI/string-model fidelity with the
  original (Win32 x86, MBCS, static MFC, static CRT); the rebuilt executable
  links the installed modern MFC 14.5 and is not intended to run on Windows 95.
- CMake scope. `CMAKE_MFC_FLAG` and `_MBCS` are set only in
  `simcity2000/app/CMakeLists.txt`; the test harness pins its own static CRT
  locally and does not enable MFC. `simcity2000_tests` and future `sim/`,
  `data/`, `render/` targets therefore cannot inherit static MFC. The generated
  app project emits `<UseOfMfc>Static</UseOfMfc>` and the tests project has no
  `UseOfMfc`.
- Temporary MDI workaround. `CMainFrame::OnCreateClient` bypasses the default
  Window-menu lookup until Task 4 provides the original menu resources; Task 9
  must remove it and verify `m_hMenuWindow`, the MDI child list, and menu
  updates.

### Sprite banks and master palette (Task 6, 2026-12-09)

- Bank index (observation). `SpriteBank::Load` (`0x004297EE`) reads a
  big-endian `uint16` sprite count and then `count` 10-byte records. The record
  is `(id u16, data offset u32, height u16, width u16)`. The task brief's
  earlier reading `(id u16, flags u16, offset u32, width u16, height u16)` is
  wrong twice: that layout is 12 bytes, and the two 16-bit fields are height
  then width, not width then height. The Mac `SPRT` records are the same 10
  bytes but end in the opposite order, `(shape id:2, data offset:4, width:2,
  height:2)`; do not copy one reader's field order into the other. The
  decompiled Win32 loader copies the 8 bytes at record `+2` into an 8-byte
  table entry at global `0x004B3DB8` indexed by sprite ID, and later reads
  `{pixel pointer, height, width}` from `+0/+4/+6`. Cross-check:
  `0x0042EE48` subtracts table `+4` from a vertical isometric coordinate and
  `+6` from a horizontal one. The three demo banks validate the layout:
  `LARGE.DAT` 501 records at data offset 5,012, `SMALLMED.DAT` 904 at 9,044,
  and `SPECIAL.DAT` 50 at 504 (two bytes past its 502-byte index).
- Decoder (observation). The pixel decoder is `0x00471F56` (and its clipped and
  mirrored variants `0x00472007`, `0x0047208C`, `0x004721D8`, `0x0047232C`,
  `0x004723DC`, dispatched by `0x00471B67`). The stream is a sequence of
  `(count u8, command u8)` pairs: command 0 is a no-op, 1 advances one row,
  2 ends the sprite, 3 skips `count` transparent pixels, and 4 copies `count`
  literal palette indices with the source payload padded to an even length.
  The encoder starts one row above the sprite, so the first command 1 selects
  row 0; decoding with an initial row of -1 makes every record in all three
  banks fit exactly `width x height`, with the final `(0,2)` pair as the end
  marker and no trailing bytes.
- Transparency (observation). Transparency is positional, not an index rule:
  skipped pixels are never written, while literal bytes are written even when
  they are zero (41,678 of 493,670 literal pixels in `LARGE.DAT` are zero), so
  index 0 is a real palette colour. The loader therefore returns a per-pixel
  opacity mask alongside the indexed pixels.
- Duplicate IDs (observation). `LARGE.DAT` repeats IDs 1204 and 1183 and
  `SMALLMED.DAT` repeats 334, 335, 834, 835 and 6 with different spans; the
  original table overwrites by ID, so `SpriteBankResult::Find` returns the last
  record in index order while `sprites` preserves every record.
- Validation (observation). Across the three demo banks every record decodes
  with no unknown command and the stored span equals the consumed bytes
  exactly: 501/904/50 records; first sprites `LARGE` id 1256 32x17,
  `SMALLMED` id 14 8x5, `SPECIAL` id 701 64x42. The first decoded pixels are
  zero only because the top-left corner is transparent; opaque counts are
  288/544, 24/40 and 1,440/2,688.
- Palette (observation). `PAL_MSTR.BMP` is a 101x101 uncompressed 8-bit BMP
  with `biClrUsed = 256`, palette offset 54, pixel offset 1,078 and a complete
  10,504-byte pixel area. Entry 0 is `(0,0,0)`, entry 1 `(128,0,0)`, entry 50
  `(211,207,59)` and entry 255 `(255,255,255)`. The loader rejects missing
  files, non-`BM` files, non-8-bit BMPs, partial palettes and truncated
  palette/pixel data. The in-memory `Rgb` entries keep PALETTEENTRY order
  `(r,g,b,reserved)` for `CreatePalette`; `PaletteResult::ToRgbQuad()` converts
  them to the `(b,g,r,reserved)` byte order of Win32 `RGBQUAD` for
  `BITMAPINFO`, so Task 8 must not feed `Rgb` directly into a DIB palette.

- Remaining uncertainty (Task 6). Command 0 is ignored regardless of its
  count by both `0x00471F56` and the reconstructed loader, but every demo
  occurrence has count 0, so a non-zero-count meaning is untested. The binary
  treats any command other than 0/1/3/4 as an end marker (the `if (bVar2 != 4)
  break` path accepts 2 and silently accepts 5+), while the loader deliberately
  accepts 2 as the end marker and rejects >=5 as malformed; a future bank that
  uses another command would need this relaxed or re-verified. The binary's
  exact palette-load call path is still unattributed (`PAL_MSTR` is not a
  literal string); `CDib::LoadBMP` remains a hypothesis, although the
  `PAL_MSTR.BMP` file layout itself is confirmed.

### Renderer (Task 8 complete, 2026-12-10)

- Implemented the first Task 8 slice: an MFC-free top-down 8-bit GDI DIB and
  a clipped decoded-sprite blitter. The DIB owns its bitmap/DC, restores the
  previous selected object before deletion, and preserves its previous surface
  if recreation fails. Row strides are DWORD-aligned. CPU pixels use the
  loader's positional opacity mask, so literal index zero remains opaque.
  Sprite mirroring happens in source coordinates after destination clipping.
- Win32 API contract: negative `biHeight` selects top-down RGB storage and the
  8-bit color table contains RGBQUAD entries, per Microsoft's
  [BITMAPINFOHEADER documentation](https://learn.microsoft.com/en-us/windows/win32/api/wingdi/ns-wingdi-bitmapinfoheader).
  The DIB uses `DIB_RGB_COLORS` and flushes GDI after `BitBlt` so the caller
  can immediately write source pixels again, following the synchronization
  requirement in [CreateDIBSection](https://learn.microsoft.com/en-us/windows/win32/api/wingdi/nf-wingdi-createdibsection).
- Binary evidence (Ghidra, not REA): the pre-existing `DecompileAt.java` helper
  successfully extracted `0x004303B7`, `0x00431120`, and `0x0042EE48` from the
  existing read-only `SimcityWin32` project. Output is under git-ignored
  `work/win32_decomp/`; `work/renderer_decompile.log` records the run. The first
  sandboxed launcher produced no output and was stopped; rerunning with the
  installed JDK explicitly selected and elevated filesystem access succeeded.
- Projection (observation): `0x0042FC8C` traverses constant-coordinate-sum
  diagonals back to front, beginning `(0,0)`, then `(0,1)`, `(1,0)`; large
  spacing is `(x-y)*16` horizontally and `(x+y)*8` vertically before elevation.
  `0x00430FC2` follows the same traversal at half spacing, 8 and 4. The tile
  routines are `0x004303B7` (large) and `0x00431120` (medium). These observations
  describe the default orientation only; rotated array addressing is not yet
  attributed.
- Terrain/elevation (observation): those tile routines use `ALTM & 0x1f` when
  `XTER < 0x10`, otherwise `(ALTM & 0x3e0) >> 5`; elevation subtracts 12 pixels
  per level at large zoom and 6 at medium zoom. Terrain sprite IDs are a u16
  lookup from `0x004CF4B0` plus 1000/500, with top-left y equal to the projected
  baseline minus the selected sprite height. `0x0042EE48` is a separate path
  with more overlay/underground state; do not assume it is the normal map
  renderer simply because it also computes an isometric position.
- Dispatch/zoom (observation): `0x0042D4E5` sets up the render buffer and clipping
  state and dispatches normal above-ground rendering to `0x00431D76` (small),
  `0x00430FC2` (medium), or `0x0042FC8C` (large) from view offset `+0x140`.
  Small uses `0x00431EC7` per tile, spacing 4/2, elevation step 3 and sprite base
  0. Medium uses 8/4, step 6, base 500; large uses 16/8, step 12, base 1000.
- Anchors/indexing (observation): dispatch sets `0x004B0918` from the u16 table
  at `0x004C3F00`, indexed by orientation `0x004B202C`. That orientation is
  initialized to zero by `0x00429038` and loaded from MISC word 2 by
  `0x0042812B`. The mask table begins `0x80,0x10,0x20,0x40`; default orientation
  therefore emits multi-tile sprites only at `XZON & 0x80` anchors. `XBIT & 2`
  mirrors transport and building sprites. Large building baseline adjustment is
  `sprite.width/4 - tileHalfHeight`. The file planes are addressed as
  `x*128+y`, matching the original pointer-to-column layout. Corrected earlier
  candidate-ledger evidence: plane `0x004B2B58` is XTER; `0x004B2DF0` is XZON.
- Terrain/transport (observation): the terrain lookup at `0x004CF4B0` selects
  slope/surface IDs 256..290 before zoom base addition. Bare flat zones use
  `290+zone+base`. Front edges stack sprite `269+base` for ground and
  `284+base` for water. Building IDs 1..28 draw over terrain/zone; ordinary
  transport 29..111 uses `building+base`, with a one-elevation-step correction
  on slope 13. The small routine only redraws terrain under such transport on
  slope 13. IDs 97..107 emit at their corner anchor and add half-height to the
  baseline; medium/large first draw four neighboring terrain sprites, while
  small uses the ground included in its transport sprite.
- Supplemental bank (observation): `0x004243E4` calls the bank loader three
  times. Inspection of SPECIAL's index confirms IDs 573..607, 698..707 and
  751..755, filling all the medium building IDs omitted from SMALLMED. The
  first demo-city run failed on missing ID 595, identifying the incomplete
  asset set rather than a need for a guessed fallback. `MapRenderer` now loads
  the supplemental table before the selected primary bank, preserving
  last-wins primary precedence and lifetime only for the duration of a call.
- Implementation: `MapRenderer` handles normal above-ground rendering in the
  default orientation. Projection uses 64-bit arithmetic; sprites are clipped
  before narrowing to the blitter's integer API. Invalid zoom/terrain, uncreated
  targets, malformed banks/sprites, missing required IDs, and transport
  footprints crossing map bounds return error strings. Failed draws may leave
  a partial frame, as documented by the API. Rotation, underground/overlays,
  traffic/power markers, moving objects, and animation remain M2 work; the MFC
  window integration remains Task 9.
- Verification: `Render` failed against the initial stubs, then all five CTest
  suites passed in both Debug and Release. The GDI round trip checks actual
  colors and orientation through a 32-bit destination; the sprite test checks
  all visible pixels and row padding across clipped/mirrored placements.
  `MapRenderer` tests also failed against the stubs before implementation. Seven
  cases now cover projection/packed elevations, three zooms, terrain/zones,
  same- and different-diagonal occlusion, transport mirroring, anchor exclusion,
  four underlays, special-bank fallback/precedence, small transport ground,
  exposed dirt/water walls, extreme pan coordinates, invalid inputs, and the
  real demo. At 1024×768 small/medium/large frames contain 276,344 / 551,146 /
  769,205 non-background pixels and >16 colors; translating the viewport by
  (17,11) preserves every overlapping pixel. All six CTest suites pass in both
  Debug and Release, and both complete builds succeed. Independent review
  found no concrete implementation defect; the transport/bank proof gap it
  raised is addressed by focused synthetic tests. No new original assets or
  decompiled C are included in source changes.
- Local visual verification: previews at `work/demo_zoom_{0,1,2}.png` were
  inspected for terrain, water, city structures and clipping. To regenerate
  inspection images, set `SC2K_RENDER_OUTPUT_DIR` to an existing git-ignored
  directory and run `build/bin/Debug/simcity2000_tests.exe map`; the test writes
  RGB PPMs. An explicit `SC2K_DEMO_DIR` environment variable overrides the
  configured test asset directory; a configured-but-missing asset fails the
  test instead of skipping it. Original-versus-reconstruction runtime parity
  remains Task 10, not established by these offscreen checks.

### MFC integration (Task 9 complete, 2026-12-10)

- Ownership: `CSimcityApp` loads the palette, LARGE/SMALLMED/SPECIAL banks and
  TEXT_USA pair once, from `GetModuleFileNameW`'s directory plus `data_files`.
  `CSimcityDoc::OnOpenDocument` owns the validated city; each `CSimcityView`
  owns a top-down DIB and independent navigation state. Resources remain
  generated at build time. Unsupported custom type 240/id 190 is preserved
  and identified through `OutputDebugString`, without rejecting startup.
- MDI: both recovered templates (3 and 77) use the recovered document/view
  classes and a separate `CMyMDIChildWnd`. The Task 3 `OnCreateClient` bypass
  is removed, restoring `CMDIFrameWnd::OnCreateClient`. `LoadFrame` sets up
  `m_hMenuDefault`; accelerator 2 is loaded explicitly after its unsuccessful
  implicit ID-3 lookup. The Windows popup has original Map command 32783,
  rather than a standard MFC Window command, and Newspaper sits between it
  and Help. `GetWindowMenuPopup` therefore finds that command instead of
  relying on menu position or standard MFC IDs. Actual child-list insertion
  and activation were verified through Windows -> 1/2 DEMOCITY.SC2.
- MFC API evidence: the installed MSVC 14.52.37025 `winmdi.cpp` implements
  the default creation path, Window-popup scan and `OnWindowNew`; `winfrm.cpp`
  shows `LoadFrame` retaining the menu and loading a same-ID accelerator.
  Microsoft's [CMDIFrameWnd reference](https://learn.microsoft.com/en-us/cpp/mfc/reference/cmdiframewnd-class?view=msvc-170)
  documents the frame/menu APIs, and its
  [CMultiDocTemplate reference](https://learn.microsoft.com/en-us/cpp/mfc/reference/cmultidoctemplate-class?view=msvc-170)
  documents binding document, child-frame and view runtime classes.
- Painting/input: normal `CView::OnDraw` renders into the cached DIB only
  when navigation or size changes, then blits to the paint DC. Each view
  starts centered at medium zoom. Arrows pan by 32 pixels (Shift: 128), Home
  recenters, middle drag pans, and wheel/+/- changes zoom. Zoom preserves the
  pointer/viewport-center anchor with 64-bit arithmetic and saturated origins.
  Mouse capture is released on button-up and cleared on capture loss. These
  are M0 usability choices, not a claim of original input/timing parity.
- Command routing: File -> Load City opens an SC2-filtered `CFileDialog`.
  Windows -> Map / Ctrl+M creates another frame over the current document.
  Original unsupported menu commands auto-disable. A focused UI regression
  check found Map still enabled with no document; `ON_UPDATE_COMMAND_UI` and
  a command guard now disable/no-op it, verified after closing the last view.
  File -> Exit and Ctrl+X retain MFC's normal app-exit handling.
- Failures: loader errors are formatted only in the MFC layer, naming the
  file and retaining structured chunk/offset details. Rendering errors post
  a deferred message, avoiding a modal dialog in `OnDraw`. A failure sets
  exit status 1 and closes after the message is acknowledged. The first
  missing-city test exposed an invisible modal owner during `InitInstance`;
  showing the frame before opening the city fixed it. Missing palette is also
  visible when failing before frame creation.
- Verification: the original empty-workspace startup was observed before
  integration. The navigation suite failed against stubs, then all seven CTest
  suites passed in Debug and Release, with both complete builds succeeding.
  Native desktop checks confirmed map appearance in both configurations,
  keyboard/wheel zoom, accelerated pan, resize/repaint, two MDI views and
  Windows-menu activation, empty-workspace menu enablement and the Load City
  picker. Debug File Exit and Release Ctrl+X returned 0. Missing DEMOCITY.SC2,
  invalid MISC RLE (chunk offset 0x34), and missing PAL_MSTR.BMP displayed clear
  messages and returned 1. Both runtime files were restored and matched their
  original SHA-256 hashes. Independent review found no actionable defect;
  physical middle-drag and GDI handle-count stress were not measured.
- Remaining gate: Task 10 owns the persistent launch-smoke CTest, comparison
  against the running original and M0 spec reconciliation. M1/M2 simulation,
  editing/dialogs, rotation and overlays remain unimplemented. Existing
  uncommitted decompiler helpers and `reports/decomp_failures.tsv` were not
  changed or included with Task 9.

### M0 verification and original comparison (Task 10 complete, 2026-12-10)

- Launch checks: `--smoke-test` follows actual MFC initialization, bank loading
  and city-template document/view creation, then renders that document into a
  640×480 DIB. It checks the view/child-frame types, seven original menus,
  16,384 visited tiles, drawn sprites and at least 16 colors before emitting
  `SC2K startup/render OK` and exiting 0. Failures emit stderr and exit 1.
  It does not exercise interactive WM_PAINT; Task 9's desktop checks cover that.
- `tools/smoke_win32_launch.py` launches from a different working directory,
  requires the marker and exit status, and bounds the child at ten seconds.
  Missing/corrupt-city cases copy EXE/runtime data into disposable temp
  directories, preserving the built runtime copy. The three launch cases are
  registered when SC2K_DEMO_DIR/Python are configured. With the seven existing
  suites, all ten tests pass in Debug and Release.
- Review/fix: MFC can call `AfxMessageBox` for document/frame creation failure
  (`docmulti.cpp`), bypassing app-local error formatting. Smoke mode overrides
  `CWinApp::DoMessageBox`, recording failure and returning Cancel without UI;
  normal mode delegates to MFC. Routing missing-city failure through MFC without
  the override timed out; adding the override made the same black-box check
  pass with exit 1. The positive smoke test also failed against the old EXE.
- Original setup: `0x0041ECC3` requires nonempty REGISTRATION/MAYOR NAME via
  `CWinApp::GetProfileString`; otherwise it shows the not-registered message.
  `0x00476077` selects registry company Maxis, and `0x004785A5`/`0x004789B2`
  resolve PATHS/HOME, DATA, GRAPHICS and other directories. The original profile
  at `HKCU\Software\Maxis\SimCity 2000 Win95 Demo` was exported, temporarily
  supplied with a comparison mayor/asset paths, and restored exactly after the
  original exited. Before/after exports matched. Local exports remain ignored;
  system display settings and original EXE bytes were unchanged. The original
  warned that non-256-color displays affect some animations; only static M0
  appearance was compared.
- Visual comparison: loaded the original DEMOCITY, paused it, expanded its
  frame and used its centering tool to inspect both city clusters. Terrain
  grid/slopes, exposed earth/water edges, shorelines, river, trees, buildings
  and bridges agree at M0 scope. File, Speed, Options, Disasters, Windows,
  Newspaper and Help match the extracted menu layout. Viewport origin/scale
  and UI chrome differ; this is not a pixel-aligned screenshot test. Tool/status
  panels, labels, traffic/animation and simulation remain M1/M2/M4 work.
- Parity correction: `0x004243E4` assigns map background `0x02001737`
  (PALETTERGB, RGB 55,23,0), exactly PAL_MSTR entry 130. `MapNavigation` now
  selects 130 instead of black; its new assertion failed first and then passed.
  The updated interactive Release frame was inspected with the brown background.
- Palette attribution is resolved: `0x00424F08` gets PATHS/GRAPHICS, appends
  the `pal_mstr.bmp` literal at `0x004CF164`, calls `CDib::LoadBMP` (`0x00465921`),
  then obtains palette objects from that DIB. This closes Task 6's uncertainty.
- Build/hygiene: complete Debug/Release builds pass. Dumpbin confirms PE32 x86
  and neither imports MFC/CRT DLLs. The original simdemo.exe SHA-256 remains
  `4AA2E3A2C11CEA2CEB0A2475042623BDCDDBBC631D4FC874BF51FADB4FD58FF0`.
  Tracked files contain no work/build assets, extracted resource payloads,
  original EXE or demo archive. Earlier uncommitted decompiler helpers and
  `reports/decomp_failures.tsv` edits remain untouched. All six M0 technical
  criteria are checked in the spec; human review remains the M1 entry gate.

### Text bank (Task 7, 2026-12-09)

- Index and lookup (observation). `TextBank::GetText` (`0x004248BA`) is the
  whole loader and lookup: it builds `TEXT_`/`DATA_` + `.IDX`/`.DAT` names from
  `PATHS`, opens the pair through MFC `CFile`, reads the whole `.IDX` into
  memory, and linearly scans 8-byte little-endian records `(id u32, data
  offset u32)`. There is no count, magic or header: `TEXT_USA.IDX` is 1,352
  bytes = 169 records. The scan stops at the first matching ID (`break` after
  assigning the offset); the demo IDs are unique, so first-vs-last is not
  observable there. IDs are not sorted (record 69 is id 1222, record 70 is id
  128), which rules out a binary search. The first records are id 500 -> 0,
  1000 -> 160, 1001 -> 363 and 1002 -> 511; all 169 offsets are strictly
  increasing.
- Text spans (observation). For record *i* the loader seeks to its offset and
  copies up to the next record's offset; the last record ends at
  `TEXT_USA.DAT` EOF. It does not search for a NUL. Only the `TEXT` branch
  appends one NUL after the span (the `DATA` branch does not). `TEXT_USA.DAT`
  is 42,974 bytes and has no terminator after ordinary texts: id 500 is 160
  bytes, ids 1001/1002 end with `\r\n`, and the last id 3003 ends at EOF. A few
  texts do contain embedded NUL bytes (ids 1102, 1314, 1511 and 1685; 27 bytes
  total), for example `DISPA\0\0\0\0\0\0\x02TCH` instead of `DISPATCH`. The
  reconstructed loader therefore preserves the exact span, including embedded
  NULs, rather than truncating at the first NUL.
- Encoding and ID range (observation). The text is byte-oriented MBCS/CP-1252:
  the only byte >= 0x80 is one `0xA8` in id 1012. IDs run from 128 to 3003.
  Unlike the Mac `TEXT` resources, this Win32 file contains no id 4444 or 4446;
  the M2 note that names those IDs refers to the Mac resource set, not the
  Win32 `TEXT_USA` pair. `DATA_USA.IDX`/`DATA_USA.DAT` use the same 8-byte
  record shape (6 records) but hold binary tables, not text, and remain out of
  scope.
- Validation (observation). `TEXT_USA.IDX` loads with 169 entries and
  `TEXT_USA.DAT` is 42,974 bytes. Golden checks assert the exact full text for
  ids 500, 1000, 1001 and 1002, the out-of-order id 128, and the absence of
  4444/9999. The loader rejects a missing/unreadable either file, an empty
  index, an index size that is not a multiple of 8, an empty data file, a
  record offset at or past data EOF, and offsets that are equal or decreasing.
# M1 Task 1: clock and independent random state (2026-12-10)

The user approved a core-first implementation after M0 sign-off. The MFC-free
`SimulationClock` loads big-endian MISC version `0x122`, base year (word 3),
elapsed steps (word 4), and speed (word 1019). `0042812B` supplies the field
mapping; read-only Ghidra output and the fixed-length loader loops confirm the
speed index. The demo contains base year 1950, steps 9610, speed 4: January
1982, phase 10. `0040EB0F` increments steps before a 25-way simulation dispatch;
the calendar uses 25 steps/month and 300/year. Date display `004091CB` adds the
base year to elapsed years.

Main-frame setup `00405FF3` requests a 200 ms timer through `00408074`.
Capstone at `00407D41` confirms Turtle/Llama/Cheetah divisors 4/2/1 and Swallow
every heartbeat. Pause raises a coalescing pending flag on the eighth beat but
the app dispatcher `004763A6` refuses simulation while paused. Ordinary speeds
clear the flag after a step; Swallow retains it for further idle work. The
core preserves this distinction without introducing wall-clock catch-up.

There are three independent random states: game LCG (`0046F4DD`, seed
`0046F4CB`), CRT LCG (`00479D15`, thread state), and feedback generator
(`0046F51F` and bit helpers, seed `0046F50D`). The feedback polynomial is
`0x1BF5`; seed zero remains zero. `tools/probe_win32_random.py` executes the
original x86 arithmetic under Unicorn with an emulated TLS pointer accessor;
its fixed output vectors are the independent test oracle. The tool requires
optional pefile/Unicorn packages; normal CMake/CTest does not.

The design and implementation plan are in `docs/superpowers/`. Tests cover
calendar boundaries, speed rates, paused pending work, coalescing, Swallow,
bad metadata preserving state, overflow refusal, all three random vectors,
invalid bounds and state resumption. A reviewer found a missing pause-gating
assertion; its new seven/eight-beat resume check was verified with a failing
mutation before restoring the correct code. Final Debug and Release builds
and all 11 CTests passed. This provides a deterministic foundation, not city
evolution: application scheduling and simulation passes remained unimplemented
at the end of Task 1. The following slice supplies live scheduling.

## M1 live clock integration (2026-12-10)

CSimcityDoc now owns its loaded SimulationClock. Main-frame SetTimer supplies
one 200 ms heartbeat to the active ready document; CSimcityApp::OnIdle first
finishes MFC cleanup and then consumes one step. Multiple map views share the
document clock, inactive documents stay frozen, and Swallow requests further
idle work only when a step actually succeeds. The original Pause/Turtle/Llama/
Cheetah/Swallow IDs route through the document; empty workspace controls are
disabled. Pause selects pause (it is not a toggle); selecting a speed resumes.

The document title shows the city label and date and updates on month changes.
Visible shared MDI frames refresh through CDocument::SetTitle. The installed
MFC source revealed that UpdateFrameCounts deliberately skips invisible views,
so the headless check explicitly exercises hidden frames' normal caption
refresh. Live UI verification confirmed automatic progression, Ctrl+P pause,
menu resume, Ctrl+M shared captions, and clean Ctrl+X shutdown without saving.

The existing bounded startup check now proves real queued timer delivery,
command/menu routing, idle counts 0..3, independent documents, shared views,
modal-loop coalescing across an idle opportunity, date captions, empty-workspace
handling and reload reset. Clock-invalid and INT_MAX/Swallow fixtures pass
through the actual loader. Independent review tightened modal/idle-count proof.
The real modal probe also exposed MFC's InitInstance self-check exit result:
ExitInstance read the last timer wParam (2). Smoke mode now reports its explicit
status after framework cleanup, with a failing-before/passing-after launch test.

Both complete builds and all 13 CTests pass in Debug and Release. Microsoft
framework sources and scope/limitations are linked in the live-clock design.
SetTimer uses the original fallback scheduling path; exact multimedia-timer
timing is not claimed. Raw MISC stays the loaded snapshot; growth, budget,
utilities, random call order, simulation dispatch and save writing are pending.

## M1-03: structural dispatch recovery (2026-12-10)

The full M1 plan was approved and execution began with the structural survey.
`reports/m1/schedule.md` records the phase order, caller/nested guards, state
bindings, unresolved worklist and M1-05 runtime-capture requirements;
`schedule-calls.tsv` accounts for all 48 root call sites and 30 distinct targets.

The original order is power at phase 1, combined statistics at phase 2,
16 interleaved residue-class tile scans at phases 3–18, traffic decay at 19,
water at 20, aggregation/support/history at 21, milestone/terminal conditions
at 22, view publication at 23 and advisory/random-event selection at 24.
Phase 0 includes budget/accounting and conditional newspaper paths before
clearing eight 32-bit scan accumulators. This is not a schedule of independent
passes that may be reordered by implementation convenience.

The ledger's old `00429D26` per-tile-redraw hypothesis was corrected: the
routine scans tile residues with stride four and changes model/counter state.
The phase-0 budget path consumes feedback randomness, and the last phase
updates advisory state before its random-event guard. UI deferral therefore
needs explicit compatibility effects/policy, now recorded in the approved plan.
The scenario countdown is a 16-bit decrement despite overlapping decompiler
globals. Two shared utility traversal helpers use a 512-slot ring that discards
the oldest coordinate on collision; detailed allocation remains domain research.

`SurveyWin32Schedule.java` ran read-only over 46 functions; all decompiled.
Every exported instruction matched the original PE: 9,233 instructions,
32,488 bytes. `probe_win32_dispatch.py` checked original dispatcher instructions
for 25 phases and 20 guard cases with all callees stubbed. Independent review
added fixed month/season/year assertions and annual-guard negative cases.
Repeated JSON outputs were identical and wrong-target hash rejection passed.
These verify structure, not original pass execution or whole-city evolution.
No application behavior changed; M1-04 state/load recovery is next.

## M1 integrated demo (2026-12-12)

The [acceptance record](../reports/m1/acceptance.md) maps all 25 calendar
phases to implementations and original pass evidence. The CLI and MFC
document now run the same session. Starting at step 9,610 with seeds 1/1/1
and root cost 0, the first year ends at 9,910 with 10,300 residents and a
treasury of 967,281. The MFC smoke run matches the CLI gameplay digest and
both map views paint the evolved city. Fresh headless processes compare
equal through 30,000 steps. See [replay evidence](../reports/m1/replay-baselines.md)
for the controlled inputs and limits of this comparison.
