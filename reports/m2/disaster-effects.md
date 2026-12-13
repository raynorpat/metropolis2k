# M2-22 Disaster effects

## Execution and timing

[Disaster routing](disaster-routing.md) supplies the pending word, map
coordinates, target selection and dispatch roster. The Windows document
calls SimulationSession::AdvanceEmergency after a completed city step and
on subsequent emergency frames. Each frame works on a candidate snapshot.
A failed effect or utility rebuild leaves the committed city, clock and
random streams intact. The M1 numeric runner retains its selection-only
contract.

The demo's idle dispatcher at 004763A6 and its frame scheduler at
0047787C use two cadences.

* A heartbeat admits a hazard scan. In mode 2 the existing pacing code
  alternates eligible beats below Swallow. Entering an emergency at
  Swallow selects Cheetah. The calendar stays fixed during the emergency.
* Entity movement uses a strict elapsed-time check. A successful motion
  pass schedules the next deadline 30 ms from the current sample. The
  view's frame requests a 31 ms timer while a moving incident is present.
  A late callback advances once. Pausing stops both passes.

The map draws hazard colors and entity labels from the live XTXT and XTHG
records. Timers belong to the MDI frame and follow the active city.

## Effects

0044DEC6 consumes a pending incident, then 004505AB scans XTXT in
X-major order. A marker written ahead of the scan can act again on that
pass. A tile that disappears during its own visit still counts toward
activity for the frame. The last active scan can therefore precede
cleanup by one heartbeat.

| Event | Original entry | Model behavior |
| --- | --- | --- |
| Fire | 0044F83A | Ignition clears local traffic. Spread checks water, occupancy, building type and fire coverage. Damage can ignite the rest of a footprint. |
| Flood | 0044EA75 | Shoreline or flat fallback seeds, 60-scan countdown, downhill or level propagation, recession and building damage. |
| Rioters | 0044F514 | Two directional markers traverse roads and rubble, interrupt traffic and can start fires. |
| Pollution | 0044F4B7 | Contamination moves toward lower terrain, with random movement on flat terrain and feedback-driven decay. |
| Earthquake | 0044FA2C | A 65 by 65 sweep draws before clipping to the map. Eligible hits can ignite or destroy buildings. |
| Tornado | 0044FF16, 00446B30 | Kind 15 damages the occupied tile, changes direction and can move twice over open terrain. |
| Monster | 0044FCBB, 004465CA | Kind 5 descends, travels, attacks, climbs and exits. An adjacent military unit can force retreat. |
| Meltdown and microwave accident | 0045011B, 00450413 | Plant search followed by a damage and contamination sweep or a moving ignition path. |
| Volcano | 0044F1C7 | Terrain raises draw from a temporary 25,000 balance. The real treasury is restored after the eruption. |
| Fire storm, mass riots, major flood and contamination | 0044EF53, 0044F09B, 0044E94B, 0044E837 | Spiral ignition or repeated population-scaled starts. The large riot and flood reuse the individual site searches. |
| Hurricane | 0044E46B | Rotation chooses the incoming edge. Initial damage and flooding precede a 50-scan wind countdown. |
| Air crash | 0044F701, 0044594D, 00446433 | A descending aircraft turns and transitions to a three-frame explosion with conditional ignition. |

The movement helper at 0044398D uses offsets from 0 through 16 inclusive,
restores the covered XTXT byte on departure and skips occupied cells.
XTHG kinds 5, 6, 15 and aircraft in state 7 keep the emergency alive.

Police and military units can disperse rioters. Engines and military
units can extinguish fires. Police have an additional feedback-gated
fire check. A completed emergency clears responder links, releases the
dispatch palette, resets the tracked entity, inserts a notice and returns
to city mode. The session rebuilds power before water so pumps see the
new powered flags.

## Evidence and tests

Run `python tools/probe_win32_disaster_frame.py --exe work/win95/simdemo.exe`
with pefile and Unicorn. The probe checks the input hash and runs the
original scan with window, redraw and audio calls stubbed and a local
CRT thread block. The test uses the same input markers, countdowns and
streams. Coordinates below start at (64,64) with feedback seed 9.

| Input | CRT seed | Result | Final CRT | Final feedback |
| --- | ---: | --- | ---: | ---: |
| Fire | 2415 | Spread west | 2990603105 | 9 |
| Flood, 60 ticks | 3 | Spread west | 471647893 | 9 |
| Riot 254 | 1 | Remain in place | 3357800067 | 9 |
| Riot 253, police west | 1 | Both remain | 415139642 | 18 |
| Contamination | 3 | Move north | 471647893 | 18 |
| Empty scan | 1 | End incident | 1 | 9 |

DisasterEffects compares all 16,384 tags and both final random states.
A separate original movement call checks a northbound aircraft skipping
a flooded tile, restoring label 3 and covering label 9. Other fixtures
exercise launch through cleanup on the same map, building count recounts,
timer wraparound, pause, responder removal and volcano funding. A saved
emergency destroys a generating tile and compares the resulting flags
and service totals with independent power and water passes. WindowLifecycle
checks the menu, heartbeat, frozen date, pause and dispatch palette in MFC.

## Remaining differences

The comparisons above cover isolated native paths. Full incident replay
parity remains unverified. In particular the monster's special attack
variants, damage to unusual or overlapping structures, regional disaster
patterns, traffic entities outside the incident and decorative random
draws can differ. Damaged structures use the recovered footprint writer
with a single-tile fallback for incomplete ownership. The service comparison
uses the existing verified network solvers. Presentation uses overlay
markers, omits sound and camera shake, and queues a summary notice with
parameter zero. The original also opens a newspaper on completion.
