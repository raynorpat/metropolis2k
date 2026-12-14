#pragma once
#include "sim/RemovalRedraw.h"
#include <memory>
namespace sc2k::sim {
class BuildingCatalog;
enum class PortClusterRemovalStage : std::uint8_t { Ready,Presenting,Waiting,Complete,Failed,Committed };
struct PortClusterRemovalInput {std::int16_t x=0,y=0;std::uint16_t receiverZoom=0;bool animated=true,mainReceiver=false;};
// tile and redraw.activeView describe the same current active owner; redraw.view
// describes the current receiver, which may differ from the cached scale.
struct PortClusterRemovalEnvironment {TileDirtyEnvironment tile;DirtyRedrawEnvironment redraw;};
struct PortClusterRemovalResources
{
    const TileDirtyTables& tiles;const EntityDirtyTables& entities;const NeighbourNameRecords& names;
    const EntitySpriteTables& sprites;const std::vector<MarkerSpriteMetrics>& metrics;
};
struct PortClusterRemovalEntryEffects {bool acquireBitmapBuffer=true;EntityDirtyEffects entity;};
enum class PortClusterRemovalEventKind : std::uint8_t {TileDirty,TileWrite,PrepareRaster,Sprite,InvalidateActive,Cleanup,InvalidateReceiver,Present,Sound,Wait,Redraw};
struct PortClusterRemovalEvent
{
    PortClusterRemovalEventKind kind=PortClusterRemovalEventKind::TileDirty;
    std::int16_t x=0,y=0;std::uint32_t value=0; // Sprite index, sound ID or wait milliseconds.
    std::optional<MarkerRectangle> rectangle; // Prepare argument snapshot; receiver invalidate absent=whole window.
};
struct PortClusterRemovalStepEffects
{
    std::uint32_t crtDraws=0; // Replacement/explosion draws only; redraw has separate accounting.
    std::vector<MarkerSpriteRequest> requests;std::vector<PortClusterRemovalEvent> events;
    std::optional<RemovalRedrawEffects> redraw;
};
// Complete DD/DE airport and DF/E0 seaport routes. Bounded native LIFO ring,
// including duplicate pops and oldest-entry loss on overflow. Postlude uses
// original click and cached footprint size. Unsafe native reads fail explicitly.
// Ready exposes const owners only; Presenting/Waiting expose callback owners.
// The caller must consume ordered draw intents with the acquired bitmap and
// captured Prepare rectangle, perform actual presentation/synchronous callbacks,
// then the requested real100ms filtered pump before resuming. Host execution is
// a precondition. Draw requests do not imply painted pixels; Prepare can fail.
// References expire across Advance/resume/Commit. Root owners remain exclusive
// until single-use Commit. Physical graphics cannot roll back.
class PortClusterRemovalOperation
{
public:
    static std::unique_ptr<PortClusterRemovalOperation> Begin(const CityModel&,const SimulationState&,const Random&,
        const DirtyRedrawRuntime&,PortClusterRemovalInput,const PortClusterRemovalEnvironment&,const BuildingCatalog&,const EntityDirtyTables&,std::string& error);
    ~PortClusterRemovalOperation();PortClusterRemovalOperation(const PortClusterRemovalOperation&)=delete;PortClusterRemovalOperation& operator=(const PortClusterRemovalOperation&)=delete;
    PortClusterRemovalStage Stage()const;const PortClusterRemovalEntryEffects& EntryEffects()const;
    CityModel& City();SimulationState& State();Random& Streams();DirtyRedrawRuntime& Runtime();
    const CityModel& City()const;const SimulationState& State()const;const Random& Streams()const;const DirtyRedrawRuntime& Runtime()const;
    bool Advance(const PortClusterRemovalEnvironment&,const PortClusterRemovalResources&,PortClusterRemovalStepEffects&,std::string& error);
    bool ResumeAfterPresent(std::string& error);bool ResumeAfterWait(std::string& error);
    bool Commit(CityModel&,SimulationState&,Random&,DirtyRedrawRuntime&,std::string& error);
private:
    PortClusterRemovalOperation();struct Impl;std::unique_ptr<Impl> impl_;
};
}
