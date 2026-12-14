#pragma once
#include <string>
namespace sc2k::sim {
struct CityModel;
class SimulationState;
// Complete native00449DD0, phase19. Does not produce or route trips.
bool DecayTraffic(CityModel& city,SimulationState& state,std::string& error);
}
