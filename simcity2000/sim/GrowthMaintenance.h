#pragma once
#include "sim/RemovalCalls.h"
#include "sim/Notices.h"
namespace sc2k::sim {
enum class GrowthMaintenanceStage : std::uint8_t {Ready,NeedsCenter,NeedsRemoval,Removing,Complete,Failed,Committed};
struct GrowthMaintenanceInput {std::int16_t x=0,y=0;};
struct GrowthRemovalRequest {RemovalReceiver receiver;std::int16_t x=0,y=0;bool animated=false;};
struct GrowthMaintenanceEffects {
    std::array<std::uint32_t,3> admissionDraws{},removalDraws{}; // Game,CRT,feedback; external callback draws are separate.
    bool undergroundWrite=false,noticeCalled=false;
};
// Remaining selected00429D26 tile paths, not the pass prologue/traversal/footer.
// Zone0 highways and otherwise-unhandled no-ops; decoded A..F underground work.
// Other helper domains reject before random access. Ready/NeedsRemoval/Complete
// are const-only. NeedsCenter requires actual004348FC at PendingCenter, using
// the current active view; it has no receiver/animation argument. Center may
// edit private owners and views. General removal retains the pass receiver but
// reads its fresh zoom/clip AFTER Center, and consumes the actual current target.
// Typed removal effects and every leaf's host preconditions remain mandatory.
// Consume entry/nested/tail graphics without pumping. FinishRemoval publishes
// the real root into this owner, then a highway's next Advance inserts notice39
// from fresh inputs uninterrupted. No extra XUND writer follows an under35 child.
// Failed uninstalled Begin is retryable; failed return tail retains the active
// ChildReturnPending for repair. Failed numeric Advance seals this owner.
// Wrong-stage calls preserve resumability. References expire across transitions;
// discard on an escaping host callback exception. Exclusive roots publish once
// at Complete; graphics cannot roll back. The full pass owns cached corner/F7
// inputs, traversal/admission routing and its final dirty.top=-1000 reset.
class GrowthMaintenanceOperation {
public:
    static std::unique_ptr<GrowthMaintenanceOperation> Begin(const CityModel&,const SimulationState&,const Random&,
        const DirtyRedrawRuntime&,GrowthMaintenanceInput,RemovalReceiver capturedPassView,std::string& error);
    ~GrowthMaintenanceOperation();GrowthMaintenanceOperation(const GrowthMaintenanceOperation&)=delete;GrowthMaintenanceOperation& operator=(const GrowthMaintenanceOperation&)=delete;
    GrowthMaintenanceStage Stage()const;const GrowthMaintenanceEffects& Effects()const;
    std::optional<std::array<std::int16_t,2>> PendingCenter()const;std::optional<GrowthRemovalRequest> PendingRemoval()const;
    CityModel& City();SimulationState& State();Random& Streams();DirtyRedrawRuntime& Runtime();
    const CityModel& City()const;const SimulationState& State()const;const Random& Streams()const;const DirtyRedrawRuntime& Runtime()const;
    bool Advance(const NoticeInsertionInputs&,std::string& error);bool ResumeAfterCenter(std::string& error);
    bool StartRemoval(RemovalReceiver,std::uint16_t zoom,const RemovalEnvironment&,const BuildingCatalog&,const EntityDirtyTables&,std::string& error);
    const RemovalOperation* Removal()const;std::uint64_t RemovalCallId()const;std::size_t RemovalDepth()const;
    std::optional<RemovalReceiver> RemovalView()const;std::optional<RemovalReceiver> RemovalReturnView()const;
    bool AdvanceRemoval(const RemovalEnvironment&,const RemovalResources&,RemovalStepEffects&,std::string& error);
    bool ResumeAfterPresent(std::string& error);bool ResumeAfterWait(std::string& error);bool ResumeAfterFrontend(std::string& error);
    bool StartNestedRemoval(RemovalReceiver,std::uint16_t,const RemovalEnvironment&,const BuildingCatalog&,const EntityDirtyTables&,std::string& error);
    bool FinishNestedRemoval(RemovalReceiver,const RemovalEnvironment&,const TerrainReconstructionTables&,std::string& error);
    bool FinishRemoval(std::string& error);
    bool Commit(CityModel&,SimulationState&,Random&,DirtyRedrawRuntime&,GrowthMaintenanceEffects&,std::string& error);
private:
    GrowthMaintenanceOperation();struct Impl;std::unique_ptr<Impl> impl_;
};
}
