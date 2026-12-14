#pragma once
#include <string>
namespace sc2k::sim {
struct CityModel;
class SimulationState;
class StatisticsScratch;
// Complete native0045AD35 in recovered substage order. Requires explicit prior
// maps and initialized active-count ownership. No RNG or census/person totals.
// Rejection preserves city, metadata and scratch; success publishes them together.
bool RefreshStatistics(CityModel& city,SimulationState& state,
    StatisticsScratch& scratch,std::string& error);
}
