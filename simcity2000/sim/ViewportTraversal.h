#pragma once
#include "sim/MarkerSprite.h"
namespace sc2k::sim {
struct SurfaceTileVisit
{
    std::int16_t screenX=0,screenY=0;
    std::uint8_t x=0,y=0;
};
struct SurfaceTraversal
{
    MarkerRectangle clip;
    std::uint32_t diagonalYieldCalls=0;
    std::vector<SurfaceTileVisit> visits;
};
// Outer surface loops00431D76/00430FC2/0042FC8C, before tile-level culling.
// Input clip is the unadjusted view rectangle. No empty-rectangle shortcut:
// the original adjusts its bounds before the strict horizontal comparisons.
// Screen arguments wrap to signed words only after the integer comparison.
// No city, RNG, raster or window effects. Failure preserves output.
bool BuildSurfaceTraversal(const MarkerSpriteEnvironment& view,const MarkerRectangle& clip,
    SurfaceTraversal& output,std::string& error);
// Original0042ED02 underground walk, using the same visit packet. Adjusts only
// left/bottom by8<<zoom and calls the original no-op after all255 diagonals.
// Screen coordinates represent the projection before ground-height subtraction;
// the original tile function computes these from its map-coordinate arguments.
bool BuildUndergroundTraversal(const MarkerSpriteEnvironment& view,const MarkerRectangle& clip,
    SurfaceTraversal& output,std::string& error);
struct SurfaceTilePrefix
{
    bool reachedBody=false;
    std::int16_t baseY=0; // Canonical0 when culled before the terrain body.
    std::vector<MarkerSpriteRequest> walls;
};
// Prefixes00431EC7..0043205D /00431120..004312BD /004303B7..00430554.
// Takes the already adjusted traversal clip, not the original view rectangle.
// Emits ordered edge-wall requests and tests the terrain-body top gate. This
// does not run the terrain body, inspect XTXT or establish marker visibility.
// Only edge tiles need a known wall height (slot269+zoom*500). No random draws.
// Failure preserves output. The city remains read-only.
bool EvaluateSurfaceTilePrefix(const CityModel& city,unsigned zoom,const SurfaceTileVisit& visit,
    const MarkerRectangle& adjustedClip,const std::vector<MarkerSpriteMetrics>& metrics,
    SurfaceTilePrefix& output,std::string& error);
}
