#pragma once
#include "sim/Notices.h"
#include "sim/PlantRemoval.h"
#include <array>
#include <memory>
#include <vector>
namespace sc2k::sim {
struct CityModel;
class SimulationState;
class Random;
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
struct AnnualMicroView{std::uint32_t receiverToken=0;bool mainReceiver=false;};
// Private annual transaction with a source cursor across actual callback/child
// work. No root owner changes until Commit. Caller must consume actual callback
// effects before ResumeAfterCallback and actual child frame/wait effects before
// resuming/finishing removal. Full UI/audio timing parity is outside this core.
// Callbacks must edit current candidate owners, not roots (Commit replaces roots).
// Mutable owners route to the child while Removing; retained references expire
// at Advance/StartPlantRemoval/Finish/Commit. PendingPlant expires at Finish,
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
        const PlantRemovalEnvironment& environment,const BuildingCatalog& catalog,const EntityDirtyTables& entities,std::string& error);
    const PlantRemovalOperation* PendingPlant() const;
    bool AdvancePlantRemoval(const PlantRemovalEnvironment& environment,const PlantRemovalResources& resources,
        PlantRemovalStepEffects& effects,std::string& error);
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
