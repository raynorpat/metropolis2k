# Architecture

- 68k CODE resources: present   (evidence: CODE 0 seen in reports/resources.json)
- PowerPC fragment:   absent    (evidence: cfrg resource not seen)
- data-fork size:     0 bytes   (evidence: reports/resources.json `data_fork_size`)
- Decision: 68k

Evidence detail, all from the single `APPL`/`SCDD` entry in
`reports/resources.json` (448 resources, resource fork 2,455,071 bytes):

- 14 `CODE` resources, IDs 0-9 and 12-15 (IDs 10 and 11 are absent).
- No `cfrg` resource among the 35 resource types.
- `data_fork_size` is 0. The archive entry is resource-fork only (flags `-R---`
  in `reports/mac_archive_listing_verbose.txt`), and `unar` wrote no data-fork
  file for it at all, not even a zero-length one (`docs/findings.md`).

Rule applied: with both present, PowerPC is the primary decompilation target
(Task 9) because Ghidra loads it directly and no processor patch is needed; the
68k image (Tasks 6 to 8) is built as well and used to cross-check. With no data
fork at all, a PowerPC PEF fragment cannot exist, so the target is 68k and Task 9
is skipped.

Task 9 skipped: a PEF container lives in the data fork, and this application has
no data-fork file (`data_fork_size == 0`, flags `-R---`). There is nothing to
import and no PowerPC code to cross-check. The 68k path (Tasks 6 to 8) is the
only build that applies.
