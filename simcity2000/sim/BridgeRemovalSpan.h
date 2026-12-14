#pragma once
#include "sim/DirtyRegion.h"
#include "sim/DirtyRedraw.h"

namespace sc2k::sim {
struct BridgeRemovalSpanInput
{
    std::int16_t x=0,y=0;
    std::uint8_t size=1;
    std::int16_t classification=13; // Cached native AX13..16 for size2; ignored for size1.
    std::uint16_t receiverZoom=0; // Cached parent scales; needed only when animated.
    bool animated=false;
};
enum class BridgeRemovalSpanEventKind : std::uint8_t { TileDirty,Sprite,InvalidateActive,TileWrite };
struct BridgeRemovalSpanEvent
{
    BridgeRemovalSpanEventKind kind=BridgeRemovalSpanEventKind::TileDirty;
    std::int16_t x=0,y=0; // TileDirty/TileWrite call arguments, including clipped calls.
    std::uint32_t value=0; // Sprite request index.
};
struct BridgeRemovalSpanEffects
{
    std::uint32_t crtDraws=0;
    std::vector<MarkerSpriteRequest> requests;
    std::vector<BridgeRemovalSpanEvent> events;
};
// Complete numeric0044A706..0044AAA4, before the chain coordinate advance.
// Caller owns admission, cached classification/scales, prepare/cleanup/sound,
// traversal, endpoint terrain operations and eventual timer/redraw publication.
// Drawing intents already contain numeric geometry; do not replay tile writes
// or dirty calculations to present them. Invalidations are whole active/erase=false.
// All public owners/effects publish together; unrelated owner identities survive.
// An animated root requires owned ALTM. Unanimated synthetic body inputs clip
// every writer/dirty call as native; they do not establish parent admission.
bool UpdateBridgeRemovalSpan(CityModel& city,SimulationState& state,Random& random,
    DirtyRedrawRuntime& runtime,BridgeRemovalSpanInput input,
    const TileDirtyEnvironment& environment,const TileDirtyTables& tiles,
    const EntityDirtyTables* entities,const std::vector<MarkerSpriteMetrics>& metrics,
    BridgeRemovalSpanEffects& effects,std::string& error);
}
