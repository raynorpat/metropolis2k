#pragma once
#include "sim/BridgeRemoval.h"
#include "sim/TunnelRemoval.h"
#include "sim/PortClusterRemoval.h"
#include "sim/OrdinaryRemoval.h"
#include <variant>
namespace sc2k::sim {
enum class RemovalRoute : std::uint8_t { Noop,Bridge,Tunnel,Port,Ordinary };
enum class RemovalStage : std::uint8_t { Ready,Presenting,Waiting,Frontend,NestedRemoval,ChildReturnPending,Complete,Failed,Committed };
using RemovalInput=OrdinaryRemovalInput;
struct RemovalEnvironment {TileDirtyEnvironment tile;DirtyRedrawEnvironment redraw;std::uint32_t activeViewToken=0;};
using RemovalResources=OrdinaryRemovalResources;
using RemovalEntryEffects=OrdinaryRemovalEntryEffects;
using RemovalStepEffects=std::variant<std::monostate,BridgeRemovalStepEffects,TunnelRemovalStepEffects,PortClusterRemovalStepEffects,OrdinaryRemovalStepEffects>;
// Unified0044A2B1 dispatch. Selection is read-only; only the selected operation
// performs entry acquisition/entity dirty work. Root IDs0..5 acquire the bitmap
// but bypass metadata, entity lookup and drawing. Unsupported native storage
// accesses fail explicitly. State owns current mode/water/rotation at every step.
// Typed effects retain each route's ordering and host preconditions. In particular
// Bridge combines Present/Wait at Waiting; an unanimated Tunnel still presents.
// Mutable owners exist only at callback/child boundaries. Consume effects using
// the acquired bitmap, perform the actual presentation, filtered timer pump or
// frontend/child work, then resume. Discard on an escaping host callback exception.
// ChildReturnPending retries the terrain tail without replaying the committed
// child. References expire across steps/resumes/Commit. Root owners must remain
// exclusive until single-use Commit; physical graphics cannot roll back.
class RemovalOperation {
public:
    static std::unique_ptr<RemovalOperation> Begin(const CityModel&,const SimulationState&,const Random&,const DirtyRedrawRuntime&,
        RemovalInput,const RemovalEnvironment&,const BuildingCatalog&,const EntityDirtyTables&,std::string& error);
    ~RemovalOperation();RemovalOperation(const RemovalOperation&)=delete;RemovalOperation& operator=(const RemovalOperation&)=delete;
    RemovalRoute Route()const;RemovalStage Stage()const;const RemovalEntryEffects& EntryEffects()const;
    CityModel& City();SimulationState& State();Random& Streams();DirtyRedrawRuntime& Runtime();
    const CityModel& City()const;const SimulationState& State()const;const Random& Streams()const;const DirtyRedrawRuntime& Runtime()const;
    const TerrainReconstructionContinuation& PendingRemoval()const;
    bool Advance(const RemovalEnvironment&,const RemovalResources&,RemovalStepEffects&,std::string& error);
    bool ResumeAfterPresent(std::string& error);bool ResumeAfterWait(std::string& error);bool ResumeAfterFrontend(std::string& error);
    bool ResumeAfterNestedRemoval(const RemovalEnvironment&,const TerrainReconstructionTables&,std::string& error);
    bool Commit(CityModel&,SimulationState&,Random&,DirtyRedrawRuntime&,std::string& error);
private:
    RemovalOperation();struct Impl;std::unique_ptr<Impl> impl_;
};
}
