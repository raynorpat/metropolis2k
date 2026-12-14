# Runtime map-label preparation

`PrepareMapLabel` recovers the label-text preparation in0044012B through0044033C,
after actual string-length calculation and before text measurement/geometry.
It accepts normalized runtime records matching `SimulationState::labels`, not
the raw Pascal-style XLAB chunk. Enabled markers1..50 and250 return bounded text
snapshots. Neighbor marker250 also updates its normalized record. Other numeric
marker branches belong to the entity/special components.

No font geometry, pixels or random draws are produced by this component. Labels
and effects publish only after successful validation. Disabled labels and other
marker categories produce no label request, with no string-data requirement.
An ordinary label requires only its own terminated25-byte record. Neighbor names
are optional inputs, required only for a reached enabled250. Only the selected
32-byte name must be terminated; unselected names remain lazy inputs.

## Neighbor mutation

The original executes these checks in order; a later matching row overrides an
earlier one at corners:

| Condition | Side index | Segment value |
| --- | --- | --- |
| y<2 | 3 | x |
| x>125 | 0 | y |
| y>125 | 1 | 127−x |
| x<2 | 2 | 127−y |

The selected name is `(signed-word rotation + side)&3`. The core retains the raw
rotation word; its low-bit selection agrees for negative native word values.
The original copies at most20 name bytes into record250, appends space, then
`'5'+segment%5`, then NUL. Remaining record bytes are preserved. Names and text
are raw bytes, including non-ASCII values; no Unicode conversion is inferred.

An interior250 initializes no segment. Native execution reaches an uninitialized
stack read at004402F1; the core rejects this unsupported input without guessing
a suffix or publishing a partial label. A disabled interior250 remains a no-op.
Invalid map coordinates, missing reached names and unterminated reached strings
also preserve records/effects.

Names remain explicit in this helper. Their load path is0042812B: neighbor kind0
copies the Ocean literal, and other kinds call00423A44 with category1000. That
helper resolves resource string ID `kind+0x223`. Sourcing those runtime inputs
and connecting the label owner to the enclosing transaction remain integration
work; this component does not substitute empty names for unavailable inputs.

## Native reference

`tools/probe_win32_map_label.py` executes the actual dispatcher prefix and actual
004799B0 strlen. GDI DC acquire/release and font selection are explicit adapters.
Nonlabel entity/special branches are also explicit boundaries, with no claim
about their numeric behavior here. Selected labels stop at0044033C; disabled and
nonlabel paths execute through return. Pixel geometry is excluded.

CPU reads are bounded to initialized stack bytes and explicit label/name/view
inputs. CPU writes may touch private stack scratch, the two screen-argument
words, and record250. Return/map-coordinate arguments and all other label rows
remain read-only. The pinned executable SHA256 is
`4aa2e3a2c11cea2ceb0a2475042623bdcddbbc631d4fc874bf51fadb4fd58ff0`.

The196 profiles cover both outer rows/columns, all corners, modulo5 suffixes,
rotations0/1/2/3/FFFF/8000, name lengths0/1/19/20/21/31, raw byte names, flag
zero/noncanonical nonzero, ordinary-label lengths0/1/23/24 and marker boundaries.
Four fills and exact repeats give784 serialized cases,1568 successful native
executions,192 distinct instructions and combined output FNV1a `1D32EF49`.
Four additional interior-neighbor executions reject the uninitialized read.
C++ independently packs all196 input/output fingerprints. Output retains all6400
label bytes plus the prepared text snapshot, checking untouched rows and tails.

A negative control changes the in-memory name cap at004402B5 from20 to21.
Case7 changes length22/FNV `827A1AEC` to length23/FNV `A4841051`. The source PE
is unchanged. References remain ignored under `work/m1/map-label-native`.

## Verification and remaining work

The RED build failed on the missing preparation API. Native-golden and adverse
tests now pass, including failure preservation, missing/unterminated names,
interior markers, unterminated labels and lazy disabled/unselected data.
Independent review checked the PE semantics, final guards, fixture metadata and
test executable; no findings remain. All56 CTests pass Debug and Release, and
the new test passes without demo assets. Python compilation and whitespace
checks pass.

```powershell
python tools/probe_win32_map_label.py --exe work/win95/simdemo.exe --out work/m1/map-label-native
ctest --test-dir build -C Debug -R '^MapLabel$' --output-on-failure
```

Label preparation is not yet connected to the surface/underground transaction.
The existing composition APIs still require disabled labels. Enclosing callback
and session publication work remains before phase23 can be enabled. Broader M1
finance, growth, multi-year evolution and live session migration remain open.

The subsequent `labelled-view.md` increment integrates this preparation into
both view transactions with ordered text snapshots and atomic label ownership.
