#pragma once
#include "sim/EntitySprite.h"
#include "sim/MapLabel.h"
namespace sc2k::sim {
struct SurfaceSpriteEnvironment
{
    EntitySpriteEnvironment entity;
    MarkerRectangle clip; // Original view clip, before traversal adjustments.
    std::uint32_t labelsEnabled=0;
    std::uint16_t rotation=0;
    std::optional<NeighbourNameRecords> neighbourNames;
    // Surface root selected by the redraw receiver:0small,1medium,2large.
    // Entity/marker helpers still use entity.view (global active view).
    // Omission retains the original matching-view API. Ignored underground.
    std::optional<unsigned> surfaceZoom;
};
struct MapLabelRequest
{
    std::uint8_t x=0,y=0,marker=0;
    MapLabelText text;
};
enum class OverlayRequestKind : std::uint8_t { Sprite,Label };
struct OverlayRequestRef
{
    OverlayRequestKind kind=OverlayRequestKind::Sprite;
    std::uint32_t index=0; // Sprite/shadow in requests, or text intent in labels.
};
struct SurfaceSpriteEffects
{
    MarkerRectangle traversalClip; // Persistent004B0908 after the root's prefix adjustments.
    std::uint32_t crtDraws=0,feedbackDraws=0;
    std::vector<EntitySpriteRequest> requests;
    std::vector<MapLabelRequest> labels;
    std::vector<OverlayRequestRef> order; // Original interleaving across both lists.
};
// Numeric surface overlay composition: original walk, tile visibility, XTXT
// routing and entity/special-marker helpers. Terrain pixels are not emitted.
// Requires surface mode. A reached enabled label requires its normalized owner;
// neighbor names are required only when selected by marker250. Label intents
// carry map coordinates/text; font measurement and pixel geometry are excluded.
// XTXT, labels, RNG, shadow state, dirty rectangle and effects publish together
// after the complete pass succeeds. Other city fields are read-only. Phase23
// owns scheduled document composition; never call from arbitrary UI paint.
bool UpdateSurfaceSprites(CityModel& city,Random& random,const SurfaceSpriteEnvironment& environment,
    const EntitySpriteTables& tables,const std::vector<MarkerSpriteMetrics>& metrics,
    std::uint32_t& shadowMode,MarkerRectangle& dirty,SurfaceSpriteEffects& effects,std::string& error,
    MapLabelRecords* labels=nullptr);
// Underground counterpart0042ED02/0042EE48, sharing the numeric packet and
// transaction contract. Requires a nonzero raw underground state. Label owner
// requirements are shared. Initial visibility uses ground ALTM and promoted top;
// it does not inherit surface building exemptions or edge-wall metric reads.
// Underground raster/XUND presentation is outside this numeric composition.
bool UpdateUndergroundSprites(CityModel& city,Random& random,const SurfaceSpriteEnvironment& environment,
    const EntitySpriteTables& tables,const std::vector<MarkerSpriteMetrics>& metrics,
    std::uint32_t& shadowMode,MarkerRectangle& dirty,SurfaceSpriteEffects& effects,std::string& error,
    MapLabelRecords* labels=nullptr);
}
