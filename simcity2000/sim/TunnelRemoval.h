#pragma once
#include "sim/RemovalRedraw.h"
#include <memory>
namespace sc2k::sim {
enum class TunnelRemovalStage : std::uint8_t { Ready,Presenting,Waiting,Complete,Failed,Committed };
struct TunnelRemovalInput {std::int16_t x=0,y=0;std::uint16_t receiverZoom=0;bool animated=true,mainReceiver=false;};
// tile and redraw.activeView describe the same current active owner; redraw.view
// describes the current receiver, which may differ from the cached scale.
struct TunnelRemovalEnvironment {TileDirtyEnvironment tile;DirtyRedrawEnvironment redraw;};
struct TunnelRemovalResources
{
    const TileDirtyTables& tiles;const EntityDirtyTables& entities;const NeighbourNameRecords& names;
    const EntitySpriteTables& sprites;const std::vector<MarkerSpriteMetrics>& metrics;
};
struct TunnelRemovalEntryEffects {bool acquireBitmapBuffer=true;EntityDirtyEffects entity;};
enum class TunnelRemovalEventKind : std::uint8_t {TileDirty,TileWrite,PrepareRaster,Sprite,InvalidateActive,Cleanup,InvalidateReceiver,Present,Sound,Wait,Redraw};
struct TunnelRemovalEvent
{
    TunnelRemovalEventKind kind=TunnelRemovalEventKind::TileDirty;
    std::int16_t x=0,y=0;std::uint32_t value=0; // Sprite index, sound ID or wait milliseconds.
    std::optional<MarkerRectangle> rectangle; // Prepare argument snapshot; receiver invalidate absent=whole window.
};
struct TunnelRemovalStepEffects
{
    std::uint32_t crtDraws=0; // Endpoint explosions only; redraw has separate accounting.
    std::vector<MarkerSpriteRequest> requests;std::vector<TunnelRemovalEvent> events;
    std::optional<RemovalRedrawEffects> redraw;
};
// Complete3F..42 route of0044A2B1. Both endpoint sprites, four CRT draws and presentation are
// unconditional; animation controls sound/wait only. Postlude uses the terminal.
// Consume Prepare with its captured rectangle and this operation's acquired
// bitmap; do not recompute numeric writes/draws for presentation. Active
// invalidations request wrapper argument0, not an OS erase-policy guarantee.
// Presenting requires actual presentation and synchronous callbacks before
// ResumeAfterPresent. Waiting requires the actual100ms filtered pump (possibly
// zero dispatched messages) before ResumeAfterWait. Callback edits use private
// working owners only. Host execution/binding are caller preconditions.
// Ready is read-only; mutable access exists at Presenting/Waiting. References
// expire at Advance/resume/Commit. Root owners must remain exclusive until
// single-use Commit replaces them; graphics effects cannot be rolled back.
class TunnelRemovalOperation
{
public:
    static std::unique_ptr<TunnelRemovalOperation> Begin(const CityModel&,const SimulationState&,const Random&,
        const DirtyRedrawRuntime&,TunnelRemovalInput,const TunnelRemovalEnvironment&,const EntityDirtyTables&,std::string& error);
    ~TunnelRemovalOperation();TunnelRemovalOperation(const TunnelRemovalOperation&)=delete;TunnelRemovalOperation& operator=(const TunnelRemovalOperation&)=delete;
    TunnelRemovalStage Stage()const;const TunnelRemovalEntryEffects& EntryEffects()const;
    CityModel& City();SimulationState& State();Random& Streams();DirtyRedrawRuntime& Runtime();
    const CityModel& City()const;const SimulationState& State()const;const Random& Streams()const;const DirtyRedrawRuntime& Runtime()const;
    bool Advance(const TunnelRemovalEnvironment&,const TunnelRemovalResources&,TunnelRemovalStepEffects&,std::string& error);
    bool ResumeAfterPresent(std::string& error);bool ResumeAfterWait(std::string& error);
    bool Commit(CityModel&,SimulationState&,Random&,DirtyRedrawRuntime&,std::string& error);
private:
    TunnelRemovalOperation();struct Impl;std::unique_ptr<Impl> impl_;
};
}
