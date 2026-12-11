#pragma once
#include "sim/OriginalTables.h"
#include <string>
namespace sc2k::sim {
struct CityModel;
class SimulationState;
class Random;
struct GrowthBuildingInput {std::int16_t x,y,buildingClass,sector;};
// Original0042B1FD: class1..4, sector0..4. Uses the live state's rotation only
// for reached multi-cell anchors. Class1 residential requires valid XVAL access.
// Other edge no-ops retain the original draw/division before coordinate checks.
// No occupancy gate is added. Failure preserves all city/state/random owners.
bool RenewGrowthBuilding(CityModel& city,SimulationState& state,Random& random,
    GrowthBuildingInput input,const std::optional<GrowthBuildingTables>& tables,
    const std::optional<CornerMarkers>& corners,std::string& error);
// Original0042BF8F: split tests the full32-bit word for nonzero; nested draws
// and partial in-bounds perimeter work commit even when the final placement is
// an edge no-op. An unrecognized class is a no-op before any resource or RNG use.
bool AbandonGrowthBuilding(CityModel& city,SimulationState& state,Random& random,
    std::int16_t x,std::int16_t y,std::int16_t buildingClass,std::int32_t split,
    const std::optional<GrowthBuildingTables>& tables,
    const std::optional<CornerMarkers>& corners,std::string& error);
// Original0042B630: fixed F7 block, zone erased after count-aware writes; no RNG.
bool ConvertGrowthF7Block(CityModel& city,SimulationState& state,
    std::int16_t x,std::int16_t y,const std::optional<CornerMarkers>& corners,std::string& error);
}
