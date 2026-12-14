# M2-04 surface picking

The view's button-down path at 0040BF93 calls 00437EA4 at 0040C0B3.
Mouse move and right-click also reach this picker. The reconstruction
currently records a left click in its own view, with no selection drawing,
tool dispatch or city mutation. [MFC button-down coordinates](https://learn.microsoft.com/en-us/cpp/mfc/reference/cwnd-class?view=msvc-170#onlbuttondown)
are client coordinates. MapNavigation rejects points outside the client
and keeps pan and zoom intact across minimize and restore.

## Native algorithm

The normal path uses the same origin words 004B3918 and 004B391C as the
diagonal painter. Subtract the origin from the point to get dx and dy.
Let h be floor((dx − 6) / 2). Use u = dy + h − 3 + bias and
v = dy − h − 1 + 6 × scale.

| Zoom | Scan | Scale | Bias | Step | Asymmetric digest |
| --- | --- | ---: | ---: | ---: | --- |
| Small | 004386C4 | 1 | 8 | 4 | 75eabafc |
| Medium | 004388E7 | 2 | 12 | 8 | 3694dd9b |
| Large | 00438B0A | 4 | 16 | 16 | c49ed22a |

Divide u and v by step with truncation toward zero to seed x and y.
Advance x first if u exceeds v, otherwise y first. Alternate the two
axes for up to 128 pairs, stopping when either reaches 128. For each
candidate, multiply the advanced coordinate by step and subtract its
elevation times 3 × scale. If that is strictly below the corresponding
u or v, retain the candidate. Continue past failed comparisons because
a taller foreground tile can still qualify.

00438D18 reads ALTM rows at 004B3A10. With 004D1CD8 clear it takes
the greater of the low five bits and the next five bits. This explains
why a raised water surface can obscure a tile. The helper never reads
XTER or XBLD. A sloping sprite or building alone cannot alter a pick.
At small zoom the upper flat reference point (4, −2) relative to origin
returns (0, 1). The tests preserve that rounding behavior.

The implementation covers the default orientation and normal surface.
The probe clears the extra halving flag at view+142. Rotation, alternate
display modes and underground behavior remain outside this fixture.
Wide arithmetic and explicit tile bounds prevent a very large pan from
wrapping into an unrelated city address through native 16-bit packing.

## Reproduction

Run `python tools/probe_win32_picking.py --exe work/win95/simdemo.exe`
with pefile and Unicorn. The probe verifies the demo hash, substitutes
only the active-view lookup and runs the picker with synthetic rows.
Each zoom covers six flat references, three foreground states and 1,440
asymmetric samples. Each sample contributes the packed x + 256 × y or
FFFF for a miss, XORed into a 32-bit accumulator seeded with 2166136261
and multiplied by 16777619. MapPicking compares the three digests and
the individual flat and foreground cases without requiring demo files.

Run `ctest --test-dir build -C Release -R "^(MapPicking|MapNavigation|MapRenderer|ToolHitTest|CommandRouting|LaunchSmoke.*)$" --output-on-failure`
and repeat with Debug. CommandRouting sends real window messages to
one of two views sharing the demo city, checks isolation and verifies
that an off-client click clears the previous result.
