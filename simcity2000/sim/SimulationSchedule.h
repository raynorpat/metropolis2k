#pragma once

#include <string>

namespace sc2k::sim {
struct CityModel;
class SimulationState;
class Random;
class StatisticsScratch;

// Native first root for diagnostics. Compound phases retain their full future gate.
const char* PhaseEntry(unsigned phase);
// Only recovered, implemented phases may succeed. No substitute/no-op pass path.
bool ExecuteSimulationPhase(unsigned phase, CityModel& city, SimulationState& state,
    StatisticsScratch& scratch,Random& random, std::string& error);
} // namespace sc2k::sim
