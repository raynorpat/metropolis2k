# Provenance

| File | Size | SHA-256 | Format |
|---|---|---|---|
| `SimCity 2000 Demo.sit` | 1060825 | `499E54B44655BBCDA54967F75DE83CCA86453B3D9533C7D0E5D5D7F26EE4339B` | StuffIt 5 |
| `SC2KDEMO.zip` | 1081596 | `59C80D3950D912806382A90ED212ED079BE137B11DB5FE406441B2F12C184F4A` | ZIP |
| `sc295dmo.zip` | 1729064 | `607FC8923E694A347BB22185A607BD3456575ECFA5986C6D41466E60EF09CCD4` | ZIP (InstallShield 3) |
| `simdemo.exe` | 1203712 | `4AA2E3A2C11CEA2CEB0A2475042623BDCDDBBC631D4FC874BF51FADB4FD58FF0` | PE32 i386 GUI |

## Tools

| Tool | Version | Install path | Local modification |
|---|---|---|---|
| Ghidra | 12.1.2 | `D:\ghidra` | Carries the local `patches/mactrap.patch` (MacTrap language); see `patches/README.md` |
| capstone | 5.0.6 | Python 3.13 site-packages (`pip install capstone==5.0.6`) | None; imported by the vendored macrecomp scanner and `tools/trap_census.py` |
| Systemless | `v0.131.0` (`systemless 0.131.0`) | `tools\bin\systemless\systemless.exe` (git-ignored) | None |
| unshield | 0.2.0 (Rust crate) | `C:\Users\raynorpat\.cargo\bin\unshield.exe` | None; used to extract the Win95 `DATA.Z` InstallShield payload |

Systemless asset: `systemless-x86_64-pc-windows-msvc-v0.131.0.zip`, 13,606,979
bytes, SHA-256 `4C27CADDAC30D79F62B934D6ABAB000D7ED726E3E60133D3E20699392B894037`,
downloaded from
`https://github.com/benletchford/systemless/releases/download/v0.131.0/systemless-x86_64-pc-windows-msvc-v0.131.0.zip`
and matching the release's `.sha256` sidecar. Extracted with `7z`; the unpacked
`systemless.exe` is 33,181,184 bytes. `reports/systemless_run.txt` is generated
by `tools/systemless_run.py`, and `reports/runtime_segments.tsv` by
`tools/systemless_segments.py`.

## Vendored sources

| Source | Upstream URL | Commit | License | Per-file hashes |
|---|---|---|---|---|
| macrecomp (`traps.json`, `scan_traps.py`, license text) | `https://github.com/sp00nznet/macrecomp` | `3776a714aa99402038a169a05ed6cad6021c55ed` | MIT, see `tools/vendor/TRAPS_LICENSE.txt` | `tools/vendor/README.md` |

## Win95 demo extraction

`sc295dmo.zip` is the user's own copy of the SimCity 2000 for Windows 95
interactive demo, kept outside the repository in
`C:\Users\raynorpat\Downloads\`. The archive holds an InstallShield 3 installer
(Win16 `SETUP.EXE`, payload `DATA.Z`). The installer members (including
`DATA.Z`) are unpacked from `sc295dmo.zip` into `work/win95-installer/`, then
`unshield 0.2.0` extracts the payload to the git-ignored `work/win95/` directory
(47 files) with `unshield extract work/win95-installer/DATA.Z work/win95`.
Extracted sizes match the design spec:

| File | Size | Notes |
|---|---|---|
| `simdemo.exe` | 1203712 | PE32 i386 GUI; SHA-256 in the archive table above |
| `LARGE.DAT` | 681180 | Sprite bank |
| `SMALLMED.DAT` | 246572 | Sprite bank |
| `SPECIAL.DAT` | 50376 | Sprite bank |
| `TEXT_USA.DAT` | 42974 | Text strings |
| `TEXT_USA.IDX` | 1352 | Text index |
| `DEMOCITY.SC2` | 67514 | `FORM`/`SCDH` city; first chunk `CNAM` |
| `PAL_MSTR.BMP` | 11582 | 256-color palette |

## Where the corpus lives

The archives are the user's own copies and stay outside this repository, in
`C:\Users\raynorpat\Downloads\`. Format evidence for `SimCity 2000 Demo.sit` is
the `StuffIt (c)1997-1998 Aladdin Systems, Inc.` header at the start of the file.
The application entry is resource-fork only (`APPL`/`SCDD`, no data fork); see
`reports/mac_extracted_manifest.tsv`. The Win95 counterpart, `sc295dmo.zip`, is
extracted into git-ignored `work/win95/` as described above.
