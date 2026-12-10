# Simulation chunk retention (M1-06)

`CityModel` now retains every one of the 21 known, validated city chunks.
ALTM retains its existing big-endian-to-uint16 conversion; MISC and all byte
planes retain decoded file order. XMIC's embedded words and XGRP's history
samples remain big-endian bytes until their runtime owners explicitly decode
them. CNAM retains its raw 32 bytes as well as the existing parsed name.

The six previously required chunks remain required: MISC, ALTM, XTER, XBLD,
XZON and XBIT. CNAM, XUND, XTXT, XLAB, XMIC, XTHG, all eight statistics layers
and XGRP use fixed-size arrays inside `std::optional`. Missing and present-zero
are distinct. No new chunk is made mandatory for historical files, and the
loader supplies no simulation defaults for absent data. In particular, native
XLAB/XGRP defaults belong to later runtime initialization, not file presence.

Unknown chunks are still skipped and counted after container validation. This
includes scenario-only TEXT/SCEN/PICT/TMPL data, which belongs to M2; opaque
unknown extensions have no established normal-city simulation consumer. None
of the 21 recognized chunks is discarded. Existing RLE, length, padding,
required-chunk and duplicate-chunk behavior is unchanged.

Verification: the retention regression first failed because the old loader
discarded the new optional payloads. Synthetic tests compare complete distinct
payloads, check all missing versus present-zero cases, and reject a malformed
final XGRP without exposing earlier partially decoded layers. Win95 golden
checks compare independently calculated whole-payload FNV-1a32 checksums for
all 15 newly retained chunks; existing Mac/DOS and terrain checks remain intact.

Complete Debug and Release builds and all 13 CTests pass, including golden
rendering and startup/clock failure paths. Independent source/test review found
no actionable issues. No original assets are added to tracked source.
