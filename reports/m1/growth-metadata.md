# Special-building growth metadata

UpdateGrowthMetadataTile implements the selected zone0 FB..FE paths of00429D26
through next-tile0042AC67. It updates the original raw XMIC occupancy byte from
the current coarse statistics and service flags. It adds no table or scheduled
phase and does not substitute for other zone0 maintenance.

## Eligibility and arithmetic

Nonzero zones and building IDs below1D skip before random access. The tile API
rejects other unsupported zone0 IDs before committing any work. Each owned
FB..FE tile advances Feedback(128) once; the result never gates metadata work.
Only XZON upper nibble exactly80 reaches XTXT. A marker51..200 selects XMIC slot
marker-51, including slot0. That record's byte0 must independently lie in FB..FE;
it need not equal the current building type. Wrong markers/types are normal
no-ops that retain the feedback advance.

The three maps are64×64 bytes: XVAL at004B3CA8, XCRM at004B30D8 and XPLT at
004B3428. Owned tile(x,y) uses coarse(x/2,y/2), native row-major stride64. Their
unsigned high three bits form12+(XVAL>>5)-(XCRM>>5)-(XPLT>>5). Missing source
power0x40 divides by2, missing source water service0x10 divides again, each with
signed truncation toward zero. Clamp0..12 only after both divisions, then write
XMIC byte1. Low five map bits and unrelated XBIT bits have no effect. File-order
words in the record are untouched; this is a byte update with no endian rewrite.

## Owners and atomicity

Coordinates must be valid before any map read or random advance. XTXT, XMIC and
statistics owners are required only after their actual source gates. Any missing
reached owner rejects without publishing the tentative feedback draw or a record
change. The operation writes directly only after all checks succeed, preserving
all other metadata and city bytes and the original name/XMIC backing storage.
Game and CRT streams, rendering and audio remain untouched.

## Native evidence

The probe verifies executable SHA256
`4aa2e3a2c11cea2ceb0a2475042623bdcddbbc631d4fc874bf51fadb4fd58ff0`
and enters actual00429D26. The original Feedback128 and all admission, map and
integer instructions execute. Only active-view lookup is an adapter. The
parent's004B08F8 corner-cache write is allowed and observed as pass-entry scratch;
it belongs to the future full scan, not this selected-tile API.

The2896 profiles include512 map bucket triples×4 service combinations, every
record-kind and marker byte, all anchor nibbles and XBIT bytes, asymmetric/edge
coordinates, mismatching valid current/record types and16 same-value stores.
Four stack/register fills agree on literal1202-byte packets (all1200 XMIC bytes
plus feedback), ordered record writes, root frame and saved-register canaries.
Exact write bounds permit only the selected record's byte1, feedback and pass
scratch/stack. Input planes remain read-only. Same-value profiles retain identical
XMIC buffers while witnessing one native byte store at the expected offset.

The capture reaches226 distinct native instructions. It records one feedback
draw per profile and2478 eligible stores, including619 after a zero draw result.
Seed64 yields zero while advancing the feedback state to128, exposing a skipped
draw that an all-zero seed would hide. C++ compares whole-packet FNV32, all random
streams and unchanged map owners. Reference data contain hashes only; native
literal packets/traces remain under ignored work/m1/growth-metadata.

The integration test compiled red before implementation. Thirty-seven public
controls check five missing reached owners with surviving-plane assertions before
restoration, five lazy-owner successes, all15 foreign zone nibbles, seven building
ID cases, four invalid-coordinate axes and storage identity. Fresh-context
gpt-6.2-astra/high design/code review confirmed source gates and arithmetic and
independently verified all2896 hashes and all2048 arithmetic/service cases.

## Remaining M1 work

The separate reference review independently recomputed all2896 packets and
feedback states and replayed12 selected profiles across four fills, including
same-value native writes. The asset-free build runs all2896 profiles and37
public controls; no original table is required.

Full Debug and Release builds pass. All98 CTests pass in both configurations
(176.59s Debug,41.50s Release). The asset-free GrowthMetadata test passes in1.09s.

Highway/tunnel/general removal, other underground maintenance, full staggered
growth scan, frame runtime/movement, live Session/MFC migration and multi-year
deterministic acceptance remain open. The41 original tables are unchanged.
