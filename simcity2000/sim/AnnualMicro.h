#pragma once
#include "sim/Notices.h"
#include "sim/RemovalCalls.h"
#include <array>
#include <memory>
#include <vector>
namespace sc2k::sim {
struct CityModel;
class SimulationState;
class Random;
// Native 00441DC9, shared by construction and the annual metadata pass.
unsigned FacilityPopulationCap(const SimulationState&,int argument,int divisor);
struct AnnualMicroRuntime
{
    std::uint16_t native004D1794; // Separate query-produced input, not derived here.
    std::string locale; // Mutable native locale string; FF lowercases its ASCII prefix.
};
struct AnnualMicroNotice{std::uint16_t id;std::uint8_t parameter;};
struct AnnualMicroEffects
{
    std::array<std::uint32_t,3> draws{}; // Game,CRT,feedback (including the six-bit helper).
    std::array<std::uint32_t,3> removalDraws{}; // Numeric child work; external callback draws are separate.
    std::vector<AnnualMicroNotice> notices; // Original invocation order, including suppressed calls.
    std::vector<std::uint16_t> dialogs; // Reached external mass-removal messages211/212.
};
// Numeric00440A94 paths. Raw XMIC words are decoded/encoded in file byte order.
// Atomic convenience wrapper rejects reached external removal/newspaper/message
// callbacks, non-ASCII locale conversion and native arithmetic faults. Use the
// staged operation for actual callback/child continuation.
// Such failures publish no XMIC/scalar/notice/random/runtime/effect changes.
// Does not settle cash or enable phase0 on its own.
bool UpdateAnnualMicro(CityModel& city,SimulationState& state,Random& random,
    AnnualMicroRuntime& runtime,const std::optional<PlantRenewalCosts>& costs,
    const NoticeInsertionInputs& notices,AnnualMicroEffects& effects,std::string& error);
enum class AnnualMicroStage : std::uint8_t {Ready,NeedsNewspaper,NeedsCenter,NeedsMessage,NeedsPlantRemoval,Removing,Complete,Failed,Committed};
using AnnualMicroView=RemovalReceiver;
// Private annual transaction with a source cursor across actual callback/child
// work. No root owner changes until Commit. Caller must consume actual callback
// effects before ResumeAfterCallback and actual child frame/wait effects before
// resuming/finishing removal. Full UI/audio timing parity is outside this core.
// Callbacks must edit current candidate owners, not roots (Commit replaces roots).
// Mutable owners route to the child while Removing; retained references expire
// at every stepping/start/finish/resume call. PendingPlant is the active call
// only, expires on transitions and is const (cannot publish independently).
// Each call ID is monotonic within this annual owner, across regional roots.
// Pair it with the enclosing operation identity for host bitmap bindings.
// Retire child bindings on every pop, including a failed return tail.
// Present/Wait/Frontend require actual host work before resume; consume entry
// and completed tail graphics without pumping. Parent receiver and entry bitmap
// survive children; never restore stale global dirty/raster values on return.
// PendingPlant expires at Finish,
// Commit or destruction. Complete candidates are available read-only.
class AnnualMicroOperation
{
public:
    static std::unique_ptr<AnnualMicroOperation> Begin(const CityModel& city,const SimulationState& state,
        const Random& random,const AnnualMicroRuntime& runtime,const DirtyRedrawRuntime& redraw,
        AnnualMicroView view,std::string& error);
    ~AnnualMicroOperation();
    AnnualMicroOperation(const AnnualMicroOperation&)=delete;
    AnnualMicroOperation& operator=(const AnnualMicroOperation&)=delete;
    AnnualMicroStage Stage() const;
    const AnnualMicroEffects& Effects() const;
    std::optional<AnnualMicroNotice> PendingNotice() const;
    std::optional<std::uint16_t> PendingMessage() const; // Native49BD69(id,0,-1).
    std::optional<std::array<std::int16_t,2>> PendingLocation() const;
    CityModel& City(); const CityModel& City() const;
    SimulationState& State(); const SimulationState& State() const;
    Random& Streams(); const Random& Streams() const;
    AnnualMicroRuntime& Runtime(); const AnnualMicroRuntime& Runtime() const;
    DirtyRedrawRuntime& Redraw(); const DirtyRedrawRuntime& Redraw() const;
    bool Advance(const std::optional<PlantRenewalCosts>& costs,const NoticeInsertionInputs& notices,std::string& error);
    bool ResumeAfterCallback(std::string& error);
    bool StartPlantRemoval(std::uint32_t receiverToken,std::uint16_t receiverZoom,
        const RemovalEnvironment& environment,const BuildingCatalog& catalog,const EntityDirtyTables& entities,std::string& error);
    const RemovalOperation* PendingPlant() const;
    bool AdvancePlantRemoval(const RemovalEnvironment& environment,const RemovalResources& resources,
        RemovalStepEffects& effects,std::string& error);
    std::uint64_t RemovalCallId()const;
    std::size_t RemovalDepth()const;
    std::optional<AnnualMicroView> RemovalView()const;
    std::optional<AnnualMicroView> RemovalReturnView()const;
    bool StartNestedRemoval(AnnualMicroView receiver,std::uint16_t receiverZoom,const RemovalEnvironment&,
        const BuildingCatalog&,const EntityDirtyTables&,std::string& error);
    // Completed child commits/pops once. False after that leaves the active
    // parent ChildReturnPending; repair owners and call this again, even at depth1.
    bool FinishNestedRemoval(AnnualMicroView receiver,const RemovalEnvironment&,const TerrainReconstructionTables&,std::string& error);
    bool ResumePlantAfterPresent(std::string& error);
    bool ResumePlantAfterFrontend(std::string& error);
    bool ResumePlantAfterWait(std::string& error);
    bool FinishPlantRemoval(std::string& error);
    bool Commit(CityModel& city,SimulationState& state,Random& random,AnnualMicroRuntime& runtime,
        DirtyRedrawRuntime& redraw,AnnualMicroEffects& effects,std::string& error);
private:
    AnnualMicroOperation();
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
}
