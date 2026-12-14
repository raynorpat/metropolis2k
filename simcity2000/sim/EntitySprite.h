#pragma once
#include "sim/MarkerSprite.h"
#include <array>
namespace sc2k::sim {
struct EntitySpriteTables
{
    std::array<std::int16_t,17> baseSprites{},minimumZoom{};
    std::array<std::uint8_t,8> directionFrames{};
    std::array<std::uint32_t,8> directionFlips{};
    std::array<std::uint8_t,4> defaultFrames{};
    std::array<std::uint32_t,4> defaultFlips{};
    std::array<std::uint8_t,3> horizontalDivisor{},verticalDivisor{};
    std::array<std::uint8_t,25> trainRoutes{};
    std::array<std::uint8_t,8> trainAlternatives{};
    std::array<std::uint8_t,24> trainFrames{},trainFlips{},trainX{};
    std::array<std::int16_t,24> trainY{};
    std::array<std::array<std::int16_t,2>,8> partOffsets{};
};
struct EntitySpriteEnvironment
{
    // Receiver and global current view agree at the sole0044012B callsite.
    MarkerSpriteEnvironment view;
    std::uint32_t underground=0,trainDrawEnabled=0,animationPhase=0;
    // trainDrawEnabled is raw004D1CE0, shared with other infrastructure paths.
};
enum class EntitySpriteKind : std::uint8_t { Sprite,Shadow };
struct EntitySpriteRequest
{
    EntitySpriteKind kind=EntitySpriteKind::Sprite;
    std::uint16_t sprite=0;
    std::int16_t x=0,y=0;
    std::uint16_t flip=0; // Preserve the original low16, not Boolean normalization.
};
struct EntitySpriteEffects
{
    std::array<EntitySpriteRequest,30> requests{}; // Fifteen articulated parts, shadow then sprite.
    unsigned count=0;
    std::uint8_t crtDraws=0,feedbackDraws=0;
};
// Complete numeric00442FDF and reached sprite helpers for valid coordinates,
// record0..39, type0..16, zoom0..2 and reached lookup indices in these tables.
// Explicit graphics inputs are not original assets or a viewport policy.
// A stale marker clears the reached XTXT cell; other city/record data stays
// read-only. Only RNG, shadowMode and returned pixel requests can also change.
// Failure preserves all owners/effects. Visibility/traversal and phase23 remain
// separate; never invoke this helper from arbitrary presentation repaints.
bool UpdateEntitySprite(CityModel& city,Random& random,int x,int y,unsigned record,
    const EntitySpriteEnvironment& environment,const EntitySpriteTables& tables,
    const std::vector<MarkerSpriteMetrics>& metrics,std::uint32_t& shadowMode,
    EntitySpriteEffects& effects,std::string& error);
}
