#pragma once

#include <cstdint>

namespace sc2k::sim {
struct CityModel;
class StatisticsScratch;

// Native00429351..00429520: after initial utilities, before building recount.
// Adds to supplied scratch, ORs XBIT08 at native half-resolution coordinates,
// and returns the native active-tile count. No seed/default or utility rebuild.
std::uint16_t AccumulateTerrainSupport(CityModel& city, StatisticsScratch& scratch);
} // namespace sc2k::sim
