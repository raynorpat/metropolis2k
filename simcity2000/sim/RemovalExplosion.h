#pragma once
#include "sim/MarkerSprite.h"
namespace sc2k::sim {
struct RemovalExplosionInput
{
    std::uint8_t size=1; // One frame exists only for sizes1..4.
    std::uint16_t receiverZoom=0,frame=0; // Receiver zoom0..2; frame < size.
    std::int16_t activeZoom=0,baseX=0,baseY=0; // Already-resolved screen origin.
    std::uint32_t activeAutomaticInvalidate=0; // Raw active-view DWORD at+142.
    bool mainReceiver=false;
};
struct RemovalExplosionRuntime
{
    MarkerRectangle dirty;
    std::uint32_t soundStarted=0; // Wrapper-local DWORD; any nonzero value is retained.
};
enum class RemovalExplosionEventKind : std::uint8_t {
    PrepareRaster,Sprite,InvalidateActive,Cleanup,InvalidateReceiver,Present,Sound,Wait
};
struct RemovalExplosionEvent
{
    RemovalExplosionEventKind kind=RemovalExplosionEventKind::Sprite;
    std::uint32_t value=0; // Sprite request index, sound ID or wait milliseconds.
    std::optional<MarkerRectangle> rectangle; // Prepare snapshot supplied by wrapper; invalidation absent = whole window.
};
struct RemovalExplosionEffects
{
    std::uint32_t crtDraws=0;
    std::vector<MarkerSpriteRequest> requests;
    std::vector<RemovalExplosionEvent> events;
};
// Numeric0044B0E2..0044B23E single generic explosion frame, including0044C28C.
// Does not resolve footprint/screen origin, reset dirty for buildingFB..FF,
// acquire/release the wrapper's bitmap, mutate tiles or run later redraws.
// PrepareRaster's return is ignored by the original: sprite intents follow even
// if raster preparation rejects. Active invalidations erase=false; receiver
// invalidation erases=true. Sound504 is requested only when soundStarted==0.
// Wait100 must dispatch real timer effects before a caller starts the next
// frame; this function neither executes the wait nor assumes callback purity.
// Call separately for each original frame, using current RNG/state after all
// ordered intents have been consumed. Never run numeric draws again to present.
// Random, dirty, sound flag and effects publish together; late failure rolls back.
bool UpdateRemovalExplosionFrame(Random& random,RemovalExplosionRuntime& runtime,
    const RemovalExplosionInput& input,const std::vector<MarkerSpriteMetrics>& metrics,
    RemovalExplosionEffects& effects,std::string& error);
}
