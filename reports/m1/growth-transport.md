# Growth transport search

FindGrowthTransport implements the gameplay outputs of original00448E20:
connection result, CRT stream, coarse XTRF additions and three utility-use counters.
It follows the original depth-first/backtracking algorithm rather than BFS.
The original point/queue memory is ephemeral scratch; later traced consumers reset
their own traversal, and00429D26 reads the result without consuming that scratch.

## Source behavior

The fixed24 neighbour order chooses the first road, EC, ED or E9 start. A successful
start resets the native queue and consumes the first CRT draw to select a direction
stride of1 or3. Each search attempt draws another initial direction and rotates
through at most four remaining mask bits. Class/load1 reduces the signed limit
by its arithmetic quarter, including negative limits. Other loads retain it.

Fourteen modes retain surface road, bridge, terrain-height, highway, transit,
rail and underground transitions. Destination matching uses the raw input-zone
word from the14-word table and the target XZON low nibble. Off-map success checks
the current tile's FA XTXT marker. A destination is not pushed onto the path.

Each push saves the parent's remaining direction mask, the new mode and the low
byte of cumulative cost. Backtracking restores those bytes, including truncation
of larger costs. Highway modes3/7 constrain the continuation direction. Mode11
resets its mask to15; other modes use the verified continuation lookup.

On a connection with positive load, the retained path is popped in reverse.
Modes0/1/3 add the signed16 load to their XTRF cell using unsigned16 addition and
255 saturation. Repeated visits to a coarse cell each contribute. Encountered
path modes11/10/8 respectively add the load once to004B1200/004B11A4/004B11A0,
with native32 wrapping. Nonpositive loads still search and consume CRT but do not
publish traffic or usage. A failed search can consume CRT without changing maps.

## Explicit native scratch boundary

00449952 reads `[EBP + depth -625]`. When depth returns to1, this is `[EBP-624]`,
the uninitialized first byte of the cost array. Deeper cost entries are assigned
when pushed. GrowthTransportInput therefore requires rootBacktrackCost explicitly;
there is no default zero. Native capture varies the rest of the stack independently
while supplying this byte. Actual growth-caller scratch policy remains a gate for
live scheduling; these tests do not claim that the caller's byte has been recovered.

The queue has512 slots and511 retained entries. The512th push evicts the root;
that moved head persists after backtracking. TraversalQueue now supplies native
back-pop/peek operations, including reading an initialized root slot after logical
eviction. The mode workspace remains valid through depth512. A push to513 is
rejected before native local-array corruption. Rejection publishes no model,
random or connection result, even if prior private work consumed draws.

Missing XTRF/XTXT/XUND, utilities, rules or an unverified input-zone index also
reject without publication. No out-of-bounds native table behavior is invented.

## Rules and native evidence

OriginalGrowthTransportTables decodes the48 bytes at004D03F0: four signed16 X
directions, four signed16 Y directions, fourteen unsigned16 destination masks,
and four continuation bytes. The extractor pins their SHA256 to
af077a90958abfe0b38c083856fb700c54ce1f1cc5c24af0e5d9d8a339134921.
Only ignored generated data contains the table values. The original provider
remains absent in asset-free builds.

probe_win32_growth_transport.py pins the executable hash from the parent growth
report. It executes the whole traversal, actual offset initializer, point setters,
queue helpers and CRT. Only CRT TLS access supplies a scratch pointer. It checks
active-phase code ranges, bounded stack/argument/global/traffic writes, original
return/stack balance and read-only map preservation. Raw queue bytes and indices
are scratch, excluded from the gameplay packet. That packet contains the result,
CRT state, all three counters and every4096 XTRF byte.

The404 profiles run with four independent stack fills and explicit root bytes.
398 complete normally; six stop before the first depth513 push and require atomic
rejection from C++. The run covers894 original instructions and all14 modes.
Tests include all224 source/destination zone combinations, signed loads/limits,
zero-work and no-start cases, failed routes, cost restoration, traffic saturation,
transit counter wrapping and depth512/513. The zone matrix fills the entire zone
plane with the tested nibble so nearer background cannot hide a mask bit.

Positive rail and underground fixtures exercise their actual increments. The long
dead-end fixture with seed1 backtracks511 times after root eviction, connects after
898 draws and leaves root traffic at250. Seed0 connects immediately in two draws
and raises it to252. These distinguish preserving the moved head from rebuilding
the path. Seven rejection controls compare post-call optionals, utility presence/
counters, all random streams and the connection result without restoring inputs.
They run even without original assets.

Fresh-context Astra design review corrected the scratch-byte address and ring
capacity model. Separate implementation and native-reference reviews found test
gaps in transit completion, ring backtracking, rejection observation and zone
mask discrimination; corrected fixtures now distinguish each. Both final reviews
found no remaining substantive issues. No production traversal mismatch was found.

Full Debug and Release builds pass all86 CTests (121.43s and30.52s). Debug needed
the identical build retried outside the sandbox after recurring MSVC LNK1235;
no source or artifact deletion was needed. Asset-free Debug passes all seven new
rejection controls; its asset-backed matrix skips explicitly. Both resource suites
pass61 Python tests. The extractor produces36 verified tables. Native regeneration
matches the checked-in fixture exactly, with Python compilation and whitespace
checks passing.

## Remaining integration

This helper is not scheduled as a replacement for incomplete growth. Candidate
selection, class/state weighting, footprint mutation, decline and maintenance
still need their actual source flow. Recover the caller's root-cost input before
claiming native live equivalence. M1 headless multi-year and live exit conditions
remain open.
