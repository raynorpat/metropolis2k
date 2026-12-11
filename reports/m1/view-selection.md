# Original redraw path selection

`SelectViewRenderPath` recovers the structural gates in0042D4E5 without executing
its GDI, allocation, drawing or panel callbacks. The view owner supplies the
initial resource state and the resolved initialization outcome. The result
records whether the parent requests initialization and which draw path it picks.
It neither owns resources nor consumes simulation randomness.

Both the backing store at view+34 and bitmap at view+40 must be present to skip
initialization004328ED. If either is missing, initialization is requested once;
a zero outcome skips drawing. An initialization outcome supplied for an already
ready view is ignored. Once ready, the original priority is:

1. If IsIconic returns0, statistics-enabled004CF4AC is nonzero and statistics
   mode004B3004 is nonzero, select0042F64F.
2. Otherwise, nonzero underground004D1CD8 selects0042ED02.
3. Otherwise, word zoom0 selects00431D76;1 selects00430FC2; all other word values
   select0042FC8C.

Minimization does not suppress drawing. It disables the statistics selection
condition, allowing underground or surface fallback. Statistics mode and zoom
are signed16 fields in this API, matching the actual word accesses. Returning
the large surface branch for another zoom preserves selection only; it does not
validate that zoom for the separately bounded numeric sprite helpers.

## Native structural proof

`tools/probe_win32_view_selection.py` executes0042D4E5 itself. All callees are
explicit boundaries, including initialization, rendering, DC/resource helpers,
virtual color/fill methods, IsIconic, cleanup and final panel notification. The
probe models their stack cleanup, supplies initialization/IsIconic results and
records the selected draw entry. It does not claim the effects of those callees.

The pinned executable SHA256 is
`4aa2e3a2c11cea2ceb0a2475042623bdcddbbc631d4fc874bf51fadb4fd58ff0`.
The matrix includes both resource bits, both initialization outcomes, zero and
noncanonical nonzero flags, zero/negative statistics mode, underground state and
zooms0/1/2/-1:512 unique profiles. Four memory fills and exact repeats produce
2048 stable cases,120 distinct instructions and combined output FNV1a
`977609C5`. The unique input/output fingerprints are `0E00B345`/`A4E4712A`.
The C++ test independently packs all512 inputs/results and checks those values,
alongside readable branch-priority examples.

The word adjacent to statistics mode is initialized to A5A5 as a canary.
A negative control removes the operand-size prefix at0042D5D2 in an in-memory
PE copy, changing the comparison to DWORD width. Case76 changes from small
surface (`0100`, FNV `EB741D64`) to statistics (`0500`, FNV `536A33C0`). The
modified PE is also used to decode the changed instruction boundaries for this
control; using the original instruction set instead rejects at0042D5D3. The
on-disk executable is unchanged. Reference outputs remain ignored under
`work/m1/view-selection-native`.

## Statistics path side-effect audit

The inspected path is0042F64F ->0042F86C ->00471B67, with normal raster leaves
00471F56/0047208C and current-view getter00477937. The statistics walker writes
rendering scratch, and raster leaves write through the framebuffer destination.
The graph contains no entity/special dispatch or RNG call and no city/XTXT write.
This is a source/binary side-effect audit, not a statistics pixel-parity proof.
It assumes valid initialized rendering state, terminating sprite streams and
a framebuffer that does not alias simulation memory. Surrounding redraw and
panel callbacks remain separate; this audit does not make all of phase23 a no-op.

## Verification and remaining work

The RED build failed on the missing selection API before implementation. The
new focused test and all54 CTests pass in Debug and Release; the new test also
passes in an asset-free configuration. Independent review reran the full native
matrix in memory, checked ABI boundaries and audited the statistics path. It
found no remaining substantive issues. Python compilation and whitespace checks
pass.

```powershell
python tools/probe_win32_view_selection.py --exe work/win95/simdemo.exe --out work/m1/view-selection-native
ctest --test-dir build -C Debug -R '^ViewSelection$' --output-on-failure
```

The selector is not yet wired to the session. Underground numeric visibility
and sprite composition, label side-effect auditing, surrounding callbacks and
scheduled publication remain before phase23 can be enabled. Graphics UI itself
remains a separate concern from the M1 simulation boundary. Broader M1 finance,
growth, multi-year evolution and live session migration remain unfinished.

The subsequent `underground-sprites.md` increment supplies underground numeric
visibility/composition. Labels, surrounding callbacks and publication remain.
