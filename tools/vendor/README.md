# Vendored tools

Three files are copied verbatim from [sp00nznet/macrecomp](https://github.com/sp00nznet/macrecomp)
at commit `3776a714aa99402038a169a05ed6cad6021c55ed`, retrieved on 2026-12-08:

| File | Upstream path | SHA-256 (LF bytes) |
|---|---|---|
| `traps.json` | `tools/traps.json` | `8D830A2B52703D1F3212B29249BBB39637F052AB90C77DF3AF515740DD34B5FC` |
| `scan_traps.py` | `tools/scan_traps.py` | `E6916985504B67BFA9FD94BE9E4DB02B9E1FC198BA9CA8F27210FB05F530F432` |
| `TRAPS_LICENSE.txt` | `LICENSE` | `DE6601CEA3A6BF2D821B6B89F59B9D6E719CC017E530BCB4BBE2FCF7306E6DDA` |

The hashes are computed over LF bytes, which is what the committed blobs and
upstream at this commit contain. A CRLF working-tree copy hashes differently.
`tools/trap_census.py` is project code that loads `scan_traps.py`; it is not
vendored and is not covered by this table.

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
