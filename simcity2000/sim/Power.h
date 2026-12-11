#pragma once

#include <cstdint>
#include <optional>
#include <string>

namespace sc2k::sim {
struct CityModel;
class SimulationState;
class Random;

struct PowerResult
{
    std::uint32_t unboostedCapacity = 0; // Native004B1FB0 budget units, including root revisits.
    std::uint32_t loadMetricPercent = 0; // Native004B3650; not percentage of tiles powered.
};

// Original00458117/00458250. Uses loaded weather/policy inputs and the CRT stream.
// Success publishes XBIT/RNG together. Undefined solar weather returns no result
// and preserves the supplied city/RNG. Session cadence/publication is separate.
std::optional<PowerResult> RebuildPower(CityModel& city, const SimulationState& state,
    Random& random, std::string& error);
} // namespace sc2k::sim
