#pragma once
#include <cstdint>
#include <string>

namespace sc2k::sim {
struct CityModel;
class SimulationState;

// Overlay the typed file fields on an owned copy of the committed planes.
bool StoreCityFields(CityModel& city, const SimulationState& state,
                     std::uint32_t steps, unsigned speed, std::string& error);
}
