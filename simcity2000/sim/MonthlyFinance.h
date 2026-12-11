#pragma once
#include "sim/AnnualMicro.h"
#include "sim/MonthlyLedger.h"
namespace sc2k::sim {
enum class MonthlyFinanceStage : std::uint8_t {
    Ready,NeedsTitle,NeedsAnnual,Annual,NeedsDisableAutoBudget,NeedsRefreshViews,
    NeedsLowFundsMessage,Complete,Failed,Committed
};
struct MonthlyFinanceEffects
{
    bool settled=false;
    AnnualMicroEffects annual;
    MonthlyLedgerEffects ledger;
};
// Complete numeric00463EEC with explicit external title/menu/view/message ports.
// Requires actual callbacks before ResumeAfterCallback; RefreshViews is native
// document hint0 (invalidate/update), not phase23 hint2 numeric traversal.
// LowFundsMessage is49BD69(0x124,0,-1). The owned annual
// must actually complete; FinishAnnual cannot substitute an external result.
// Callbacks use current candidate owners, including Month (not derived from
// steps here). Root owners publish only at Commit. Reacquire owner references
// after every stepping/start/finish/resume method, including nested plant
// transitions. The const Annual pointer expires at FinishAnnual or destruction.
// Only explicit callback/wait stages permit external message dispatch; consume
// completed children and advance uninterrupted until the next such boundary.
// This does not perform the outer phase0 budget/newspaper/census reset sequence.
class MonthlyFinanceOperation
{
public:
    static std::unique_ptr<MonthlyFinanceOperation> Begin(const CityModel& city,
        const SimulationState& state,const Random& random,const AnnualMicroRuntime& runtime,
        const DirtyRedrawRuntime& redraw,std::int16_t month);
    ~MonthlyFinanceOperation();
    MonthlyFinanceOperation(const MonthlyFinanceOperation&)=delete;
    MonthlyFinanceOperation& operator=(const MonthlyFinanceOperation&)=delete;
    MonthlyFinanceStage Stage() const;
    std::int16_t& Month(); const std::int16_t& Month() const;
    CityModel& City(); const CityModel& City() const;
    SimulationState& State(); const SimulationState& State() const;
    Random& Streams(); const Random& Streams() const;
    AnnualMicroRuntime& Runtime(); const AnnualMicroRuntime& Runtime() const;
    DirtyRedrawRuntime& Redraw(); const DirtyRedrawRuntime& Redraw() const;
    const MonthlyFinanceEffects& Effects() const;
    bool Advance(const std::optional<SettlementFactors>& factors,const NoticeInsertionInputs& notices,std::string& error);
    bool ResumeAfterCallback(std::string& error);
    bool StartAnnual(AnnualMicroView currentView,std::string& error);
    const AnnualMicroOperation* Annual() const;
    bool AdvanceAnnual(const std::optional<PlantRenewalCosts>& costs,const NoticeInsertionInputs& notices,std::string& error);
    bool ResumeAnnualAfterCallback(std::string& error);
    bool StartPlantRemoval(std::uint32_t receiverToken,std::uint16_t receiverZoom,
        const PlantRemovalEnvironment& environment,const BuildingCatalog& catalog,const EntityDirtyTables& entities,std::string& error);
    bool AdvancePlantRemoval(const PlantRemovalEnvironment& environment,const PlantRemovalResources& resources,
        PlantRemovalStepEffects& effects,std::string& error);
    bool ResumePlantAfterWait(std::string& error);
    bool FinishPlantRemoval(std::string& error);
    bool FinishAnnual(std::string& error);
    bool Commit(CityModel& city,SimulationState& state,Random& random,AnnualMicroRuntime& runtime,
        DirtyRedrawRuntime& redraw,std::int16_t& month,MonthlyFinanceEffects& effects,std::string& error);
private:
    MonthlyFinanceOperation();
    struct Impl;std::unique_ptr<Impl> impl_;
};
}
