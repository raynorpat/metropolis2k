#pragma once
#include "sim/OriginalTables.h"
namespace sc2k::sim {
struct CityModel;
class SimulationState;
struct SpecialZoneInput{std::int16_t x,y,building;std::uint16_t zone;};
struct SpecialZoneResources
{
    std::optional<SpecialZoneTables> rules;
    std::optional<CornerMarkers> corners;
    const TileDirtyTables* tiles=nullptr;
    const EntityDirtyTables* entities=nullptr;
    const std::vector<MarkerSpriteMetrics>* metrics=nullptr;
};
// Complete0042C393, including reached0042D336, special-building004342F7,
// count/underground writes and numeric dirty geometry. accepted is the native
// return, not a promise that its child constructed a footprint: child refusal
// can retain parent preclear and zone/flag writes. Unknown IDs retain native
// success after the power gate. No random draws, scheduling or live UI adapter.
// The dirty environment's rotation is bound to state.controls.rotation here.
// Reached unsafe owner/table/metadata inputs fail atomically, preserving all
// public owners, accepted and effects. Missing resources are checked lazily.
bool PlaceSpecialZoneBuilding(CityModel& city,SimulationState& state,
    DirtyRedrawRuntime& runtime,SpecialZoneInput input,const TileDirtyEnvironment& environment,
    const SpecialZoneResources& resources,bool& accepted,TileDirtyEffects& effects,std::string& error);
}
