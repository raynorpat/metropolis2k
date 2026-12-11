# Original sprite dimensions and unknown slots

`BuildSpriteMetrics` builds a fresh compatibility metadata table from the already
decoded SPECIAL, LARGE and SMALLMED banks. It copies directory dimensions only,
retaining no raster or bank references. The order is original bank2,0,1:
SPECIAL then LARGE then SMALLMED. Later records and later banks overwrite the
same ID. The operation stages all1500 slots and publishes only after every bank
passes validation. A failed or missing bank, ID outside0..1499, record count
above32767 or dimensions outside0..65535 preserves the previous output. This is
metadata construction, not a replacement for SpriteBank's file/raster validation
or an in-place hot-load operation on an existing native cache.

## Original allocation and source

00429791 allocates12000 bytes for the1500 eight-byte entries at004B3DB8 without
clearing their contents. Each entry is pointer4,height2,width2. Startup004243E4
calls004297EE with bank IDs2,0,1. Filename initialization00463839 maps those IDs
to SPECIAL.DAT, LARGE.DAT and SMALLMED.DAT. After reading a bank's index, actual
00429982..00429A1B normalizes each ID, copies its eight metadata bytes into the
keyed slot, clears the pointer field and converts height/width from big endian.
The later pixel loading changes pointers, not these dimensions.

The original banks initialize1448 slots, leaving52 unknown. IDs0,500 and1000 are
examples of holes. Allocator residue is not a legitimate geometry input.
MarkerSpriteMetrics therefore records presence separately from dimensions.
Explicit zero dimensions remain known and valid numeric inputs; the metadata
builder marks only supplied records present. Unfilled dimensions use zero
storage with present=false, which does not claim native heap bytes were zero.
Marker/entity lookups reject an unknown reached slot without publishing prior
local RNG draws, dirty rectangles, shadow mode or requests. Suppressed paths
still do not require unused dimensions. No whole-bank completeness requirement
is imposed on the valid sparse original table.

The caller-supplied original assets are pinned in the native evidence:

|Bank|SHA-256|
|---|---|
|SPECIAL.DAT|c1d4e4d8a2d18ab96a46c9d1ee24c0ca02e1ec7a2f03588e6db61ba3bd101a25|
|LARGE.DAT|82855409f35f0ead2118b6de5961a5576086601eededb391a2d504b8b050404a|
|SMALLMED.DAT|d9a24ba5168b2eb10100acc63848122bf6cb508d1611c04d67b86067b54bf686|

The PE SHA-256 remains
`4aa2e3a2c11cea2ceb0a2475042623bdcddbbc631d4fc874bf51fadb4fd58ff0`.
Actual asset values and captured tables remain ignored; no original dimensions
are embedded in tracked source. The production bridge accepts validated bank
objects and does not substitute fixture dimensions or silently load other files.

## Native import evidence

`tools/probe_win32_sprite_metrics.py` runs the original metadata loop with real
memcpy0047980C and endian helpers00422F14/00422F7A. There are no model/scalar or
I/O adapters. The boundary starts after index reading and stops before pixel
loading; file opening, full bitmap caching and raster parity are not claimed.
The temporary input buffer has a normalized little-endian count and original
big-endian directory records, matching the actual entry boundary.

Eight profiles cover each bank, real startup composition, duplicate IDs within
and across banks, reversed precedence, an empty table, zero/FFFF dimensions,
and the accepted maximum32767 records. Four malloc/stack fills and exact repeats
give32 repeated cases,93 distinct native instructions and combined output FNV1a
`F11D1EDD`. The real startup table has FNV1a `8759BE8A`. The7500-byte output packs
1500 slots of presence1,height2,width2. Unknown fields have canonical zero
padding and are not interpreted as dimensions. Host instrumentation checks that
unwritten bytes retain their poison, while native reads of uninitialized
metadata or stack bytes are rejected.

Native source accesses are bounded to the active index buffer; stack and
metadata writes are constrained. Only the explicit metadata pointer and
immutable memcpy dispatch data may be read outside those private buffers. The
maximum-count case preserves the original counter's high bits and scales the
instruction budget while checking exact loop/frame completion. C++ independently
constructs the post-read input packet and compares every entry/output fingerprint.
The32768 rejection and late invalid-bank/ID/dimension failures have separate
transaction checks. Asset-free builds run all synthetic profiles, including the
maximum; configured builds also decode and compare the three real banks.
Existing marker/entity native corpora continue to pass with known dimensions.

A negative control removed the in-memory height-swap call at004299EE. The
synthetic composition changed `5DC8440B` to `73B78705`. The PE file was unchanged.
References stay ignored under `work/m1/sprite-metrics-native`.

```powershell
python tools/probe_win32_sprite_metrics.py --exe work/win95/simdemo.exe --banks work/win95 --out work/m1/sprite-metrics-native
ctest --test-dir build -C Debug -R '^(SpriteMetrics|MarkerSprite|EntitySprite|EntitySpriteOriginalRules)$' --output-on-failure
```

Original rule and dimension inputs are now available to the compatibility
components. View traversal/visibility, remaining presentation callbacks and
scheduled phase23 publication remain open; phase23 is not newly enabled.

Verification: all 50 CTests pass in both Debug and Release. All four focused
sprite tests also pass in the asset-free configuration. Independent review
confirmed the startup and maximum-count native captures, the source/stack read
guards, and acceptance of32767 records with rejection of32768; no findings remain.
