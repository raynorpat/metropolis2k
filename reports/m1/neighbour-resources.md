# Original neighbor-name resource source

The simulation-table extractor now emits the original English string results
needed by `InitializeNeighbourNames`. `OriginalNeighbourNameResources()` returns
these results only when generation succeeded for the supplied pinned executable.
An asset-free build returns `nullopt`, including with a stale generated header.
The decoded map is independent of Windows and can be used by the headless core.

The source executable SHA256 is
`4aa2e3a2c11cea2ceb0a2475042623bdcddbbc631d4fc874bf51fadb4fd58ff0`.
Its84 RT_STRING blocks have one language,1033. Concatenating their raw bytes in
numeric block order gives SHA256
`543d411da49adaf3962adecb94137ae59faec1a641d627c32fc2a3b31278ab4a`.
The extraction is explicitly for ANSI code page1252. Six strings contain
non-ASCII characters; all are representable in that code page. Other locales
and ANSI code pages are outside this provider's verified domain.

For every low-word string ID, the inverse mapping computes the signed-short
neighbor kind and stores the full requested UINT from `kind + 0x223`. Thus
negative requests retain their upper bits in the C++ map. Empty strings and
missing resource blocks are represented by absent entries, as required by the
loader's empty-result behavior. Results use the original255-byte buffer limit.
This also retains resources longer than a neighbor slot: the name builder
rejects those reached overflow cases atomically rather than corrupting memory.

The1048 nonempty records occupy28843 packed bytes: requested UINT32 little
endian, length UINT16 little endian, followed by ANSI bytes without a terminator.
Packed SHA256:
`3f7594b02ff4f8e7ff9adbc4370638d241c6e151435d085fb88ffd3355d890b6`.
The C++ provider's complete map serialization has FNV32 `8E127C9D`.
Generated strings and raw asset bytes remain in ignored build output.
The manifest now has26 table payloads with the optional DATA_USA pair,24 without.

## Independent Windows comparison

`tools/probe_win32_neighbour_resources.py` opens the executable using
`LoadLibraryExW(..., LOAD_LIBRARY_AS_DATAFILE)`, which loads resources without
executing the executable's entry point. It invokes `LoadStringA` with capacity255
for all65536 signed-short-kind requests and compares the returned bytes with
the portable extractor. The host ANSI code page is checked to be1252.

All65536 comparisons passed. There were1048 nonempty results and178 resource
results whose first NUL would not fit a32-byte neighbor slot. The raw lookup
stream (requested UINT32, returned length UINT16, returned bytes, in unsigned
kind order) has SHA256
`3d65b504f8dc932269582b9772540addf2fff7cc75634fd6c523ea696b9e4532`.
Kind0 still uses the loader's Ocean special case, irrespective of that resource
lookup. This is host Windows API evidence, not execution of the original loader
or proof for every historical Windows implementation.

Microsoft documents the buffer and truncation contract in
[LoadStringA](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-loadstringa).
The exhaustive comparison supplies evidence for resource selection, wrapped
requests, missing resources and actual byte conversion for the pinned asset.
An independent read-only review reran the comparison and found no defects.

The extractor identity/protection suite and resource suite pass45 tests.
All57 CTests pass in Debug and Release; Python compilation and whitespace
checks also pass.
The C++ provider serialization check and existing MapLabel tests pass with
assets and in the asset-free configuration. Session ownership, load/reload
publication and enclosing redraw/panel callbacks remain before phase23 can run.

```powershell
python tools/probe_win32_neighbour_resources.py --exe work/win95/simdemo.exe
python -m pytest tests/test_extract_win32_simulation_tables.py tests/test_extract_win32_rsrc.py -q
ctest --test-dir build -C Debug -R '^MapLabel$' --output-on-failure
```
