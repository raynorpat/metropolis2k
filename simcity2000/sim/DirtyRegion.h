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
    bool dirtyAliasesClip=false; // Explicit native004B3818 layout: clip is current runtime.dirty.
    bool editorFullRedraw=false; // Manual demolition repaints the entire map.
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
// Nullable table owner is needed only after a reached nonzero entity kind.
bool UpdateEntityDirtyRegion(const CityModel& city,int slot,DirtyRedrawRuntime& runtime,
    const EntityDirtyEnvironment& environment,const EntityDirtyTables* tables,
    EntityDirtyEffects& effects,std::string& error);
struct TileDirtyTables
{
    std::array<std::int16_t,72> surface{},underground{}; // 004CF4B0/004CF540.
    std::array<std::uint16_t,4> corners{}; // 004C3F00, raw rotation masks.
};
struct TileDirtyEnvironment
{
    EntityDirtyEnvironment view;
    std::uint32_t underground=0,labelsEnabled=0;
    std::uint16_t rotation=0;
};
struct TileDirtyEffects{std::uint32_t activeInvalidations=0;}; // Identical whole-window, erase=false calls, in order.
// Complete numeric0042E439 with actual entity expansion above. In-map tiles
// update diagonal bounds before visibility. Geometry requires zoom0..2 and a
// reached terrain entry0..71; metric indices and optional owners are lazy.
// Underground pipe metrics have no zoom offset. The original underground
// fallback top uses the height step, not projected tile Y. Preserve that rule.
// Entity markers above240 reject if visible: native slots40..54 exceed retained
// XTHG ownership. Culled tiles need no entity owner. All dirty/bound/effect
// changes publish together after successful entity expansion; the city is const.
bool UpdateTileDirtyRegion(const CityModel& city,std::int16_t x,std::int16_t y,
    DirtyRedrawRuntime& runtime,const TileDirtyEnvironment& environment,
    const TileDirtyTables& tables,const EntityDirtyTables& entities,
    const std::vector<MarkerSpriteMetrics>& metrics,TileDirtyEffects& effects,std::string& error);
bool UpdateTileDirtyRegion(const CityModel& city,std::int16_t x,std::int16_t y,
    DirtyRedrawRuntime& runtime,const TileDirtyEnvironment& environment,
    const TileDirtyTables& tables,const EntityDirtyTables* entities,
    const std::vector<MarkerSpriteMetrics>& metrics,TileDirtyEffects& effects,std::string& error);
}
