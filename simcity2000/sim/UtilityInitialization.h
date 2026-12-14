#pragma once

#include <string>

namespace sc2k::sim {
struct CityModel;
class SimulationState;
class StatisticsScratch;
class Random;

// Native004292BA only: utility rebuilds, terrain accumulation and initial counters.
// Supplied scratch is an explicit input, never an inferred allocator default.
// Transactional across city flags, typed state, scratch and random streams.
// Does not recount buildings or claim complete session initialization.
bool InitializeUtilityState(CityModel& city, SimulationState& state,
    StatisticsScratch& scratch, Random& random, std::string& error);
} // namespace sc2k::sim
