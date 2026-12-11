#pragma once
#include <string>
namespace sc2k::sim {
struct CityModel;
class SimulationState;
// Phase2 coverage substage. Clears both fields, preserves native per-tile scan
// order, policy additions, funding narrowing, stencil clipping and saturation.
bool RebuildCoverage(CityModel& city,const SimulationState& state,std::string& error);
}
