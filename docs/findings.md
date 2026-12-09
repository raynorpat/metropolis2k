# Findings

Every entry is an **observation** (read directly from a file or a tool run), an
**inference** (reasoned from observations), or an **unknown**. Each cites the
report or address it came from.

## Observations

- Ghidra 12.1.2 patched with language `68000:BE:32:MacTrap` (upstream PR #7126,
  MacTrap rule only). Backups: `68000.sinc.bak`, `68000.ldefs.bak` beside the originals.
- Trap instructions are marked `unimpl`: they disassemble, but the decompiler does
  not model that traps destroy D0-D2 and A0-A1. Treat those registers as dead after
  every trap when reading pseudocode.

## Inferences

## Unknowns
