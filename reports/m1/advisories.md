# Phase21 advisory selection

Status: native `00458EBA..0045911D` captured and implemented in
`Advisories.cpp::UpdateAdvisories`. This block includes notice aging and ordered
insertion, ending before the unlock scan's random gate. The terrain/rubble
prefix, scheduled unlock scan and complete phase21 composition remain open.

## Inputs and original order

The block consumes the current CRT stream after terrain work. It calls the
complete aging routine00469DBA, then inserts notice1/parameter0 unconditionally.
`AdvisoryInputs` explicitly supplies insertion priorities, decay rates, raw
resource-unavailable flag004B6B74 and insertion-suppression flag004B3914.
Neither flag is inferred from optional-resource presence.

Only messages and CRT change. It reads these existing owners:

| Native input | Owner / interpretation |
| --- | --- |
|004B2DBC | raw16 regional controlB; notice7 uses its low byte |
|004B30C8+1AE | signed16 count for buildingD7 |
|004B50E0 | raw16 `feedback.sectorMask`, bits0..4 consumed |
|004B5080 /5084 /508C heads | graph4/5/7 sample0: signed32 traffic/pollution/crime |
|004B31F8 | raw32 abandoned share, compared as signed32 here |
|004B50B4 /004B4010 | saved selected supportA/B, compared unsigned |

These are the saved graph heads and summaries present before the later
demographic/history calls in the dispatcher. The kernel does not compute fresh
averages from current statistics or run graph history early.

After notice1, the selection sequence is exact:

1. Consume CRT%6. Choices1..5 insert notices11..15 with parameter0. Choice0
   consumes two more independent CRT draws: low2bits0 inserts notice6/0, and
   low2bits0 on the second inserts notice7/lowByte(controlB). The second draw
   occurs regardless of the first result.
2. If signed countD7 is positive, consume CRT%5. If that bit is set in sectorMask,
   insert notice8 with the selected0..4 parameter. Nonpositive counts skip this
   draw entirely; an empty mask does not skip the draw for positive counts.
3. For graph heads4,5,7 in that order, consume two CRT draws each. If draw&127
   is signed-less than the head, insert notices17/18/16 respectively. If the
   next draw&15 is signed-greater than the head, insert62/63/61 respectively.
4. Consume two CRT draws for signed abandoned share. Draw&63 below it inserts
   notice21; the next draw&3 above it inserts notice66. A rawFFFFFFFF share is
   signed−1, so it follows the low-value branch rather than a huge percentage.
5. Consume CRT%80 once for selected supportA. If supportA<80 unsigned, a draw
   strictly greater inserts19. Otherwise a draw strictly below supportA−80
   inserts64. Do not clamp large raw summaries.
6. Consume CRT%60 once for selected supportB. The analogous threshold60 branches
   insert20 or65. Equality on either threshold/remainder does not insert.

All these notices have parameter0 except7 and8 as specified. In the captured
corpus, the block consumes11,12 or14 CRT draws. Game and feedback streams are
untouched. Suppressing insertion does not skip draws or aging. Resource-unavailable
mode bypasses both aging and insertion, while all selection draws still occur.

## Shared notice insertion and transaction

`Notices.cpp::InsertNotice` is the numeric0046B500 contract previously translated
inside Regional. `RegionalNoticeInputs` is now an alias of the shared immutable
`NoticeInsertionInputs`, retaining its three explicit constructor arguments.
Existing regional and whole-demographic native checks verify the extraction.

Insertion checks either suppression flag before priority-resource/ID lookup.
Otherwise it validates the signed ID against the80-entry priority table, shifts
slots5..0 into6..1 while previous signed priority is less than or equal to the
new one, then writes the new8-byte record. New records precede equals. The old
slot6 is replaced even when the incoming priority is below every prior record;
there is no extra test that discards a low-priority incoming notice. Slots7/8
are untouched. Parameter is followed by threeFF bytes.

`UpdateAdvisories` stages MessageHistory and CRT, calls aging and every reached
insertion on the candidate, and publishes both only after success. Missing decay
data fails when aging is enabled, even if insertion is suppressed. Missing
priorities fail at the unconditional notice1 when insertion is enabled, without
publishing earlier aging. Invalid late active aging IDs also roll back all
candidate changes. Raw resource-unavailable mode succeeds with both optional
tables absent and invalid saved IDs, preserving the native bypass.

## Native oracle

```powershell
python tools/probe_win32_advisories.py --exe work/win95/simdemo.exe --out work/m1/advisories-native
```

The pinned-image probe executes the original block, actual aging/insertion
callees and CRT generator. Only CRT TLS and a mapped SEH chain are supplied.
It checks the endpoint/frame/stack, restored SEH chain, seven aging lookups when
enabled and zero when disabled, and preserved slots7/8. Instruction entries and
writes are guarded; reached aging/priority IDs are checked against the verified
table intervals. Other reads are not allowlisted; helper lists use the existing
linear decoder through each return.

Eighty-nine cases run twice, executing327 distinct original instructions and
reaching all21 notice IDs in this block:1,6,7,8,11..21,61..66. There are88
synthetic profiles and one original1004/1005 resource profile. The first64 seeds
exercise the random choice branches; other profiles cover signed graph extremes,
unsigned support boundaries, count/mask edge values, separate suppression flags,
negative priorities, tie ordering and disabled invalid IDs.

Output is the complete72-byte saved notice queue followed by little-endian
CRTu32,76 bytes per case. The manifest records input hashes, exact draw counts,
ordered reached notice calls, lookup IDs and output fingerprints. References
remain ignored, including original resource values.

| Fixture | Native FNV1a | CRT draws / evidence |
| --- | --- | --- |
|0 |42F40B48 |12, baseline |
|64 |EA893835 |12, signed-low graph heads |
|65 |6890F877 |12, signed-high graph heads |
|66 |D4383365 |12, rawFFFFFFFF abandoned share |
|75 |48C7DC0C |12, unsigned support maxima |
|76 |9EE7B25F |11, zero D7 count skips draw |
|81 |404D0281 |12, resources disabled |
|82 |02578B47 |12, disabled invalid saved IDs |
|83 |E99CBB02 |12, insertion suppressed; aging still runs |
|88 |D200CA30 |12, actual original notice resources |

`test_advisories.cpp` compares all88 synthetic fingerprints in both asset-backed
and asset-free builds, plus the original-resource profile when available. It
checks unused streams, graph/article/treasury preservation, missing-resource and
late invalid-ID rollback, disabled absent-resource success, and public insertion
ID80 rejection. Negative probe controls reject output/source aliases, changed
image while preserving references and three invalid active aging IDs. Probe
Python compilation and diff checks pass. Independent static review found no
concrete finding in the translation, oracle or shared insertion refactor.
All35 CTests pass in Debug and Release. Asset-free checks pass for all88 synthetic
advisory profiles and for explicit missing-table Regional/Demographics behavior.
No whole M1 task or successful phase21 schedule entry is added by this block.

## Remaining work

The next CRT draw at0045911D gates the signed-year unlock scan; it is intentionally
not consumed by this kernel. `unlocks.md` now implements that scan and full
numeric availability refresh, including mask5's setter and presentation requests.
Terrain/rubble work precedes this
block. Complete-boundary captures must establish their combined RNG/state order
before00458959 can be published as a complete phase21 callback. M1-30 remains open.
