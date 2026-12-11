# Complete monthly callback00458959

`tools/probe_win32_monthly_callback.py` directly executes the pinned Win95 demo
from `00458959` through its original `RET` at `004591FF`. It does not concatenate
isolated block outputs. The C++ `UpdateMonthlyCallback` matches137 joint native
captures, including eight supplied-seed runs on `DEMOCITY.SC2` saved inputs.
This completes this callback's composition, not the entire dispatcher phase21
or M1-30 finance recovery.

## Order and publication

|Order|Original scope|C++ operation|
|---|---|---|
|1|opening `0041E9FA(this,0)`|`Phase21MusicCallback`|
|2|`0045896E..00458D84`|`FinalizeCensusAndDemand`|
|3|`00458D84..00458EBA`|`UpdateTerrainTiles`|
|4|`00458EBA..0045911D`|`UpdateAdvisories`|
|5|`0045911D..00459181`|`UpdateScheduledUnlocks`|
|6|`00459181..004591FF`|`UpdateWeather`|

All operations share one explicit RNG instance. The original caller discards
the opening callback's numeric return; its conditional CRT draws remain
observable downstream. The native numeric availability setter executes; only
toolbar/menu presentation leaves are adapted. C++ stages city, simulation
state, RNG and unlock/presentation output together. A late failure publishes
none of them. Callers supply live speed, playback DWORD and signed16
base-year/elapsed-year/season snapshots without another calendar owner.

The dispatcher's next calls are demographic `00459429` and graph history
`0040F3DC`. They remain outside this callback. Schedule phase21 still rejects
until that complete ordered boundary and its environment are wired and tested.
Session city-change publication must include XBLD when integration is enabled.

## Native evidence

Executable SHA-256:
`4aa2e3a2c11cea2ceb0a2475042623bdcddbbc631d4fc874bf51fadb4fd58ff0`.
Demo SHA-256:
`9c4c6e3698c6c3754c8add96bceb9514f6ae03da77475b07d6c27ab59fe42da4`.
Native artifacts stay ignored under `work/m1/monthly-callback-native`.

Only environment adapters supply CRT TLS, mapped FS:0 SEH, IsIconic, and the
two checked availability presentation leaves. The harness checks returned
stack, preserved EBP/EBX/ESI/EDI, restored SEH, unchanged x87 CW027F, allowed
instruction/write ranges, untouched XBIT/XZON/playback and inactive notice
slots7/8. Each case repeats identically. All five subsequent block entry points
occur exactly once in order. The corpus reaches1028 distinct instructions.

Each17207-byte packet contains XBLD16384, building counts512, sector counts32,
census/demand82, notices72, unlock years34, masks72, additional mask2, group
count2, weather4, CRT4, menu count4, toolbar request1, unlock index2. Little
endian packing follows native owners; see `summary-bindings.md` for50B4/A and
4010/B. The C++ test checks independent native per-case fingerprints.

The128 synthetic profiles combine asymmetric tile/flag/zone planes, native
counts, shared policy effects, support/graph inputs, signed calendar extremes,
weather aliases, speed/playback states, suppression and unavailable-resource
flags. They reach0/1/2 music draws,2/3/4 terrain draws,12/14 advisory draws,
one unlock and one weather draw. Tile writes range0..2. Presentation includes
none, one menu refresh, or toolbar5 followed by two menu refreshes. Isolated
component captures retain their wider edge-case coverage.

Eight demo profiles use actual saved maps, counts, census, summaries, graph
heads, weather, account rates, policies, years and messages. They explicitly
supply CRT seeds0..7, playback0, transport0 and connection0. Availability masks
other than saved slot5 start atA5, with additional/group poison values;
notice priorities/decays use pinned original resources. These are controlled
entry inputs, not live post-load snapshots. Full-open availability refresh
remains a separate integration obligation.

One additional native profile makes notice7 highest priority so its parameter
survives. Review found that the initial synthetic fixture assigned controlA
instead of controlB, and demo injection read MISC22 instead of MISC23. Original
`00458F1A` reads controlB at004B2DBC. The corrected fixtures use that owner;
the new test failed with the old binding and now verifies parameter34 from
controlB1234 while controlA5678 remains distinct. Previous final queue hashes
had concealed the mismatch because notice7 was displaced.

The128 synthetic packets have combined FNV1a `38C24B82`; all137 packets have
`EBD64379`. The notice-parameter profile has `FD33B31B`. Two final-weather
rejections verify rollback after demand/tile/advisory mutations; case20 also
reaches an unlock and toolbar/menu requests before rejection.

## Reproduce

```powershell
python tools/probe_win32_monthly_callback.py --exe work/win95/simdemo.exe --out work/m1/monthly-callback-native
cmake --build build --config Debug --target simcity2000_monthly_callback_tests -- /verbosity:minimal
ctest --test-dir build -C Debug -R '^MonthlyCallback$' --output-on-failure
```

No original executable, city or table bytes are committed. Asset-free builds
exercise transactional rejection and explicitly skip unavailable native parity.

Validation: all38 CTests pass in Debug and Release; the asset-free
MonthlyCallback test passes. Fresh-context review identified the regional-control
fixture issue above. After correction, the reviewer independently reproduced
the surviving-notice native fingerprint and found no remaining actionable issue.
