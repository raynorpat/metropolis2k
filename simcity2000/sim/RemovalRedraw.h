#pragma once
#include "sim/DirtyRedraw.h"
#include "sim/DirtyRegion.h"
namespace sc2k::sim {
struct RemovalRedrawInput
{
    std::int16_t x=0,y=0; // Original call coordinates, not resolved footprint origin.
    std::uint8_t size=0;
};
struct RemovalRedrawEffects
{
    std::uint32_t activeInvalidations=0; // Whole active window, erase=false; before redraw events.
    DirtyRedrawEffects redraw;
};
// Common0044BACF..0044BC24 postlude, after all animation and terrain callbacks.
// Runs every tile-dirty call (including duplicates), then the actual partial
// redraw. Supplied environments describe the same current view owners used by
// those helpers. No timer, sound, UpdateWindow or footprint mutation occurs here.
// Failed reached helper calls preserve city/state/RNG/runtime/previous effects.
bool UpdateRemovalRedraw(CityModel& city,SimulationState& state,Random& random,
    DirtyRedrawRuntime& runtime,RemovalRedrawInput input,
    const TileDirtyEnvironment& tileEnvironment,const DirtyRedrawEnvironment& redrawEnvironment,
    const TileDirtyTables& tiles,const EntityDirtyTables& entities,
    const NeighbourNameRecords& names,const EntitySpriteTables& sprites,
    const std::vector<MarkerSpriteMetrics>& metrics,RemovalRedrawEffects& effects,std::string& error);
}
