# Road, rail and small-bridge maintenance wear

UpdateGrowthRoadRailBridgeWear composes the supported zone0 paths of00429D26
through the next-tile boundary with original feedback admission, selected funding
and count-aware tile writes. It requires no assets or callbacks. It remains
unscheduled until the other paths and complete staggered scan are composed.

## Classification and admission

The native road test precedes rail. The effective supported partition is:

| Path | Effective IDs | Account |
| --- | --- | --- |
| Road |1D..2B,3F..46,4B..4C,5D..60 |10 |
| Rail |2C..3E,47..48,4D..4E,6C..6F |13 |
| Small bridge |49..4A,4F..50,61..69 |11 |

These are29 road,27 rail and13 bridge IDs. In particular45/46 use the road
account. An independent PE-backed classifier execution over every ID1D..FF
confirmed all69,14 highway-removal IDs and144 other IDs. The later3F..42 removal
block is shadowed by the earlier road predicate; no observed classifier input
reaches it. No invented route to that block is added.

Owned coordinates are required. Nonzero zones and IDs below1D skip before
random access. Other zone0 IDs reject atomically in this restricted helper;
their real removal/entity paths still need implementation. In the eventual full
scan, every zone0 ID>=1D owns exactly one admission draw, including unsupported
paths. The full owner must route first or transfer admission, never draw again
when invoking this helper.

## Funding and mutations

Actual0046F668 advances the feedback state, zero-extends its16-bit result into
the native DWORD, then returns its low7 bits. Thus admission is Feedback(128),
not a four-way gate. A nonzero result skips funding and mutation. This draw
still occurs before full-funding and odd-bridge fast paths.

MaintenanceFunding supplies the existing signed16 selected-rate semantics.
Road/rail use Ordinary; bridges use EvenCoordinates. Only DrawRequired consumes
CRT for the `%100` comparison. Signed rate100 skips that CRT draw. Other rates
that necessarily preserve, including32767, still consume it. Native inputs are
not clamped to a UI percentage range.

Ordinary decline draws replacement1..4, calls00435488's count-aware port, then
clears only XBIT80 at the origin. XBIT4 does not suppress this replacement draw.
Bridge decline visits `(x,y),(x+1,y),(x,y+1),(x+1,y+1)` in order. Each XBIT4 cell
becomes0 without a draw; other cells draw1..4. Flags and zone bytes remain
unchanged. Each neighbour's own zone controls building versus sector counting,
including zone7 neighbours. Even origin parity ensures all four coordinates
remain owned, including the126/126 edge case. Candidate city/state/random owners
publish together after every reached writer succeeds.

## Reference evidence and tests

`tools/probe_win32_growth_wear.py` pins executable SHA256
`4aa2e3a2c11cea2ceb0a2475042623bdcddbbc631d4fc874bf51fadb4fd58ff0`.
Each case starts at the actual parent entry00429D26 and stops at0042AC67 with
verified EBP/ESP. Feedback, CRT and the count-aware writer execute unchanged.
Only active-view/TLS pointer lookups are adapted; their call thunks are checked
against the PE. Allowed code/writes are bounded and the zone plane is immutable.

The1248 profiles cover all69 IDs across16 funding/feedback/parity variants,
plus144 bridge cases with every four-cell XBIT4 combination, three seeds, edge
origins and neighbour zone7 counting. Nonuniform planes and wrapping raw counts
make unrelated writes and field/order mistakes observable. Full-funding and odd
parity cases start with feedback64, so the required advance to128 is observable.
Feedback2 distinguishes the128-way gate from a mistaken four-way gate. The
high-bit feedback branch, signed rate narrowing, strict equality and optional
replacement draws are covered.

Four stack fills compare every byte of the49704-byte gameplay packet, per-stream
call counts and ordered writer arguments. This is not a combined instruction
trace. The packet contains XBLD/XBIT/XZON, building/sector counts, CRT and the
zero-extended feedback DWORD. The C++ harness independently constructs fixtures,
compares output hashes and stream states, and checks the untouched game stream.
All native comparisons also run with original assets disabled. Fifteen explicit
API controls cover successful mutations, preserved fast paths, nonzero-zone and
low-ID skips, unsupported IDs and invalid-coordinate rollback.

## Verification and remaining work

The final reviewed1248-profile capture passes over four fills and365 distinct
instructions. Its installed header matches the generated reference exactly.
All native profiles and15 API controls pass with original assets disabled.
All90 Debug CTests pass in163.27s and all90 Release CTests pass in34.46s,
including rendering and launch smoke tests. Python syntax, whitespace and
fresh-context design/code/reference reviews pass after adding observable
feedback fast-path and low-ID admission controls. Resource extraction remains
unchanged at37 verified tables. Highway removal, remaining
non-RCI entity/special-zone paths, full scan composition, live Session/MFC
migration and multi-year M1 acceptance remain open.
