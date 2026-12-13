#pragma once
#include "sim/CityModel.h"
#include <optional>
#include <vector>

namespace sc2k::sim {
class SimulationState;
class Random;
enum class UtilityKind { Coal, Hydro, Oil, Gas, Nuclear, Wind, Solar, Microwave, Fusion,
                         Pump, Tower, Treatment, Desalination };
struct UtilitySite { UtilityKind kind; int x,y; };
struct UtilitySpec {
    const char* name;
    int id, size, cost;
};
const UtilitySpec* UtilityOption(const SimulationState&,UtilityKind);
std::optional<std::vector<int>> UtilityFootprint(const CityModel&,const SimulationState&,UtilitySite);
// Only invoked on a private session candidate.
enum class UtilityPlacement { Placed, Blocked, Opposed };
UtilityPlacement PlaceUtility(CityModel&,SimulationState&,Random&,UtilitySite);
}
