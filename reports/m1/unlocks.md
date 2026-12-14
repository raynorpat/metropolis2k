# Scheduled year unlocks and availability refresh

Status: native `0045911D..00459181` recovered and implemented as
`Availability.cpp::UpdateScheduledUnlocks`, including the full numeric effects
of0045A5E2 and004353DD(4,1). GUI leaves are explicit presentation requests.
Terrain/rubble and complete00458959 integration remain open.

## Native scan and transaction

Consume exactly one CRT draw. If its low3 bits are nonzero, return with no unlock,
resource lookup or refresh. Otherwise scan the17 signed16 years at004B4030 from
index0 upward. A due entry is nonzero and at most
`signed16(baseYear) + signed16(elapsedYears)`, added as signed32. Do not narrow
this sum to16 bits. Negative saved years remain nonzero and can be due.

Select at most the first due entry. Before clearing it, call notice insertion:
indices0..6 announce ID4 with parameter equal to the index;7..16 announce ID5
with parameter index−7. Then clear the selected year to0, refresh availability
and stop scanning. Suppressed/unavailable notice resources do not skip clearing
the year or numeric refresh. If no entry is due, do not recompute availability
merely because its saved masks or group count are inconsistent.

`UpdateScheduledUnlocks` receives calendar values from the single live clock,
plus explicit `NoticeInsertionInputs`. It stages the complete state, CRT and
`UnlockEffects`; all publish together on success. Missing priorities at a reached
unsuppressed announcement or missing masks at a reached refresh fail without
publishing the draw, notice, year clear or presentation effects. Closed gates and
no-due scans succeed without table assets. Game and feedback streams are untouched.

Successful no-unlock calls publish an empty outcome. Failure preserves the
caller's previous outcome, matching the state/RNG transaction boundary.

## Numeric setter after the earlier initializer

The earlier `SimulationState::InitializeAvailability` deliberately implements
the prefix through0045A6CE, before its first setter call. It copies all original
masks except slot5, derives the additional mask and group count, and applies the
special-area branch. That prefix remains separately tested and unchanged.

The full refresh then calls004353DD(4,1). The original signed comparison at
004353F1/004353F9 bypasses the setter when milestone004B3C10 is **signed-less
than6**, or when newly computed group count004B672C is zero. Otherwise it ORs
bit4 (`0x10`) into mask5 at004D18B4. Existing mask5 bits survive; this call never
clears bit4. Raw milestonesFFFF/8000 are negative and bypass this numeric change.

If the old mask5 was zero, this setter requests toolbar item5 marking before
writing the mask. It requests a menu refresh after the write. The outer0045A5E2
always requests one further menu refresh. Thus outcomes are:

| Condition | Mask5 effect | Presentation sequence |
| --- | --- | --- |
| no unlock | none | none |
| setter bypassed | preserved | menu |
| setter active, old mask5 nonzero | OR10 | menu, menu |
| setter active, old mask5 zero | becomes10 | toolbar5, menu, menu |

`RefreshAvailability` composes the existing prefix and this numeric setter.
`AvailabilityRefreshEffects` exposes the toolbar flag and exact menu request
count. A presentation consumer marks toolbar5 first when requested, then handles
the menu refreshes. Engine state does not acquire a duplicate GUI-control owner.

The native UI leaves are00406D3C (forwarding to toolbar metadata marking) and
00406D93 (menu/control presentation, including UI selection state). They are
not executed headlessly; requests represent their presentation work. This does
not claim that their window/control side effects are implemented or reproduced.

## Original instruction oracle

```powershell
python tools/probe_win32_unlocks.py --exe work/win95/simdemo.exe --out work/m1/unlocks-native
```

The pinned-image probe executes the actual scan, notice insertion, full
availability routine and numeric setter. It supplies private CRT TLS and mapped
SEH, and adapts the two UI leaves into recorded requests. UI adapter guards check
the exact caller return address, controller pointer and toolbar argument5.
All original mask changes execute before output capture; the setter is not
replaced by an assumed no-op.

It checks the block endpoint/frame/stack, restored SEH, exactly one CRT draw,
at most one selected index, announcement/refresh correspondence and presentation
order. Instruction entries/writes are guarded; reads are not allowlisted. Helper
instruction lists use the existing linear decoder through each return.

Fifty-four cases run twice, executing217 distinct original instructions. All17
unlock indices, all eight gate buckets, signed calendar extremes, negative years,
milestone boundaries, raw mask5 values, group availability, policy/special-area
branches, notice suppression and original priorities are included. The captured
193-byte output packs:

* 17 signed16 years,18 raw32 masks, additional masku16, group counti16;
* all nine8-byte notice records and CRTu32;
* menu countu32, toolbar flagu8 and selected indexi16 (−1 means none).

| Fixture | Native FNV1a | Evidence |
| --- | --- | --- |
|0 |345DCCF1 |index0, one menu request |
|1 |68D1BB49 |closed gate, no lookup/refresh |
|24 |85D2A0B0 |index16, notice5/9 |
|28 |B0EE1FD7 |sum−65536, no due signed16 year |
|29 |E0F3E391 |sum65534, first32767 year due |
|31 |EC9DE35A |milestone5 skips mask5 setter |
|32 |2A1C4B00 |milestone6, empty mask5, toolbar5 plus two menus |
|33/34 |EC9DE35A |rawFFFF/8000 signed milestones bypass |
|36 |24FA80E4 |old mask5=1, OR10, two menus |
|39 |FD1F97D1 |milestone6 but zero groups bypasses setter |
|40/41 |3ED5B19F |announcement suppressed, numeric refresh still occurs |
|42 |C91FE936 |actual original priority provider |
|51 |50AB1342 |all four groups available; setter and toolbar request |

`test_unlocks.cpp` compares all supported native outputs, verifies unused streams,
treasury and initialization metadata, and checks missing-priority/mask failure
without changing previous output effects. Asset-free runs match native closed-gate
and no-due outcomes and reject reached unavailable resources transactionally.
They do not substitute synthetic masks for the original provider.

Negative probe controls reject outside-root output, source alias and changed
image while preserving prior references. A patched in-memory negative control
changes the toolbar argument to6; the presentation adapter rejects it rather
than accepting an arbitrary UI call. Python compilation and diff checks pass.
Independent static review found no actionable correctness finding in the scan,
numeric setter, adapter boundary, effect order, transaction or fixture equivalence.
All36 CTests pass in Debug and Release, and the asset-free Unlocks checks pass.

## Full-open numeric integration and remaining live gates

`SimulationState::Load` retains the pre-setter metadata initializer.
`SimulationSession::Load` now applies the full numeric refresh and offers its
presentation output after successful publication. `open-availability.md` records
actual open CALL00427364 through return00427369,33 native cases and the failing
load regression. The prefix's mask5-preservation checks remain distinct from the
complete refresh's conditional bit4 write.

The scheduled kernel now participates in complete00458959 and phase21; see
`monthly-callback.md`, `phase21.md` and `session.md`. Session advancement requires
an explicit runtime environment and returns presentation requests only from a
committed step. Frontend consumption remains open.
This does not complete M1-30 or the M1 exit gate.

`availability-setter.md` now recovers general004353DD, including feature aliases,
enable/disable behavior, exact feature4 gating and ordered frontend requests
with mask snapshots. Full refresh reuses it for(4,1), retaining the existing
native fingerprints. Phase22 composition remains open.
