#pragma once
#include "sim/EntitySprite.h"
namespace sc2k::sim {
struct SurfaceSpriteEnvironment
{
    EntitySpriteEnvironment entity;
    MarkerRectangle clip; // Original view clip, before traversal adjustments.
    std::uint32_t labelsEnabled=0;
};
struct SurfaceSpriteEffects
{
    std::uint32_t crtDraws=0,feedbackDraws=0;
    std::vector<EntitySpriteRequest> requests;
};
// Numeric surface overlay composition: original walk, tile visibility, XTXT
// routing and entity/special-marker helpers. Terrain pixels are not emitted.
// Current scope requires surface mode and disabled labels; remaining view and
// panel callbacks still gate phase23. Never call from arbitrary UI repaint.
// XTXT, RNG, shadow state, dirty rectangle and effects publish together only
// after the complete pass succeeds. Other city fields are read-only.
bool UpdateSurfaceSprites(CityModel& city,Random& random,const SurfaceSpriteEnvironment& environment,
    const EntitySpriteTables& tables,const std::vector<MarkerSpriteMetrics>& metrics,
    std::uint32_t& shadowMode,MarkerRectangle& dirty,SurfaceSpriteEffects& effects,std::string& error);
// Underground counterpart0042ED02/0042EE48, sharing the numeric packet and
// transaction contract. Requires a nonzero raw underground state and disabled
// labels. Initial visibility uses ground ALTM, with promoted top comparison;
// it does not inherit surface building exemptions or edge-wall metric reads.
// Underground raster/XUND presentation is outside this numeric composition.
bool UpdateUndergroundSprites(CityModel& city,Random& random,const SurfaceSpriteEnvironment& environment,
    const EntitySpriteTables& tables,const std::vector<MarkerSpriteMetrics>& metrics,
    std::uint32_t& shadowMode,MarkerRectangle& dirty,SurfaceSpriteEffects& effects,std::string& error);
}
