#pragma once
#include "sim/SpecialZonePlacement.h"
namespace sc2k::sim {
class Random;
struct MilitaryGrowthSelection
{
    std::int16_t primary;
    std::optional<std::int16_t> fallback; // Reached only after native acceptance0.
};
// Production selection primitive from00429D26 modes2/3/4, using signed16
// sector counts and source integer arithmetic. No admission draw or mutation.
// Other raw special-area bytes have no such count-based selection.
std::optional<MilitaryGrowthSelection> SelectMilitaryGrowth(const SimulationState& state);
// Complete selected zone7 tile through0042AC67, composing actual special-zone
// placement. Mode5 F9 is unconditional except on existing F9. Modes2/3/4 own
// exactly one CRT admission draw. Non-zone7 and other modes are local no-ops;
// the full scan must still execute its actual other-zone paths separately.
// City/state/random/dirty/effects publish together; unsafe owners/resources
// preserve all outputs. Outer scan setup, scheduling and live UI remain separate.
bool UpdateMilitaryGrowthTile(CityModel& city,SimulationState& state,Random& random,
    DirtyRedrawRuntime& runtime,std::int16_t x,std::int16_t y,
    const TileDirtyEnvironment& environment,const SpecialZoneResources& resources,
    TileDirtyEffects& effects,std::string& error);
}
