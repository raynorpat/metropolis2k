# Headless committed gameplay encoding inventory

The `sc2k-gameplay-v1` projection is implemented in
[GameplayEncoding.cpp](../../simcity2000/tools/GameplayEncoding.cpp). It encodes
committed numerical owners, not a restartable save of an in-flight operation.
The report envelope will separately record attempted work, stop/failure, pending
callbacks/decisions, provenance, policy and diagnostics. The subsequent [report format](headless-report-format.md) supplies canonical
JSON validation and comparison. Protected publication is covered by the
[ReportFiles contract](headless-report-publication.md).

## Wire rules

The version tag is a byte string with uint32 little-endian length. Integers use
the explicit width of their declared field and little-endian order; signed
integers are encoded modulo2^width. Booleans are one byte0/1. Each array/string
has uint32 element/byte length, including nested arrays. Optional fields have a
one-byte presence tag followed by their value only when present. No padding,
pointers, enum object memory or host `size_t` is copied. Locale and label strings
retain their byte content, including embedded NUL; no locale-dependent conversion
occurs. New or reclassified numerical owners require a version bump and review.

## Inventory, in serialization order

| Owner | Gameplay payload | Outside gameplay payload |
| --- | --- | --- |
| Calendar/RNG | All5 CalendarSnapshot fields as uint32; raw game/CRT uint32 and feedback uint16 | Live speed, heartbeat/pacing counters |
| CityModel | ALTM, XTER/XBLD/XZON/XBIT; optional XUND/XTXT/XMIC/XTHG, XTRF/XPLT/XVAL/XCRM/XPLC/XFIR/XPOP/XROG, with presence and complete contents | MISC, CNAM, XLAB, XGRP, name, chunkCount: retained loader snapshots/metadata; source file hash is provenance |
| CitySettings | All9 members, preserving raw words | None |
| SavedCityControls | mode, rotation, difficulty, milestoneIndex | rememberedSpeed: saved pacing snapshot |
| SavedViewport | centreX/centreY: consumed by Statistics and EventSelection | x/y/zoom: saved display fields |
| SavedEvents | All4 members | None |
| SavedFeedback | All7 members | None |
| SavedSupport | All7 members | None |
| CensusState | population, accumulator, all8 scan totals; optional period with3 sector units and decrease/increase; demand, adjacent5 words, all16 counts | None |
| DemographicState | All20 complete cohorts and3 selected summaries | None |
| MessageHistory | All6x5 article bytes, all9 notices including2 words/4 bytes each | None |
| RegionalDemandState | Both quantities, both controls, previous total, all4 complete neighbours | None |
| SimulationState independent counter/weather | native004B2FF0 and all4 weather bytes | None |
| UtilityState | Presence and all11 members | None |
| Remaining scalar/map summaries | waterLevel; all4 StatisticsTotals | None |
| AvailabilityState | years17, specialAreaState, masks18, additionalMask, unlockedGroupCount, initialized | None |
| Typed normalized data | Complete16x52 graphHistory,256x25 labels; optional16 graphMaxima; all256 buildingTileCounts | Raw XLAB/XGRP snapshots are not their authoritative runtime owners |
| Industry/accounting | All11 complete industries; treasury, settlementLatch, bondCount, all50 interest rates and sum; all16 accounts including both12-value histories; policeStrengthModifier | None |
| Names/scratch | Complete4x32 neighbour-name records and full128x128 signed16 scratch in x-major/y-inner order | No substitute coarse view; overlapping views are not independently duplicated |
| Phase0Inputs | Presence; annual query word and complete mutable locale bytes; numeric redraw fields | Opaque redraw bufferBound bitmap presence |
| GrowthInputs | Presence; all9 EntityCreationRuntime members; numeric redraw fields | Opaque redraw bufferBound bitmap presence |
| DirtyRedrawRuntime | dirty/traversalClip/rasterClip rectangles, shadowMode, redrawWord, all4 diagonal bounds | bufferBound is only written by numeric drawing; read by host ownership/validation, not future numerical work |
| Phase22Runtime | Presence; countdown and all ScenarioGoals fields/arrays; all5 TerminalRuntime words | None |
| Phase23Runtime | Presence; shadowMode and complete dirty rectangle | Immutable sprite metrics belong to configuration asset provenance |
| Phase24/EventSelectionRuntime | Presence; signed32 x/y | None |

MISC is consumed by SimulationState/SimulationClock at load, not as a live input
to current passes. XLAB/XGRP are normalized into typed labels/history at load.
CNAM/name/chunkCount have no numerical readers. Source snapshots must still be
identified by the report input hash; their exclusion does not discard provenance.
Rotation is retained because rendering can mutate numerical XTXT/RNG owners.
Full numeric redraw state is conservatively retained for subsequent traversal.
Shared redraw projections in phase0/growth/23 repeat the same Session owner;
the capture adapter obtains them synchronously from the committed Session.

The payload does not encode transaction candidates, monotonic callback IDs,
driver attachments, pending continuation stacks, or Session failure/stop latches.
They are operation diagnostics/outcomes, not committed gameplay snapshots.
Report comparison must check outcome/count/configuration/contract in addition to
this payload, and validate all human summaries against it. A payload digest alone
is insufficient to establish equal runs or replayability.

## Hash and compiled table provenance

SHA-256 uses Windows CNG, with the documented Open/Create/HashData/Finish/Destroy/
Close lifecycle, and checked status returns. File hashing streams64KiB chunks;
error paths return no digest. No simulation PRNG is accessed. Official guidance:
[Creating a Hash with CNG](https://learn.microsoft.com/en-us/windows/win32/seccng/creating-a-hash-with-cng),
[BCryptCreateHash](https://learn.microsoft.com/en-us/windows/win32/api/bcrypt/nf-bcrypt-bcryptcreatehash),
[BCryptHashData](https://learn.microsoft.com/en-us/windows/win32/api/bcrypt/nf-bcrypt-bcrypthashdata).
CNG-owned object allocation requires Windows7 or later, already compatible with
the modern build host. Hashing is isolated in the runner library, not the core.

CMake hashes the exact generated `manifest.json` after successful table extraction
and compiles that64-character digest into the runner. An asset-free configure
has no identity, regardless of stale generated files. Runtime paths and sprites
cannot replace this compiled identity; their independent hashes remain later
report configuration/provenance. No original lookup-table data is committed.

## Evidence scope

Tests exercise literal byte vectors (including signed extrema, embedded NUL,
array length and optional absence versus zero), SHA-256 empty/abc/million-a
vectors and streamed file hashing, missing/directory input failures, UI-only
invariance, independent mutations across all principal state owners, and
runtime presence/content, and a loaded synthetic Session capture with all five
runtimes. Pausing/heartbeating that Session preserves the committed payload. A
fixed independently assembled default fixture digest pins the structure; a
distinct-valued prefix pins calendar/RNG order. The mostly-zero fixture is not
proof of every same-width field ordering. The table digest is checked against the actual
configure-time manifest; asset-free testing requires absence. Report round trips and an independent JSON/hash verifier now pass; relocated
executable and alternate runtime sprite acceptance remain
to be covered by the runner/report integration tasks.
