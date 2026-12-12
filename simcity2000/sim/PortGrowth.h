#pragma once
#include "sim/SpecialZonePlacement.h"
#include "sim/EntityCreation.h"
namespace sc2k::sim {
struct PortGrowthSelection
{
    std::int16_t primary;
    std::optional<std::int16_t> fallback;
};
// Count-based production decision from00429D26 for decoded zone8/9. Normal
// signed building counts, widened addition/doubling and division toward zero.
// Other decoded zones have no port selection. No admission draws/mutation.
std::optional<PortGrowthSelection> SelectPortGrowth(const SimulationState& state,std::uint16_t zone);
// Complete selected zone8/9 tile through0042AC67 with actual placement/creation.
// Other local zones are no-ops, not substitutes for their eventual scan branches.
// Runtime is explicit; no frame movement/count recount or scheduling is added.
// Validation errors preserve city/state/vehicles/random/dirty/effects together.
bool UpdatePortGrowthTile(CityModel& city,SimulationState& state,
    EntityCreationRuntime& vehicles,Random& random,DirtyRedrawRuntime& runtime,
    std::int16_t x,std::int16_t y,const TileDirtyEnvironment& environment,
    const SpecialZoneResources& resources,EntityCreationEffects& effects,std::string& error);
}
