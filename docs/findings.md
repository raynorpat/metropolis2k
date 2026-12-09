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

## Inferences

## Unknowns
