# Architecture

- 68k CODE resources: present   (evidence: CODE 0 seen in reports/resources.json)
- PowerPC fragment:   absent    (evidence: `data_fork_size == 0`, so there is no data-fork file and no PEF fragment can exist; no `cfrg` resource as corroboration)
- data-fork size:     0 bytes   (evidence: reports/resources.json `data_fork_size`)
- Decision: 68k

Evidence detail, all from the single `APPL`/`SCDD` entry in
`reports/resources.json` (448 resources, resource fork 2,455,071 bytes):

- 14 `CODE` resources, IDs 0-9 and 12-15 (IDs 10 and 11 are absent).
- No `cfrg` resource among the 35 resource types.
- `data_fork_size` is 0. Primary evidence that no data-fork file exists:
  `reports/mac_extracted_manifest.tsv` line 9 lists only the `.rsrc`
  AppleDouble side-car for the application (kind `appledouble-sidecar`) and no
  data-fork row. Secondary: `reports/mac_archive_listing_verbose.txt` line 73
  says `Is a Mac OS resource fork: Yes` for the application entry, and
  `reports/mac_archive_listing.txt` line 8 marks the same entry `-R---`
  (resource fork only). `docs/findings.md` lines 38-43 record the same
  observation narratively.

Rule applied: with both present, PowerPC is the primary decompilation target
(Task 9) because Ghidra loads it directly and no processor patch is needed; the
68k image (Tasks 6 to 8) is built as well and used to cross-check. With no data
fork at all, a PowerPC PEF fragment cannot exist, so the target is 68k and Task 9
is skipped.

Task 9 skipped: a PEF container lives in the data fork, and this application has
no data-fork file (`data_fork_size == 0`, manifest line 9, flags `-R---` in the
plain listing). There is nothing to import and no PowerPC code to cross-check.
Had a data fork existed, Task 9 would have imported the PEF fragment with
Ghidra's PEF loader and checked whether imported Toolbox routines
(`GetNextEvent`, `InitGraf`, `SetPort`) resolved. The 68k path (Tasks 6 to 8) is
the only build that applies.
