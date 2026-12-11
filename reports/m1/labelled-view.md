# Transactional labels in numeric view frames

Surface and underground composition now accept a borrowed normalized-label
owner, compatible with `SimulationState::labels`. Enabled labels run after the
same original tile visibility gates as sprites. The owner is cloned only when
an enabled label is actually reached. Its candidate changes publish with XTXT,
all random streams, shadow state, dirty rectangle and effects after full success.
A later label or sprite error publishes none of those changes.

`SurfaceSpriteEnvironment` supplies raw label enable bits, rotation word and
optional neighbor names. A reached label needs the normalized owner. Neighbor
names are needed only when selected by a reached250. Fully culled/disabled
labels need neither owner nor names; ordinary labels need no neighbor names.
Malformed unselected label records are retained untouched.

Effects retain the existing sprite/shadow list and add label intents plus an
ordered reference list. Each text intent owns its bytes and map coordinates.
Earlier neighbor text therefore survives later overwrites of runtime record250.
The ordered references preserve original interleaving across label and primitive
requests. Font measurement, boxes and screen-anchor geometry remain excluded.

## Native rendering boundary

`tools/probe_win32_labelled_view.py` executes each original surface/underground
walk, full tile body, dispatcher and numeric helper continuously. At0044033C,
after actual strlen, it captures label text and jumps to00440428 common cleanup.
This excludes the subsequent GDI text-measurement, box, color, text-output and
font-restoration operations. DC acquire/release, CRT TLS and final pixel/shadow
backends retain their existing explicit adapters.

An independent PE/decompilation audit found no City, RNG or normalized-label
write after the capture point in the inspected path. Direct writes target stack
geometry/scratch. The acquired DC is allocated by00466069 and constructed by
00493F28 with stock CDC vtable004C82A8. Relevant targets are:

| Vtable offset | Target | Rendering operation |
| --- | --- | --- |
| +30 | 00494405 | Font SelectObject and MFC FromHandle |
| +38 | 00494698 | SetTextColor |
| +64 | 00479069 | TextOutA |

00463340 draws the box and manages pens/brushes;00494E25 sets text alignment.
These operations affect rendering, MFC handle maps and heap state. The numeric
projection assumes normally returning GDI/allocation paths, intact stock
dispatch and private nonaliasing DC/stack/MFC storage. It does not establish
renderer-state equivalence: font restoration at00440425 is skipped. Cleanup
control remains; release-DC effects are an explicit backend boundary. The audit
uses pinned PE instructions and retained helper decompilation, rather than
exhaustive transitive GDI execution.

## Continuous reference and tests

The pinned executable SHA256 is
`4aa2e3a2c11cea2ceb0a2475042623bdcddbbc631d4fc874bf51fadb4fd58ff0`.
Twelve profiles per view path, four fills and exact repeats produce96 serialized
cases,192 successful native executions,1881 distinct instructions and combined
output FNV1a `BEC838B5`. C++ checks all24 input/output fingerprints. Inputs append
rotation,128 neighbor-name bytes and6400 normalized-label bytes to the prior
overlay packet. Outputs append all6400 label bytes and the interleaved event
stream, including each prepared text snapshot.

Fixtures include ordinary and empty labels, multiple neighbor writes using
different name lengths, corner precedence, noncanonical enable/rotation values,
shared-diagonal sprite consumers, projection/visibility differences and stale
XTXT clearing. An earlier long name followed by a shorter one checks retained
record tails. Distinct earlier text snapshots remain visible in the event stream
after the shared record changes again.

A negative control changes the in-memory name cap at004402B5 from20 to21.
Surface case0 changes `E828A5CA` to `AD4F7E28`, while CRT/feedback draw counts
and primitive request count remain14/1/37. The source PE is unchanged. Reference
files remain ignored under `work/m1/labelled-view-native`.

Late unavailable-name and invalid-entity tests preserve labels, XTXT, streams,
shadow, dirty bounds and prior pending effects. A valid retry matches the native
result. Additional cases verify that clipped bad names are ignored, fully
culled frames allow absent label owners, disabled frames preserve labels, and
ordinary labels work without neighbor names or validation of an unreached bad
label record.

The RED build failed on the missing label-transaction API/effects before
implementation. Independent reviews found no remaining issues. All57 CTests
passed in Debug and Release; the final added lazy-input assertions were rebuilt
and rechecked with the affected tests in Debug, Release and an asset-free build.
Python compilation and whitespace checks pass. Label-disabled recaptures retain
surface48 cases/FNV `8BAF77A1` and underground156 cases/FNV `58B2B9D1`.

```powershell
python tools/probe_win32_labelled_view.py --exe work/win95/simdemo.exe --out work/m1/labelled-view-native
ctest --test-dir build -C Debug -R '^(SurfaceSprites|UndergroundSprites|ViewLabels)$' --output-on-failure
```

Runtime neighbor-name input sourcing and enclosing redraw/panel callbacks still
need integration with the session. Wrappers0040FE03/18/2D/42 selectF6/80/A0/98;
their active callback paths remain a separate gate. Phase23 is not newly enabled.
Broader M1 finance, growth, multi-year evolution and live session migration
remain unfinished.
