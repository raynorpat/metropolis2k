# Growth train/ferry admission

GrowthVehicleQuota and UpdateGrowthVehicleTile implement complete selected
zone0 ED/F8 branches of00429D26 through next-tile0042AC67, composing actual
train/ferry neighbor creation and their route, allocation and random helpers.
This does not handle the other zone0 maintenance branches or schedule a scan.

## Admission and quotas

Both IDs own an initial46F668 Feedback(128) draw. Its result does not suppress
vehicle admission: for these IDs, the wear branch rejoins the same suffix.
Only XBIT0x40 on the source tile reaches46F582. This helper masks its next
feedback word with3, so the second gate is Feedback(4), not Feedback(64).
The signed normal-count quota is read only after that gate returns zero.

ED compares signed runtime trains against signed buildingTileCounts[ED]/4;
F8 compares signed runtime ferries against signed buildingTileCounts[F8]/9.
Division truncates toward zero, strict equality skips creation and negative
saved/runtime words retain their native signed interpretation. Military census
sectors and other IDs' normal counts do not supply these quotas.

Admitted ED calls actual4455C4, which reads neighbor rules before testing the
direct train cap. Admitted F8 calls actual4453D9, whose own counter>=4 guard
returns before reading any neighbor rule or map owner. Consequently ED quota6
with five trains still requires rules, while F8 quota5 with four ferries can
succeed without them. Beginning with three ferries and four wet neighbors can
create four and finish at seven. All child Game/Feedback draws retain source
ordering; no CRT draw, dirty geometry or audio callback is introduced.

## Ownership and errors

The tile API owns the initial feedback draws; the future full scan must not
pre-draw them. It skips nonzero zones and IDs<1D before random access. Other
zone0 IDs reject explicitly because their actual maintenance still belongs to
other branches. Coordinates must be owned before accessing map arrays.

Parent random state is staged while real children retain their validated atomic
contracts. A missing reached table, marker or entity owner rolls back parent
draws and all candidate child work. Earlier guards skip later owners. State
counts, building/flag/zone/pipe maps and unrelated city fields remain read-only;
successful callbacks publish only their entity/marker maps and vehicle counters.

## Native evidence

`tools/probe_win32_growth_vehicles.py` verifies the original executable SHA256
`4aa2e3a2c11cea2ceb0a2475042623bdcddbbc631d4fc874bf51fadb4fd58ff0`
and runs the actual parent, both gates, both neighbor callbacks, route helpers,
allocator, Game and Feedback instructions. Only active-view lookup is an adapter;
no numerical result or draw is substituted. Source table bytes are decoded from
the caller-supplied PE, never embedded in tracked fixture source. Distinct
synthetic rules supply the asset-free half of the same parent corpus.

The1040 profiles include both IDs,32 signed count/runtime pairs, eight gate/map/
pool variants and original/synthetic tables, plus16 coordinate/flag cases.
They include first-gate-zero/nonzero,
all four second-gate results, source power, raw zone high bits, strict quota
boundaries, negative truncated division, both child caps, normal exhaustion,
reserved-slot train births, blocked neighbors and failed routes. Other vehicle
counters and count-owner entries deliberately differ to expose wrong-owner use.
The powered-neighbor/unpowered-source API control proves center-only power.
Additional native calls at(17,29) and edge(2,124) prove coordinate forwarding,
while XBIT04/BF/44/FF distinguish the power mask from nonzero/mixed flags.

Native literal16874-byte packets contain XTHG480, XTXT16384, Game state,
Feedback word and both vehicle counter words. All other map/count owners are
checked read-only. Parent saved registers, stack/frame boundary, exact code/write
ownership and low-word child coordinates are guarded across four fills. The
source second-gate return, exact AX quotas at42A211/42A27D and ordered calls are
recorded separately, so quota
admission is observed even when a child cap yields no final mutation.

C++ compares whole-packet FNV32, all streams and unchanged map/count owners. Its
production quota primitive is independently checked against the exact native
quota and child entry when the gate passes. Public controls verify eight rollback scenarios,
including an earlier failed train candidate's draws; six ownerless cap/gate
successes; seven unsupported/coordinate paths; and the quota primitive's remaining
ID domain. Surviving planes are compared before absent owners are restored.

Fresh-context gpt-6.2-astra/high design/code reviews confirmed the gate masks
and requested cap-specific lazy ownership, widened owner discrimination,
quota-read ordering and adjacent-power rejection. Reference review additionally
requested exact quota values, coordinate forwarding and unrelated XBIT bits;
those findings were applied. All1040 native parent cases repeat across four
fills with literal packets and traces. The capture reaches637 distinct native
instructions. C++ full-packet hashes, scalar quotas, streams and read-only owner
checks match. The original1024 packets remain byte-identical after adding the
16 boundary cases. Final data:`work/m1/growth-vehicles-verified` (ignored).
The new C++ integration test compiled red before adding the implementation.

Both complete application/test builds pass. All97 CTests pass in Debug(168.85s)
and Release(40.40s). The asset-free suite passes all520 synthetic parent profiles
and22 API/domain controls. No new original table is required.

## Remaining M1 scope

FB..FE metadata maintenance, highway/tunnel removal, other underground work,
complete staggered growth scan, frame runtime/movement, live Session/MFC migration
and multi-year acceptance remain required. The41 original tables and scheduled
phases are unchanged by this increment.
