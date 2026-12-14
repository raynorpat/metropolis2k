#pragma once
#include <cstdint>
#include <optional>
#include <string>
#include <vector>
namespace sc2k::sim {
struct CityModel;
// 00451974, relative to the selected 500-sprite zoom bank.
constexpr unsigned MarkerOffset(unsigned tag,unsigned frame)
{
    return tag==251 ? 496 : tag==252 ? 492 : tag==255 ? 396+(frame&3) : 493+(frame&1);
}
class Random;
struct MarkerSpriteMetrics
{
    std::uint16_t height=0,width=0;
    bool present=true; // Explicit zero dimensions are known; unfilled native slots are not.
};
struct MarkerRectangle { std::int32_t left=0,top=0,right=0,bottom=0; };
struct MarkerSpriteEnvironment
{
    unsigned zoom=0; // Verified original map zoom0..2.
    std::int16_t originX=0,originY=0;
};
struct MarkerSpriteRequest
{
    std::uint16_t sprite=0;
    std::int16_t x=0,y=0;
    bool flip=false;
};
struct MarkerSpriteEffects
{
    std::uint8_t crtDraws=0;
    std::optional<MarkerSpriteRequest> draw;
};
// Complete numeric00451974 for a reached XTXT markerFB..FF at a valid map
// coordinate. Explicit sprite dimensions come from the caller's graphics
// environment. Returns a pixel request; no raster/window operations occur.
// Caller traversal/visibility and the enclosing phase23 are separate contracts.
// Invoke only at a verified scheduled compatibility boundary, never an arbitrary
// UI repaint. Failure preserves RNG, dirty rectangle and output effects.
bool UpdateMarkerSprite(const CityModel& city,Random& random,int x,int y,std::uint8_t marker,
    const MarkerSpriteEnvironment& environment,const std::vector<MarkerSpriteMetrics>& metrics,
    MarkerRectangle& dirty,MarkerSpriteEffects& effects,std::string& error);
}
