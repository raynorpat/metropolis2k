# Staggered city evolution: access prerequisites and remaining scan

Target: Win95 simdemo.exe SHA256
4aa2e3a2c11cea2ceb0a2475042623bdcddbbc631d4fc874bf51fadb4fd58ff0.
Source listings:00429D26,0042B083,00448D3D,00448BAA and their listed callees
under work/decomp_win32/simdemo.exe. The access helpers below have CPU reference
evidence; the enclosing scan flow is recovered source analysis, not yet an
executed complete growth trajectory.

## Scheduling and scan branches

Phases3..18 call00429D26 with `(phase-3)/4,(phase-3)%4`. The first coordinate
is outermost; each advances by4 until128. Each valid phase visits1024 tile
positions, covering the city once across16 scheduled calls. The scan caches
rotation-selected corner mask004B08F8 and the population/counter comparison at
entry. It reads each position's XZON and XBLD before its branch. It resets the
native dirty top004B394C to-1000 after the scan.

| Branch | Source behavior and required continuation |
| --- | --- |
| Zone0 | Above XBLD1C, feedback gate precedes account10..15 maintenance; accepted decline can replace a tile, clear XBIT80, replace a2x2 footprint, or invoke actual removal and a notice. Cached original XBLD still governs subsequent special processing when reached. |
| Zone0 special | Powered ED/F8 expansion gates, or FB..FE reserved-anchor XMIC occupancy refresh. The latter uses coarse maps, power/water flags and a0..12 clamp. |
| Zones1..6, XBLD below70 | Below1D,00448D3D transport proximity must pass before the shared candidate block. Other below70 tiles do not enter that block. |
| Zones1..6, XBLD70 or above | Rotation/high-nibble mask gates entry; class/state tables select growth, decline and renewal branches. |
| Zone7/8/9 | Sector-specific building selection and secondary airport/seaport paths; distinct conditional CRT draws and placement fallbacks. |
| Other zones | Underground maintenance has its own feedback gate, eligible XUND IDs, account14 predicate and removal/underground-writer paths. |

The shared RCI block calls0042B083 first. Failure bypasses00448E20 and sets
growth/decline weights to0/4000. A successful power predicate still requires the
actual transport search00448E20 with zone, class and limit100. That search can
write traffic and utility counters; proximity is not a substitute for it.
Afterward native class/state branches update scan totals and conditionally call
0042BF8F,0042B1FD,0042B630 or0042B8C7. These invoke footprint, count, zone,
anchor and flag mutations, so a complete implementation cannot swap XBLD alone.

## Implemented access helpers

HasGrowthPowerAccess is complete0042B083. It reads XBIT40 at the center, then
negative first coordinate only when x>=2, negative second only when y>=2,
positive first only when x<127, and positive second only when y<127. Each read
has native bounds checks. Thus center1 does not see neighbour0 in the negative
direction, but center-1 can see0 in the positive direction. No RNG or mutation.

HasNearbyGrowthTransport is complete00448D3D. It visits24 offsets initialized
by00448BAA: cardinal distances1..3, four unit diagonals and the eight2/1 mixed
offsets. It excludes the center and2/2 diagonals. Signed16 addition precedes
coordinate bounds. Accepted XBLD IDs are1D..2B,3F..46,4B/4C,5D..60,EC/ED/E9.
This is eligibility only; it performs no traffic search or random draw.

probe_win32_growth_access.py executes both original functions and the actual
offset initializer with its point constructors. Guarded code ranges are exclusive
to the active phase, XBIT and XBLD have separate backing planes, stack writes are
bounded, and input planes remain unchanged. Negative controls reject entry into
the inactive power predicate during initialization and transport capture.
Two stack fills agree across8788 power cases and38150 transport cases, including
every XBLD ID at an interior center, boundary centers, independent neighbour
placements, rejected surrounding cells, unrelated XBIT bits and signed extremes.
The run visits221 distinct original instructions. C++ tests hash the native
per-position results and add direct asymmetric-edge controls.

Fresh-context Astra review found the initial probe allowed power code during
other phases and aliased the two map planes. Both were corrected; the two
negative controls and regenerated native values pass, with no further substantive
review findings. Full Debug/Release builds pass85 CTests (117.88s/30.24s).
Asset-free Debug GrowthAccess passes. Python compilation, native fixture value
comparison and whitespace checks pass. This verifies the two access helpers,
not the unscheduled enclosing growth scan.

## Remaining work

M1-36/37 remain open for actual transport traversal, candidate weighting and
selection. Placement, decline, recovery, infrastructure maintenance and all side
effects must follow in their source order before phase3..18 is enabled. Native
accepted/rejected sector and footprint trajectories are still required. The demo
starts at9610; its first next tick is growth phase11, so live Session migration
must wait for this complete path rather than skipping it. CSimcityDoc retains its
previous clock until then. Long-run headless and live M1 acceptance remain open.

## Transport implementation follow-up

growth-transport.md now records the implemented complete00448E20 gameplay
kernel and verified original rules provider. It compares404 native profiles,
including modes0..13, every destination mask bit, positive transit usage and
backtracking after queue eviction. The native uninitialized root-cost byte is a
required explicit input; actual caller policy remains unresolved. Growth selection
and mutations remain unscheduled, and no whole-scan or live equivalence is claimed.

growth-building-mutation.md adds complete renewal, abandonment/subdivision and
F7 conversion primitives with count-aware tile writes.1112 native profiles cover
their maps, counters and random states; selection, expansion and maintenance still
need composition before the staggered scan is enabled.

growth-expansion.md now records complete candidate eligibility, anchored splitting
and expansion through those actual mutations. Native anchor ties, threshold/
field boundaries, all cleanup slots and order-sensitive child work are covered.
The surrounding RCI weights/accounting, maintenance and complete pass remain open.
