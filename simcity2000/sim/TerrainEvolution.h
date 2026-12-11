#pragma once
#include <string>
namespace sc2k::sim {
struct CityModel;
class SimulationState;
class Random;
// Native00458D84..00458EBA: XBLD changes and original incremental counts, not
// XTER/elevation editing. Commits city, state and CRT together. Uses cached
// source IDs, exact conditional draws and repeated same-tile edge writes.
bool UpdateTerrainTiles(CityModel& city,SimulationState& state,Random& random,std::string& error);
}
