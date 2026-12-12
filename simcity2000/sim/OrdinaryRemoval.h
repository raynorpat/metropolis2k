#pragma once
#include "sim/RemovalRedraw.h"
#include "sim/RemovalExplosion.h"
#include "sim/OrdinaryRemovalPrefix.h"
#include "sim/BuildingRemoval.h"
#include "sim/TerrainReconstruction.h"
#include <memory>
namespace sc2k::sim {
class BuildingCatalog;
enum class OrdinaryRemovalStage : std::uint8_t { Ready,Presenting,Waiting,Frontend,Complete,Failed,Committed };
struct OrdinaryRemovalInput {std::int16_t x=0,y=0;std::uint16_t receiverZoom=0;bool animated=true,mainReceiver=false;};
// tile and redraw.activeView describe the same current active owner; redraw.view
// describes the current receiver, which may differ from the cached scale.
struct OrdinaryRemovalEnvironment {TileDirtyEnvironment tile;DirtyRedrawEnvironment redraw;};
struct OrdinaryRemovalResources
{
    const TileDirtyTables& tiles;const EntityDirtyTables& entities;const NeighbourNameRecords& names;
    const EntitySpriteTables& sprites;const std::vector<MarkerSpriteMetrics>& metrics;const TerrainReconstructionTables& terrain;
};
struct OrdinaryRemovalEntryEffects {bool acquireBitmapBuffer=true;EntityDirtyEffects entity;};
enum class OrdinaryRemovalEventKind : std::uint8_t {Sound,Wait,Terrain,Redraw};
struct OrdinaryRemovalEvent {OrdinaryRemovalEventKind kind;std::int16_t x=0,y=0;std::uint32_t value=0;};
struct OrdinaryRemovalStepEffects
{
    std::optional<RemovalExplosionEffects> frame; // Ends at Present, not sound/wait.
    std::optional<OrdinaryRemovalPrefixEffects> prefix;
    std::optional<FootprintRemovalEffects> footprint;
    std::vector<OrdinaryRemovalEvent> events;
    std::optional<RemovalRedrawEffects> redraw;
};
// Complete ordinary route of0044A2B1. Earlier bridge/tunnel/port routes reject.
// Cached origin/size/type/projection/scale survive callbacks. Current private
// owners/resources feed later mutation and original-click/cached-size redraw.
// Mode, water level and rotation come from private State, not duplicate view inputs.
// Ready is const-only. Mutable owners exist at Presenting/Waiting/Frontend.
// Consume ordered intents using this operation's acquired bitmap and captured
// Prepare rectangle. Present requires actual presentation/synchronous callbacks;
// Wait requires the actual filtered100ms pump (possibly no dispatched messages).
// Frontend requires actual availability requests before resuming: Mark5 uses
// its recorded old mask and only changes toolbar state; Menu sees the new mask
// and may edit working game owners. These are host preconditions, not receipts.
// Draw intents do not imply painted pixels. Prepare's return is ignored.
// Cleanup empties rasterClip, requests backend004B08EC cleanup and preserves
// shadowMode/bufferBound. Root owners remain exclusive until single-use Commit.
// References expire across Advance/resume/Commit; physical graphics cannot roll
// back. Failure/exception during a Ready step seals owners and retains prior
// effects. A rejected wrong-stage call leaves the operation resumable.
// A host callback must return normally before resume; discard the operation if
// a host callback exception escapes. Callback execution is outside this API.
class OrdinaryRemovalOperation
{
public:
    static std::unique_ptr<OrdinaryRemovalOperation> Begin(const CityModel&,const SimulationState&,const Random&,
        const DirtyRedrawRuntime&,OrdinaryRemovalInput,const OrdinaryRemovalEnvironment&,const BuildingCatalog&,const EntityDirtyTables&,std::string& error);
    ~OrdinaryRemovalOperation();OrdinaryRemovalOperation(const OrdinaryRemovalOperation&)=delete;OrdinaryRemovalOperation& operator=(const OrdinaryRemovalOperation&)=delete;
    OrdinaryRemovalStage Stage()const;const OrdinaryRemovalEntryEffects& EntryEffects()const;
    CityModel& City();SimulationState& State();Random& Streams();DirtyRedrawRuntime& Runtime();
    const CityModel& City()const;const SimulationState& State()const;const Random& Streams()const;const DirtyRedrawRuntime& Runtime()const;
    bool Advance(const OrdinaryRemovalEnvironment&,const OrdinaryRemovalResources&,OrdinaryRemovalStepEffects&,std::string& error);
    bool ResumeAfterPresent(std::string& error);bool ResumeAfterWait(std::string& error);bool ResumeAfterFrontend(std::string& error);
    bool Commit(CityModel&,SimulationState&,Random&,DirtyRedrawRuntime&,std::string& error);
private:
    OrdinaryRemovalOperation();struct Impl;std::unique_ptr<Impl> impl_;
};
}
