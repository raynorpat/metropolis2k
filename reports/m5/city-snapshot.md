# M5-02  Committed city snapshots

Call `SimulationSession::CaptureCity(error)` at a committed boundary. On
success pass the returned owned model to `CityFile::EncodeCity`. On failure
show the reason and leave the destination and document untouched. This stage
does not open a destination or change the document path.

## File ownership

`VisitMisc` in SimulationState.cpp describes the fields shared by import
and export, based on the MISC reader at 0042812B. Indices count big-endian
32-bit words. The receiving C++ type determines signedness and narrowing.
Unchanged narrow values keep their original upper bits. A changed signed
value is stored as its 32-bit two's complement. The snapshot starts as a
copy, so unassigned words and the reserved tail survive.

| MISC words | Contents |
| --- | --- |
| 0 through 9 | Version, mode, grid orientation, base year, elapsed steps (25 per month), treasury, bond count, difficulty, milestone and support |
| 10 through 30 | Four map totals, support, population accumulator, demographics, regional controls, weather, pending event, previous sector total and availability mask 5 |
| 31 through 90 | 20 cohorts of population and two support totals |
| 91 through 123 | 11 industries with demand, tax percentage and quantity |
| 124 through 387 | 256 tile counts and eight census scan totals |
| 388 through 437 | 50 signed bond rates. The active sum is derived on load |
| 438 through 461 | Four regional records, three signed demands and five adjacent fields |
| 462 through 478 | Availability years. Load rebuilds the remaining tool masks |
| 479 through 910 | 16 accounts. Each holds amount, rate, accrual and 12 pairs of monthly amounts and rates |
| 911 through 915 | Settlement latch, water level, support and special area |
| 916 through 999 | Six articles and nine notices |
| 1000 through 1018 | Policies, support, sector counts and support |
| 1019 through 1027 | Current speed (pause is 1), options and newspaper selection |
| 1028 through 1031 | Packed viewport including the 0xffff sentinel, zoom and signed center |
| 1032 through 1043 | Population, feedback, modifiers and event state |
| 1044 through 1199 | Retained verbatim |

The session owns the committed tile and statistics planes, including XMIC,
XTHG and XTXT. StatisticsScratch overlaps temporary calculation buffers.
Completed passes already publish their outputs to the city. Utility setup
recalculates service flags and the tile census on reload. Capture leaves
the game, CRT and feedback random states alone. SC2 reload uses fresh
simulation inputs and does not promise identical future random draws.

XGRP contains 16 series of 52 signed big-endian samples. XLAB uses 256
length-prefixed 25-byte records. Preserve unchanged records including their
padding. The native reader clamps to 23 bytes, so a longer edited label
must be shortened before saving. A named new city gets a Win95 CNAM prefix.
The MISC orientation describes the stored planes. Additional document
turns, pan and zoom are view state and do not rotate those planes.

## Refusals and verification

Unloaded, stopped, failed and busy sessions cannot be captured. A pending
decision or callback remains pending. Defer saving through queued or active
emergencies and active scenario objectives. Reject extra or duplicate source
chunks by comparing the input count with the represented layers before
startup. A zero count denotes a programmatically created model.

CitySnapshot builds a road and pipe, advances DEMOCITY for 25 steps, pauses,
changes taxes and policies, issues a bond and places a sign. It checks
capture purity and ownership, encodes the result, reopens the bytes in a new
session, compares persisted values and runs another 25 steps. CityFile
separately checks disk round trips. SimulationSession covers an outstanding
milestone decision. The player-facing file commands follow in M5-04.
