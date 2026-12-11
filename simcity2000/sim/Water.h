#pragma once

#include <cstdint>

namespace sc2k::sim {
struct CityModel;
class SimulationState;

struct WaterResult
{
    std::uint32_t rawSupply = 0; // Native004B1FAC budget units, including stored water.
    std::uint32_t nativeMetric = 0; // Native004B50B8; may exceed100.
    std::uint16_t capacityPredicate = 0; // Native004B3FDC, based on loaded F4 count.
};

// Original00454F2E/0045539D. Uses supplied power flags; publishes only XBIT.
// No RNG, recount, clock advancement or live session field publication.
WaterResult RebuildWater(CityModel& city, const SimulationState& state);
} // namespace sc2k::sim
