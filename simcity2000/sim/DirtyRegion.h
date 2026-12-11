#pragma once
#include "sim/MarkerSprite.h"
#include <array>
namespace sc2k::sim {
struct DirtyRedrawRuntime;
struct EntityDirtyTables
{
    std::array<std::int16_t,17> minimumZoom{}; // Original004CFF38.
    std::array<std::uint8_t,17> upper{},lower{},halfWidth{}; // 004D00A0/B8/D0.
};
struct EntityDirtyEnvironment
{
    std::int16_t zoom=0,originX=0,originY=0;
    MarkerRectangle clip;
    std::uint32_t automaticInvalidate=0; // Active-view DWORD+142.
};
struct EntityDirtyEffects{bool invalidateActive=false;}; // Whole active window, erase=false.
// Numeric00443C05 for a retained XTHG slot0..39 and entity type0..16. A reached
// geometry calculation supports zoom0..3, the initialized local width table.
// Inactive/minimum-zoom/out-of-map records exit before geometry validation.
// Updates only dirty rectangle and signed-word diagonal bounds. The entity,
// city, RNG, rendering scratch and other runtime fields remain read-only.
// UnionRect has native empty-rectangle behavior; top==-1000 instead copies the
// raw entity rectangle. Type5/6 length subtracts from minimum-sum on every
// visible call, including when the preceding minimum comparison did not update.
// Unsupported/missing reached owners preserve runtime and previous effects.
bool UpdateEntityDirtyRegion(const CityModel& city,int slot,DirtyRedrawRuntime& runtime,
    const EntityDirtyEnvironment& environment,const EntityDirtyTables& tables,
    EntityDirtyEffects& effects,std::string& error);
}
