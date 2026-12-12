# Train and ferry entity creation

`EntityTransport` implements complete4476CA eligibility,447AE8 direction search,
4454AB direct ferry,4453D9 ferry neighbors,445634 direct train and4455C4 train
neighbors. It composes the actual first-free allocator and independent Game and
Feedback streams. These operations do not execute dirty geometry or audio.

## Native behavior

Eligibility first checks owned coordinates, then XTXT<201. Raw kind10 accepts
the original surface rail sets, including5A/5B; all other signed-word kinds
read XUND before checking pipe IDs or the6C..70 surface bridge alternative.
The direct train source gate is narrower: exactly2C..35, coordinates2..124,
signed train count<5 and marker zero. A marker200 is route-eligible but cannot
be a train source. Direction search always draws Game(2), chooses its original
ordered offsets, adds candidate coordinates with signed16 wrapping and returns
the first usable direction0..3 or-1. Train creation owns Feedback(4) before
direction search owns Game(2). A failed route commits both draws normally.

Train creation performs three allocations without checking zero. With0,1 or2
free records it can write reserved slot0, repeatedly in the exhausted case.
Writes retain source order under aliasing: a final trailer can overwrite a
slot0 locomotive's kind and target bytes. The last unaliased trailer's byte2
is never initialized; bytes8/9/11 remain intact. The head marker can be201 when
the head allocation is0. This still returns native-created1 and increments the
signed-word counter. Train neighbors stop on the first native-created1.

Direct ferry creation allocates before tile access. An exhausted pool returns
without validating coordinates, reading XTXT or drawing. A free slot requires
XBLD zero before reading XTXT zero, then owns Feedback(3), writes a type9 record
and increments its word count. Direct ferry has no counter or water gate.
Ferry neighbors test signed count<4 once, then visit all four source offsets,
requiring water flag0x04 and marker zero. A call beginning at count3 can create
four ferries and finish at7. Later normal allocation exhaustion retains earlier
births. No fabricated repeated count gate or capacity policy is added.

## Owners and table policy

EntityCreationRuntime now includes native ferry004D1860 and train004D1868 words.
These remain explicit runtime inputs; no count is inferred from saved XTHG.
Validation errors roll back owned maps, counters, all random streams and public
output sentinels. This includes a later train neighbor failing after an earlier
candidate consumed both draws. Earlier gates skip later owners. The transaction
commits only XTHG/XTXT and ferry/train counters, preserving unrelated city data
and the backing storage of its long name string.

Two pinned blocks add EntityTransportTables and its optional original provider:

| Source | Size | SHA256 |
|---|---:|---|
|004D0108 neighborhood/locomotive words|48 bytes|`e9e5be38ffd74ba584ca4944edb6e3807c45b48f74b1b963c71ebd45c8c5b234`|
|004D01A0 direction orders/offsets|24 bytes|`f0142f1edc3ef461422230fc942734aada3b3d88047bb5c750bf7d325370c729`|

The provider has41 tables with full supplied assets. Original values are read
from the supplied, hash-verified executable and generated only under ignored
generated_simulation directories. Neither the probe nor tracked C++ tests embed
the original blocks. Configured builds assert original-provider availability.
Asset-free builds explicitly skip896 original table-dependent fixture profiles;
they run928 table-free native profiles and84 distinct synthetic profiles across
all six operations, plus the API controls. Synthetic rules deliberately differ
in all ten arrays and include successful signed16 coordinate wrapping and
locomotive byte wrapping with unaliased records.

## Evidence and review

`tools/probe_win32_entity_transport.py` verifies executable SHA256
`4aa2e3a2c11cea2ceb0a2475042623bdcddbbc631d4fc874bf51fadb4fd58ff0`
and runs all numeric instructions, without host adapters or substituted results.
Four stack/register fills check literal packet equality, root argument and
callee-saved canaries, return/stack boundaries and exact code/write ownership.
The feedback generator's original DWORD write is allowed while its published
logical state is a word. Native route helpers and all three allocator calls run.

The1908 profiles cover every surface/pipe byte, raw kind words and marker gates,
direction priority and failed searches, source-coordinate boundaries, signed
counter limits, zero through three free slots and exhausted-pool aliasing,
multiple-neighbor success/refusal, all synthetic arrays and successful wrapping.
The16876-byte packet includes XTHG, XTXT, Game/Feedback states, both counters and
the formal result word. C++ compares its full FNV32 packet hash, result, streams
and unchanged surface/pipe/flag maps. The CRT state remains unchanged. Literal
native packets remain in ignored work/m1; committed reference data are hashes
and observable results/draw counts. Fifteen public API/identity controls use
nondefault output sentinels and check surviving planes before restoring absent
fixture owners, so restoration cannot mask failed-call mutations.

Fresh-context gpt-6.2-astra/high design/code/reference reviews identified hidden
synthetic-table aliasing, missing successful wrap cases, provider absence masking,
rollback snapshot restoration, unrelated name-storage invalidation and embedded
original table values. Those findings were applied. The reference reviewer
independently checked both source digests and all archived packet hashes, replayed
selected profiles under four fills and demonstrated that changing each of the
ten synthetic arrays affects observed native results. New extraction tests
failed before implementation; all78 extraction/name checks now pass.
The complete1908-case capture was regenerated after changing original fixture
rules from literals to PE decoding; all literal packets, JSON trace rows and
reference hashes stayed unchanged. The final data are under ignored
`work/m1/entity-transport-provenance`. The capture reaches476 distinct native
instructions. Its explicit validators require successful wrapping, slot0 alias
results, blocked-marker/counter draws and four births from an initial ferry3.

The complete Debug build passes on retry and the Release build passes. All96
CTests pass in Debug(165.89s) and Release(39.70s). The asset-free EntityTransport
suite passes its1012 native/synthetic cases and15 API/identity controls. All78
table extraction/name checks pass, and the generated manifest has41 tables.

## Remaining M1 work

Parent growth admission for train/ferry, other zone0 and underground maintenance,
full staggered scan, frame runtime/movement, live Session/MFC migration and
multi-year deterministic acceptance remain open. This increment adds no scheduled
phase and does not complete M1.
