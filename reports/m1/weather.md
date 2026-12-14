# Phase21 weather transition

Status: native tail `00459181..004591FF` recovered and implemented as
`Weather.cpp::UpdateWeather`. It is not yet wired as a successful full phase21;
terrain/rubble, notice aging/advisories and scheduled availability still remain.

## Native contract

`004B3FE8` is the current signed16 season, derived by the single clock as
`((month+1)%12)/3`. The saved unsigned8 condition is004B400C. Compute the row
`int(season)*12 + condition`; consume one actual CRT draw, use `draw&7` as the
column and read one byte at `004C38F0 + row*8 + column` as the new condition.
The verified transition table has48 rows of eight bytes, all values0..11.

Three independent unsigned byte averages follow:

| Output owner | Native byte | Original target table |
| --- | --- | --- |
| supportA |004B39E0 |004C3A70,12 bytes |
| supportB |004B3A0C |004C3A80,12 bytes |
| supportC |004B3FD4 |004C3A90,12 bytes |

Each output is `(oldUnsignedByte + target[newCondition])/2`, truncated unsigned.
The sum is0..510; no signed byte interpretation or floating point participates.
Names retain the saved support owners; this work assigns no temperature, rain
or wind units. Existing power/water/event consumers retain their meanings.

The native code checks neither season nor saved condition. The implementation
validates the **combined row**0..47 rather than independently normalizing either
input. This preserves valid raw saved-state aliases: season0/condition12 is
row12, season−1/condition12 is row0, season−20/condition255 is row15, and
season0/condition47 is row47. Out-of-table rows fail transactionally; do not read
adjacent PE bytes as additional guessed weather rows. No table-clamping or
condition default is introduced.

The API receives season as a value from its caller, adding no clock owner to
simulation state. It stages the four-byte weather state and CRT together;
unavailable tables or unverified indices leave both unchanged. Game and feedback
streams are untouched. No current census period or city map is needed.

## Original data provision

`OriginalWeatherTables` supplies four hash-pinned payloads through the existing
caller-supplied original-data pipeline. Only addresses, shapes and identities
are committed; generated arrays remain ignored.

| Payload | VA / bytes | SHA-256 |
| --- | --- | --- |
| transitions |004C38F0 /384 |1ec99c8a43657376fa91b17d071cfc3529ff0ab6ab6f4672f41f79ce4bf562aa |
| supportA |004C3A70 /12 |219948cb30b001b5a042a14ce9b66aa568153650616badb6747bc65bc7dadbba |
| supportB |004C3A80 /12 |881298e2456a49b83f61c201fdf49ec6b09b5dbfa204814dc79f9ddb091a10f7 |
| supportC |004C3A90 /12 |1abacf12ef7e448927e5ab50182d06f9f93ba4d6383ac4729ffcedb3a813e213 |

All four validate before generated-header/manifest replacement. The current
configuration must successfully generate data to enable the provider; a stale
header in an asset-free build does not enable it. Provider tests fingerprint
all compiled bytes; Python checks validate emitted bytes and manifest provenance.

## Native oracle and checks

```powershell
python tools/probe_win32_weather.py --exe work/win95/simdemo.exe --out work/m1/weather-native
```

The probe executes the original tail through RET with an explicit parent frame
matching00458959's prologue. It checks saved EBP/EBX/ESI/EDI and returned ESP.
Original CRT code runs; only0047F4AB is adapted to private TLS. Instruction
entries and writes are guarded; reads are not allowlisted. Season and table data
are read-only. Helpers use the established linear instruction decoder.

There are1,156 cases, each repeated: all48 rows, eight first-draw buckets and
three support profiles (all0, all255, mixed17/129/254), plus four valid aliases.
Seeds3/1/6/4/9/2/0/10 cover buckets0..7; actual native CRT state verifies each
selected bucket. All cases execute45 distinct original instructions and consume
exactly one CRT draw. The bucket assertion guards the claimed draw coverage.

`weather.bin` contains8 bytes per case: supportA, supportB, supportC, condition,
then little-endian CRTu32. `weather.json` records inputs' hashes, combined rows,
draw counts, output fingerprints and the12 season/support-group fingerprints.
The C++ test compares those independent group fingerprints and all four alias
fingerprints, covering every transition cell with each support profile. It also
verifies unused streams and rollback for five invalid combined-row inputs.

Negative probe controls reject outside-root output, source alias, a changed
image while preserving the previous manifest/binary, and five invalid rows.
Python compilation and diff checks pass. Independent static review found no
concrete issue in the source mapping, oracle, grouped fingerprints, table data,
transaction or alias handling; the reviewer did not independently run the tests.
All33 CTests pass in Debug and Release,39 Python extractor checks pass, and the
asset-free Weather/SimulationState checks pass with the stale generated header
retained. These results verify this isolated transition, not the complete phase.

## Remaining integration

This transition runs after terrain/rubble handling, notice aging/insertion,
advisory selection and the conditional signed-year unlock scan inside00458959.
`notice-aging.md` now implements the aging callee and its original decay resource;
`advisories.md` now implements selection and shared insertion; the scheduled
unlock scan and numeric setter are now implemented in `unlocks.md`. Earlier operations
consume preceding CRT draws; future phase integration must
pass the resulting stream into this kernel, not restart it from a seed.
Availability's numeric refresh already exists, but the scheduled scan and
announcements still need equivalent-boundary captures. Full00458959 will then
compose with complete00459429 and graph history in dispatcher order. M1-30 and
the overall M1 exit condition remain open.
