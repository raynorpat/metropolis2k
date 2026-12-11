# Growth expansion and candidate selection

IsGrowthExpansionCandidate, SplitGrowthFootprint and ExpandGrowthBuilding port
complete0042C26A,0042C151 and0042B8C7. Expansion composes the actual private
renewal/count-aware mutation routines under one publication boundary. No new
asset table, generic placement heuristic or message-pumping callback is added.

## Candidate and anchor rules

The pure predicate checks coordinates first, then compares ALTM's low5 bits and
XZON's low4 bits with the complete requested16-bit fields. It does not mask the
requests. XBLD must be strictly below the signed ceiling. Exact excluded byte
ranges are1D..48,4B..4E,5D..60 and6C..6F. This is the union of the source road/
rail tests, not a blanket rejection of every transport-looking ID. It performs
no mutation or random draw and returns false for out-of-map coordinates.

Splitting reads a valid queried tile's anchor nibble. Only10/20/40/80 define a
native orientation; other values leave the original local word uninitialized.
The port rejects those undefined inputs atomically. With corner index0..3,
orientation is `(index-rotation)&3`; only rotation's low2 bits matter. Orientations
0/1 move y+1,1/2 move x-1. It then executes four ordered class1/sector4 renewals
at the adjusted point and offsets(1,0),(1,-1),(0,-1), retaining signed-short wrap
and each child's draw/edge rules. No corner table is read by this helper.

## Expansion order and live cleanup

Unknown classes return without map reads, resources or random draws. Class0
directly renews class1/sector3; class2 directly renews class3/sector3. They retain
the renewal draw even at invalid coordinates. Classes1/3 read origin ALTM before
eligibility; an invalid origin is rejected rather than emulating an unsafe read.

Class1 checks eight neighbours with ceiling8C, using the source bit mask. It
tries four2×2 anchors in order `(x,y+1),(x,y),(x-1,y+1),(x-1,y)`. Only the other
three tiles of each proposed footprint are tested; the origin's building and zone
are not candidate-tested. The first accepted arrangement reaches class2/sector3
renewal. A rejected arrangement performs no draw and requires no selection tables.

Class3 tries anchors `(x,y),(x-1,y),(x,y+1),(x-1,y+1)` in that order. Each requires
eight perimeter candidates with ceilingAE; the center is deliberately not tested.
It then tries the source's outside road-corner rules:

| Outside point relative to selected anchor | Allowed XBLD IDs |
| --- | --- |
| (-1,+1) |23,27,28,2B |
| (-1,-3) |24,28,29,2B |
| (+3,-3) |25,29,2A,2B |
| (+3,+1) |26,2A,27,2B |

Original bounds guards precede these reads. An eligible ring without an accepted
road corner continues to the next anchor. An accepted ring visits offsets
`(0,0),(0,-1),(0,-2),(1,-2),(2,-2),(2,-1),(2,0),(1,0)`. Each live XBLD above8B
triggers anchored splitting. Earlier splits can replace later cells with IDs8A/
8B, so the port rechecks each byte instead of collecting an initial removal list.
It finally renews class4/sector3 at the selected anchor.

Final renewal's interior margin is narrower than candidate eligibility. Earlier
splits and their draws therefore commit when final placement is a successful
edge no-op. An actual resource/index/undefined-marker failure instead rolls back
the whole call, including private prefix work. Read-only altitude and independent
game/feedback random streams remain unchanged.

## Native evidence and discriminating controls

probe_win32_growth_expansion.py pins the executable SHA256 recorded in growth.md.
It executes the whole candidate, split and expansion functions, actual renewal,
count-aware tile writes and CRT. Only the CRT TLS pointer is supplied externally.
Code ranges/call thunks, stack/coordinate-argument writes, maps/counters and CRT
state are guarded; return/stack balance and unchanged ALTM are checked.

The1104 pure cases cover all byte IDs, signed thresholds, requested-word bits,
height/zone masks and bounds using distinct target/background cells. The1096
mutation profiles cover all256 class1 neighbourhood masks, all16 combinations
of independently valid class3 anchors, road corners, threshold boundaries and
isolated field mismatches, varying origin heights, raw rotations and signed
edges. All eight cleanup positions are exercised in24 isolated cases each;
24 two-split cases leave order-sensitive bytes outside the final footprint.
These distinguish reordered or omitted cleanup as well as incorrect first-choice
selection. Live-ID and final-edge-no-op cases retain earlier child work.

Four independent stack fills agree on traces and every byte of the49700-byte
mutation packet: XBLD/XBIT/XZON,256 building-count words,16 sector-count words and
CRT state. C++ compares the complete packet's FNV reference and draw count. The
corpus reaches889 original instructions; each recorded matrix contains7459
candidate calls,504 split calls and2642 actual renewals. No original payload or
new game-asset values are committed.

All1104 pure cases and17 validation/resource controls run asset-free. Controls
include invalid origins/markers, unused-resource no-ops, raw rotation, rejection
after a legal earlier split, missing final anchors, and successful edge no-op
after earlier cleanup. Configured-provider assertions prevent the asset-enabled
mutation matrix from silently skipping. Array-length assertions reject stale
reference headers.

Fresh-context Astra design review clarified origin validation. Separate code and
native-reference reviews found candidate ties, composed threshold boundaries,
untested cleanup positions and hash-only fill equality gaps. Corrected fixtures
close them. Both reviewers independently replayed all248 added profiles and
confirmed anchor priority, field rejection, cleanup coverage and observable split
order. Neither found a production discrepancy or remaining substantive issue.

Full Debug/Release builds pass all88 CTests (156.45s/40.59s). Asset-free Debug
passes the1104 pure cases,17 controls and configured-provider checks; its native
mutation matrix is intentionally omitted. Final focused Debug checks, exact
generated-header comparison, Python compilation and whitespace checks pass.
Original tables/resources are unchanged from the preceding verified37-table,
62-resource-test increment.

## Remaining work

This supplies expansion selection and its mutations, not the full staggered RCI
pass. Demand/class-state weighting, scan-accounting updates, maintenance decline
and caller scratch still require source-ordered composition before growth3..18
is enabled. Headless multi-year evolution and live MFC acceptance remain open.
