# Session-owned runtime neighbor names

`SimulationSession::Load` now derives the four neighbor kinds from its candidate
`SimulationState`, resolves the verified original resources, and prepares the
runtime names before initial utility work. A successful load publishes names
with the city, state, clock and availability effects. Any rejected load leaves
the previously committed names and session unchanged. `NeighbourNames()` exposes
a const view only while a city is loaded.

The128 bytes at original004B3958 belong to the executable's uninitialized
`.bss` section (RVA000B0000, virtual size41172, raw size0). A newly constructed
session initializes its corresponding application buffer to zero. City reloads
preserve bytes after the new terminating NUL. `Reset()` unloads simulation state
but retains this application buffer; constructing another session creates a
fresh buffer. This is an explicit session lifecycle contract: Reset does not
claim to emulate every original application's close/new-city UI path.

The recovered load path0042812B overwrites each slot through NUL, without clearing
the suffix. Other direct decompilation references include the equivalent load
body00402711, new-city setup00409F06/004013B6, the first-neighbor Ocean adjustment
004266A2/004023BA, and label readers0044012B/00402EE1. New-city generation and UI
editing paths remain outside this saved-city-load increment. Original sources
use the pinned executable identity documented in `neighbour-resources.md`.

The name buffer has application lifetime because it is independent of saved
city data. Tick candidates do not mutate it. The session stages copies during
loading and assigns the owner only after all existing open calculations succeed.
The headless renderer can now consume `NeighbourNames()` alongside normalized
`State().labels`, without fabricating neighbor text or changing either PRNG.

Tests verify fresh Ocean records and zero suffixes, four distinct kinds against
their exact resource bytes, retained suffixes after shorter-name reloads, and
retention across Reset/load. A deliberately oversized fourth name rejects after
the earlier three candidate names have changed: committed names, city identity,
calendar, all three random streams, pause state and availability output remain
unchanged. The existing real DEMOCITY session load also passes with this new
initialization step. A read-only review found no production defect; its request
for per-side byte checks was incorporated.

The test first failed on the missing session accessor, then passed after
implementation. Phase23 publication and its enclosing callbacks remain open.
No additional plan task is marked complete by this ownership increment.

All57 CTests passed in Debug and Release. After strengthening the per-side
assertions, the affected session test was rebuilt and passed in Debug, Release
and the asset-free configuration. Whitespace checks pass.
