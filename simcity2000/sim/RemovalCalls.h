#pragma once
#include "sim/RemovalOperation.h"
#include <array>
#include <cstddef>
namespace sc2k::sim {
struct RemovalReceiver {std::uint32_t receiverToken=0;bool mainReceiver=false;};
// Owned call stack shared by annual and growth. Active is const and cannot
// independently publish. IDs/counters persist across roots within this owner;
// pair IDs with the enclosing operation identity for physical bitmap bindings.
// Every selected leaf's actual host preconditions remain mandatory. Entry,
// nested transition and completed tail consumption do not pump messages.
// Retire a completed child's binding before FinishNested, including failed
// return tails. The parent's binding and current post-child globals survive.
// A failed return leaves the active parent ChildReturnPending for repair/retry;
// never replay the popped child. Discard on an escaping host callback exception.
// References expire across all stepping/start/finish/resume operations.
class RemovalCalls {
public:
    RemovalCalls();~RemovalCalls();RemovalCalls(const RemovalCalls&)=delete;RemovalCalls& operator=(const RemovalCalls&)=delete;
    const RemovalOperation* Active()const;
    std::uint64_t Id()const;std::size_t Depth()const;
    std::optional<RemovalReceiver> View()const;std::optional<RemovalReceiver> ReturnView()const;
    const std::array<std::uint32_t,3>& Draws()const;
    bool StartRoot(const CityModel&,const SimulationState&,const Random&,const DirtyRedrawRuntime&,RemovalInput,RemovalReceiver,
        const RemovalEnvironment&,const BuildingCatalog&,const EntityDirtyTables&,std::string& error);
    CityModel& City();SimulationState& State();Random& Streams();DirtyRedrawRuntime& Runtime();
    const CityModel& City()const;const SimulationState& State()const;const Random& Streams()const;const DirtyRedrawRuntime& Runtime()const;
    bool Advance(const RemovalEnvironment&,const RemovalResources&,RemovalStepEffects&,std::string& error);
    bool ResumeAfterPresent(std::string& error);bool ResumeAfterWait(std::string& error);bool ResumeAfterFrontend(std::string& error);
    bool StartNested(RemovalReceiver,std::uint16_t zoom,const RemovalEnvironment&,const BuildingCatalog&,const EntityDirtyTables&,std::string& error);
    bool FinishNested(RemovalReceiver,const RemovalEnvironment&,const TerrainReconstructionTables&,std::string& error);
    bool FinishRoot(CityModel&,SimulationState&,Random&,DirtyRedrawRuntime&,std::string& error);
private:
    struct Impl;std::unique_ptr<Impl> impl_;
};
}
