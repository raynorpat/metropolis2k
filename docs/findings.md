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

## Inferences

## Unknowns
