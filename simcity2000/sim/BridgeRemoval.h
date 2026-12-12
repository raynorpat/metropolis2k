#pragma once
#include "sim/BridgeRemovalSpan.h"
#include "sim/TerrainReconstruction.h"
#include "sim/RemovalRedraw.h"
#include <memory>

namespace sc2k::sim {
class BuildingCatalog;
enum class BridgeRemovalStage : std::uint8_t { Ready,Waiting,NestedRemoval,ChildReturnPending,Complete,Failed,Committed };
struct BridgeRemovalInput
{
    std::int16_t x=0,y=0;
    std::uint16_t receiverZoom=0;
    bool animated=true,mainReceiver=false;
};
struct BridgeRemovalEnvironment
{
    TileDirtyEnvironment tile;
    DirtyRedrawEnvironment redraw; // Current receiver zoom/clip, distinct from active view and cached scale.
    TerrainReconstructionEnvironment terrain;
};
struct BridgeRemovalResources
{
    const TileDirtyTables& tiles;
    const EntityDirtyTables& entities;
    const NeighbourNameRecords& names;
    const EntitySpriteTables& sprites;
    const std::vector<MarkerSpriteMetrics>& metrics;
    const TerrainReconstructionTables& terrain;
};
struct BridgeRemovalEntryEffects { bool acquireBitmapBuffer=true;EntityDirtyEffects entity; };
enum class BridgeRemovalEventKind : std::uint8_t {
    TileDirty,Terrain,TileWrite,Span,InvalidateActive,Sound,PrepareRaster,Cleanup,
    InvalidateReceiver,Present,Wait,Redraw
};
struct BridgeRemovalEvent
{
    BridgeRemovalEventKind kind=BridgeRemovalEventKind::TileDirty;
    std::int16_t x=0,y=0;
    std::uint32_t value=0; // Span index, sound ID or wait milliseconds.
    std::optional<MarkerRectangle> rectangle; // Prepare argument snapshot; receiver invalidation absent=whole window.
};
struct BridgeRemovalStepEffects
{
    std::vector<BridgeRemovalEvent> events;
    std::vector<BridgeRemovalSpanEffects> spans;
    std::optional<RemovalRedrawEffects> redraw;
};
// Selected chain routes0044A2B1 through return. Other general-removal routes
// reject; ordinary catalog size2 can enter if its resolved bridge query admits.
// Root owners remain unchanged until single-use Commit replaces them; no
// external root edits may race publication. Ready permits read-only rendering;
// Waiting/NestedRemoval permit actual dispatched/child edits to
// working owners. References must not outlive Advance/resume/child Commit.
// Consume ordered effects before resuming. Prepare uses this operation's entry
// bitmap handle with current receiver fields; a child's handle must not replace
// it, and returning from a child does not imply another Prepare. Graphics cannot
// roll back. Waiting requires real100ms timer dispatch before ResumeAfterWait.
// NestedRemoval requires actual animated removal at PendingRemoval's captured
// view/x/y before ResumeAfterNestedRemoval. A failed terrain tail enters
// ChildReturnPending, seals PendingRemoval and permits retrying the same resume
// with repaired owners/rules; do not run the committed child again.
class BridgeRemovalOperation
{
public:
    static std::unique_ptr<BridgeRemovalOperation> Begin(const CityModel&,const SimulationState&,
        const Random&,const DirtyRedrawRuntime&,BridgeRemovalInput,const BridgeRemovalEnvironment&,
        const BuildingCatalog&,const EntityDirtyTables&,std::string& error);
    ~BridgeRemovalOperation();
    BridgeRemovalOperation(const BridgeRemovalOperation&)=delete;
    BridgeRemovalOperation& operator=(const BridgeRemovalOperation&)=delete;
    BridgeRemovalStage Stage() const;
    const BridgeRemovalEntryEffects& EntryEffects() const;
    const TerrainReconstructionContinuation& PendingRemoval() const;
    CityModel& City();SimulationState& State();Random& Streams();DirtyRedrawRuntime& Runtime();
    const CityModel& City() const;const SimulationState& State() const;const Random& Streams() const;const DirtyRedrawRuntime& Runtime() const;
    bool Advance(const BridgeRemovalEnvironment&,const BridgeRemovalResources&,BridgeRemovalStepEffects&,std::string& error);
    bool ResumeAfterWait(std::string& error);
    bool ResumeAfterNestedRemoval(const BridgeRemovalEnvironment&,const TerrainReconstructionTables&,std::string& error);
    bool Commit(CityModel&,SimulationState&,Random&,DirtyRedrawRuntime&,std::string& error);
private:
    BridgeRemovalOperation();struct Impl;std::unique_ptr<Impl> impl_;
};
}
