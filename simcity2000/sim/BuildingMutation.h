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
// Original0042C151: query one valid anchor nibble, map it using rotation's low2
// bits, and perform four ordered class1/sector4 renewals. Bad origin/marker rejects
// atomically instead of reading undefined native memory/stack. No corners needed.
bool SplitGrowthFootprint(CityModel& city,SimulationState& state,Random& random,
    std::int16_t x,std::int16_t y,const std::optional<GrowthBuildingTables>& tables,std::string& error);
struct GrowthExpansionInput {std::int16_t x,y,buildingClass;std::uint16_t zone;};
// Complete0042B8C7: fixed candidate order, source corner-road tests, live perimeter
// splitting and actual sector3 renewal. Classes outside0..3 are no-ops; rejected
// candidates need no resources/draws. Classes1/3 require a valid altitude origin.
// A successful final edge no-op retains earlier split work. Any error rolls back
// all city/state/random work, including earlier private child mutations.
bool ExpandGrowthBuilding(CityModel& city,SimulationState& state,Random& random,
    GrowthExpansionInput input,const std::optional<GrowthBuildingTables>& tables,
    const std::optional<CornerMarkers>& corners,std::string& error);
}
