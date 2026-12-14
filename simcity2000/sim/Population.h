#pragma once
namespace sc2k::sim {
class SimulationState;
// Native0045896E..00458A3B integer global outputs only. Consumes current retained
// scan counters; no scan production, demand, demographic mutation or RNG.
void FinalizeCensus(SimulationState& state);
}
