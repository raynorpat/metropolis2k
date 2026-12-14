# Special-zone placement

PlaceSpecialZoneBuilding implements complete0042C393 with actual preclear0042D336,
the reached special-building paths of004342F7, count/underground writers and
numeric0042E439 dirty geometry. The native acceptance result is distinct from
API validation success and from actual construction. Source child refusal can
retain parent changes; unsafe owner/table failures roll back the public call.
No PRNG, full-scan scheduling or live UI adapter is introduced here.

## Admission and retained parent work

Requested zone is a raw16-bit word. Only exactly7 bypasses power access. Unknown
switch IDs return1 after this gate, even if their metadata kind is nonzero. This
includes E9. Do not mask the zone before comparisons or normalize native return1
into a claim that a footprint was built.

DD chooses a positive axis using coordinate parity and the current DD count's
low bit. Both even coordinates refuse. The first pass validates matching zones
until five cells other than DD/DE are found; existing runway cells extend the
walk. The second pass independently reads live cells. Preclear can remove an
upcoming DD, making it count as new, or remove a tile written earlier in the
same call. New DD with false desired orientation preserves its existing XBIT2;
same-orientation existing DD is untouched. A mismatching DD becomes DE and clears XBIT2. Existing
DE otherwise remains unchanged. Orientation is axis-X XOR rotation parity.

E0 chooses the first water neighbour in +y,+x,-y,-x order. It does not retry after
that direction fails perpendicular parity, any of five water/empty checks or
the terminal-only two-level depth test. After eligible-origin preclear, its land
building child may refuse. Parent zone/flag restoration and four ordered DF pier
writes still proceed. The DF flags only OR a true orientation; they do not clear
an existing false-orientation bit.

Single-cell types E1..E8/EA invoke the child only when the old building is below13.
For old5 the child refuses, but parent restoration still runs. The aligned2x2
types EE/EF/F0/F1/F2/F6 reject an anchor aboveEA and DD/DE/E0 anywhere. Only the
anchor has the aboveEA test. Their preclear reads are live and ordered anchor,
+x,+y,+xy. A non-anchor EB+ can clear the whole aligned block. Child refusal then
retains those clears and parent zone/flag writes, including at the outer ring.

F9 probes left twice and then up twice; a failed first probe is repeated at the
same coordinate. It writes nine F9/XUND22 pairs in x-outer/y-inner order and then
four corner bytes. Each reached pipe cell must be owned even where the native
building writer clips. Defined x=1 and125..127 border outcomes are retained;
unsafe negative probes or out-of-owner pipes reject lazily and atomically.

## Placement child, geometry and resource ownership

The reached child supports size1/2 special buildings only. Size2 requires every
tile in1..126; size1 permits0..127. Building IDs above1C,5,13, zone7, nonzero
terrain and XBIT4 refuse before metadata or corner resources are needed. This
intentionally means a zone7 child refuses while its parent may still accept.
Successful children set each tile's flags/building counters and clear its zone,
then set corner markers and call the complete dirty helper at the original point
before parent restoration or later DF writes.
The dirty environment's rotation is bound to the runtime state owner.

All16 building IDs reached by this child have native metadata kind0. The two new
verified blocks are pier directions004CF448/450 and the metadata lookup's actual
owned intervalC6..FF at004CFBF0. OriginalSpecialZoneTables exposes both; reached
nonzero kinds reject instead of fabricating generic metadata/name allocation.
The configured manifest now contains39 verified tables. Generated asset bytes
remain ignored. Identity/provenance and changed/truncated-block rejection tests
cover both inputs before any previous output is replaced.

DirtyRegion retains its existing reference entry points and adds nullable entity
table ownership. Tables become necessary only after a visible marker reaches a
nonzero retained entity kind; ordinary markers, inactive records and culled tiles
can succeed without them. Missing active rules or entity records rolls back the
enclosing placement, including already computed counters and dirty geometry.
Invalidation effects are ordered identical whole-window erase-false intents and
require no message-pump suspension inside the numeric transaction.

## Native evidence and verification

`tools/probe_win32_special_zone.py` pins SHA256
`4aa2e3a2c11cea2ceb0a2475042623bdcddbbc631d4fc874bf51fadb4fd58ff0`.
It executes complete0042C393 and every reached numeric child, including zero-kind
metadata lookup and actual tile/entity dirty composition. Only view lookup,
invalidation and host USER32 UnionRect are adapted. Geometry tables/metrics and
entity records are explicit synthetic inputs; placement lookup bytes remain
original. Exact helper bounds, guest writes, adapter destinations, root argument
writes, return/stack and callee-saved registers are guarded. Four independent
stack fills and register canaries compare literal66114-byte packets and ordered
selected-child arguments. This is not a combined instruction trace.

The1472 profiles execute1909 distinct instructions. They cover all switch byte
IDs and signed unknown words, raw zones, direction priority, parity, depth,
land/zone/building refusal, live preclear, outer-ring2x2 outcomes and F9 borders/
mixed counting. Active nested entity geometry produces two invalidations; an
inactive entity reaches no table. Dirty-entry zone nibbles are recorded as0,
before parent restoration. The C++ harness independently constructs inputs and
compares gameplay/counters/pipes/runtime/invalidation/native-result hashes, with
explicit read-only plane checks. Seventeen API controls add lazy-resource,
unsafe-border and late-validation rollback checks. All numeric profiles run
asset-free with explicit test-supplied rules; configured providers cannot skip.

Final1472-profile capture and asset-enabled/asset-free focused checks pass.
All72 simulation-table/name-slot Python checks pass. All91 Debug CTests pass
in143.32s and all91 Release CTests pass in34.48s, including rendering and launch
smoke checks. Syntax/whitespace checks and fresh-context design/code/reference
reviews pass after the lazy entity-table and fixture corrections. Remaining
non-RCI callbacks, highway/removal and underground
maintenance, full staggered scan, live Session/MFC migration and long-run M1
acceptance remain open.
