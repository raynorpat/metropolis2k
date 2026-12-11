# Load-time neighbor name preparation

`InitializeNeighbourNames` reconstructs the four-slot load-time name operation
in `0042812B`, using the category1000 branch of `00423A44`. This is a core
operation over supplied resource results; it does not yet source PE resources
or publish names into the simulation session.

The pinned executable is `simdemo.exe`, SHA256
`4aa2e3a2c11cea2ceb0a2475042623bdcddbbc631d4fc874bf51fadb4fd58ff0`.
The loader reads each kind as a signed short. Zero copies the literal `Ocean`
at004CF1D4; other values select `UINT(signedKind + 0x223)`. The CString helper
0048FCB0 calls0048FD01, which calls `LoadStringA` with capacity255 and supplies
an empty string on failure. Finally004796C0 copies through the first NUL.

The core accepts an optional map keyed by the requested UINT, containing
already resolved ANSI bytes. An absent entry in an available map means an
empty resource result. An unavailable map fails only for a nonzero kind;
four ocean neighbors require no resource source. A future adapter must resolve
the actual Windows resource-ID and encoding semantics before populating this
map. Raw UTF-16 string resources are not this API's input.

Each successful copy preserves bytes after the terminator in its32-byte slot,
including on repeated loads. Names with31 bytes fit; a first terminator at32
or later is rejected rather than reproducing a native buffer overflow. All
four names publish together, so a late failure leaves their owner unchanged.
No clock, random stream, city map, or label record is modified.

Tests cover ocean names, positive and negative signed kinds, UINT wrapping,
missing and unavailable sources, raw high-bit bytes, embedded NUL with a long
suffix,31-byte boundaries, retained tails and atomic failure. The existing
196-profile map-label native comparison remains in the same test executable.
The new loader tests are source-derived unit tests, not a new native corpus.
Independent read-only adversarial review found no implementation defects.

All57 CTests passed in Debug and Release. The final strengthened embedded-NUL
assertion was then rebuilt and passed in Debug, Release and the asset-free
configuration. `git diff --check` passed.

Phase23 remains disabled pending resource sourcing, session ownership and
the enclosing redraw/panel callback audit. This increment does not complete M1.
