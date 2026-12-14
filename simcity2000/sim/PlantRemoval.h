#pragma once
#include "sim/BuildingRemoval.h"
#include "sim/RemovalExplosion.h"
#include "sim/RemovalRedraw.h"
#include <memory>
namespace sc2k::sim {
class BuildingCatalog;
enum class PlantRemovalStage : std::uint8_t { Ready,Waiting,Complete,Failed,Committed };
struct PlantRemovalInput
{
    std::int16_t x=0,y=0;
    std::uint16_t receiverZoom=0;
    bool animated=true,mainReceiver=false;
};
struct PlantRemovalEnvironment
{
    // Both snapshots must describe the same current active owners, as required
    // by UpdateRemovalRedraw. Receiver identity/zoom are separately cached.
    TileDirtyEnvironment tile;
    DirtyRedrawEnvironment redraw;
};
struct PlantRemovalResources
{
    const TileDirtyTables& tiles;
    const EntityDirtyTables& entities;
    const NeighbourNameRecords& names;
    const EntitySpriteTables& sprites;
    const std::vector<MarkerSpriteMetrics>& metrics;
};
struct PlantRemovalEntryEffects
{
    bool acquireBitmapBuffer=true; //00466050, before prefix dirty expansion.
    EntityDirtyEffects entity;
};
struct PlantRemovalStepEffects
{
    std::optional<RemovalExplosionEffects> frame;
    std::optional<FootprintRemovalEffects> footprint;
    std::optional<RemovalRedrawEffects> redraw;
};
// C9..CF and FE size4 routes through0044A2B1. Root owners remain unchanged until Commit.
// During execution the caller exclusively uses the working owners below for
// actual rendering/timer dispatch. No unrelated root edits may race publication.
// Waiting requires all ordered frame intents and the real100ms timer-dispatch
// wait before ResumeAfterWait. Graphics/external effects cannot be rolled back.
// Working references must not outlive Advance/Commit calls. Accessors reject
// sealed Complete/Failed/Committed operations; const views permit Complete.
// Publication is single-use.
// This core supplies no MFC timer adapter and is not the general removal wrapper.
class PlantRemovalOperation
{
public:
    static std::unique_ptr<PlantRemovalOperation> Begin(const CityModel& city,
        const SimulationState& state,const Random& random,const DirtyRedrawRuntime& runtime,
        PlantRemovalInput input,const PlantRemovalEnvironment& environment,
        const BuildingCatalog& catalog,const EntityDirtyTables& entities,std::string& error);
    ~PlantRemovalOperation();
    PlantRemovalOperation(const PlantRemovalOperation&)=delete;
    PlantRemovalOperation& operator=(const PlantRemovalOperation&)=delete;
    PlantRemovalStage Stage() const;
    const PlantRemovalEntryEffects& EntryEffects() const;
    CityModel& City();
    SimulationState& State();
    Random& Streams();
    DirtyRedrawRuntime& Runtime();
    const CityModel& City() const;
    const SimulationState& State() const;
    const Random& Streams() const;
    const DirtyRedrawRuntime& Runtime() const;
    bool Advance(const PlantRemovalEnvironment& environment,const PlantRemovalResources& resources,
        PlantRemovalStepEffects& effects,std::string& error);
    bool ResumeAfterWait(std::string& error);
    bool Commit(CityModel& city,SimulationState& state,Random& random,
        DirtyRedrawRuntime& runtime,std::string& error);
private:
    PlantRemovalOperation();
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
}
