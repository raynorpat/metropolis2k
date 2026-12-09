# Vendored tools

Three files are copied verbatim from [sp00nznet/macrecomp](https://github.com/sp00nznet/macrecomp)
at commit `3776a714aa99402038a169a05ed6cad6021c55ed`, retrieved on 2026-12-08:

| File | Upstream path | SHA-256 |
|---|---|---|
| `traps.json` | `tools/traps.json` | `935D217FBDEB3003AD2B2BE873B9D5BB6E91EDFC6F02343A668DCE37A567DDA4` |
| `scan_traps.py` | `tools/scan_traps.py` | `5C3491EF8E8F70E5A11E2D1345823304C830715854F3391466608765F4B62189` |
| `TRAPS_LICENSE.txt` | `LICENSE` | `969C26F4E5DA359FEA84127DFECD3057729CFED75211FB324BDB42AF6C087614` |

License: MIT, Copyright (c) 2026 sp00nz. The full text as shipped upstream is in
`TRAPS_LICENSE.txt`; it covers all three files.

`scan_traps.py` resolves `traps.json` from its own directory, so it runs from this
folder without the upstream clone. It imports `capstone` (pinned to 5.0.6 in the
plan); nothing else is needed.

## Note on `traps.json` provenance

The table's `_source` field reads: "trap word<->name per Inside Macintosh (Apple);
cross-checked vs cebix/macemu cxmon mon_atraps.h". cebix/macemu is a GPL-licensed
project, so its `mon_atraps.h` is listed only as a cross-check reference, not as
the source of the table. macrecomp distributes `traps.json` under the MIT license
above, and that is the file vendored here.

This note cannot independently substantiate that no names were copied from the
GPL project: the claim rests on macrecomp's own statement, and the vendored
snapshot is a single commit with no earlier history retained. What is verifiable
is that the file came from macrecomp at the commit above and is the MIT-licensed
copy macrecomp ships.
