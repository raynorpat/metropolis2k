# Provenance

| File | Size | SHA-256 | Format |
|---|---|---|---|
| `SimCity 2000 Demo.sit` | 1060825 | `499E54B44655BBCDA54967F75DE83CCA86453B3D9533C7D0E5D5D7F26EE4339B` | StuffIt 5 |
| `SC2KDEMO.zip` | 1081596 | `59C80D3950D912806382A90ED212ED079BE137B11DB5FE406441B2F12C184F4A` | ZIP |

## Tools

| Tool | Version | Install path | Local modification |
|---|---|---|---|
| Ghidra | 12.1.2 | `D:\ghidra` | Carries the local `patches/mactrap.patch` (MacTrap language); see `patches/README.md` |
| capstone | 5.0.6 | Python 3.13 site-packages (`pip install capstone==5.0.6`) | None; imported by the vendored macrecomp scanner and `tools/trap_census.py` |

## Vendored sources

| Source | Upstream URL | Commit | License | Per-file hashes |
|---|---|---|---|---|
| macrecomp (`traps.json`, `scan_traps.py`, license text) | `https://github.com/sp00nznet/macrecomp` | `3776a714aa99402038a169a05ed6cad6021c55ed` | MIT, see `tools/vendor/TRAPS_LICENSE.txt` | `tools/vendor/README.md` |

## Where the corpus lives

The archives are the user's own copies and stay outside this repository, in
`C:\Users\raynorpat\Downloads\`. Format evidence for `SimCity 2000 Demo.sit` is
the `StuffIt (c)1997-1998 Aladdin Systems, Inc.` header at the start of the file.
The application entry is resource-fork only (`APPL`/`SCDD`, no data fork); see
`reports/mac_extracted_manifest.tsv`.
