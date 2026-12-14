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
        const RemovalEnvironment& environment,const BuildingCatalog& catalog,const EntityDirtyTables& entities,std::string& error);
    bool AdvancePlantRemoval(const RemovalEnvironment& environment,const RemovalResources& resources,
        RemovalStepEffects& effects,std::string& error);
    bool ResumePlantAfterPresent(std::string& error);
    bool ResumePlantAfterFrontend(std::string& error);
    bool StartNestedRemoval(AnnualMicroView,std::uint16_t,const RemovalEnvironment&,const BuildingCatalog&,const EntityDirtyTables&,std::string& error);
    bool FinishNestedRemoval(AnnualMicroView v,const RemovalEnvironment&,const TerrainReconstructionTables&,std::string& error);
    bool ResumePlantAfterWait(std::string& error);
    bool FinishPlantRemoval(std::string& error);
    bool FinishAnnual(std::string& error);
    bool Commit(CityModel& city,SimulationState& state,Random& random,AnnualMicroRuntime& runtime,
        DirtyRedrawRuntime& redraw,std::int16_t& month,MonthlyFinanceEffects& effects,std::string& error);
private:
    MonthlyFinanceOperation();
    struct Impl;std::unique_ptr<Impl> impl_;
};
// Nonpublishing execution capability for an enclosing transaction. It is valid
// only while that transaction owns the underlying monthly operation. No Commit
// is exposed; all candidate-reference and explicit dispatch-boundary rules apply.
class MonthlyFinanceExecution
{
public:
    MonthlyFinanceStage Stage()const{return work_->Stage();}
    std::int16_t& Month(){return work_->Month();}
    CityModel& City(){return work_->City();}
    SimulationState& State(){return work_->State();}
    Random& Streams(){return work_->Streams();}
    AnnualMicroRuntime& Runtime(){return work_->Runtime();}
    DirtyRedrawRuntime& Redraw(){return work_->Redraw();}
    const AnnualMicroOperation* Annual()const{return work_->Annual();}
    bool Advance(const std::optional<SettlementFactors>& f,const NoticeInsertionInputs& n,std::string& e){return work_->Advance(f,n,e);}
    bool ResumeAfterCallback(std::string& e){return work_->ResumeAfterCallback(e);}
    bool StartAnnual(AnnualMicroView v,std::string& e){return work_->StartAnnual(v,e);}
    bool AdvanceAnnual(const std::optional<PlantRenewalCosts>& c,const NoticeInsertionInputs& n,std::string& e){return work_->AdvanceAnnual(c,n,e);}
    bool ResumeAnnualAfterCallback(std::string& e){return work_->ResumeAnnualAfterCallback(e);}
    bool StartPlantRemoval(std::uint32_t t,std::uint16_t z,const RemovalEnvironment& env,
        const BuildingCatalog& c,const EntityDirtyTables& tables,std::string& e){return work_->StartPlantRemoval(t,z,env,c,tables,e);}
    bool AdvancePlantRemoval(const RemovalEnvironment& env,const RemovalResources& r,RemovalStepEffects& f,std::string& e){return work_->AdvancePlantRemoval(env,r,f,e);}
    bool ResumePlantAfterPresent(std::string& e){return work_->ResumePlantAfterPresent(e);}
    bool ResumePlantAfterFrontend(std::string& e){return work_->ResumePlantAfterFrontend(e);}
    bool StartNestedRemoval(AnnualMicroView v,std::uint16_t z,const RemovalEnvironment& env,const BuildingCatalog& c,const EntityDirtyTables& t,std::string& e){return work_->StartNestedRemoval(v,z,env,c,t,e);}
    bool FinishNestedRemoval(AnnualMicroView v,const RemovalEnvironment& env,const TerrainReconstructionTables& t,std::string& e){return work_->FinishNestedRemoval(v,env,t,e);}
    bool ResumePlantAfterWait(std::string& e){return work_->ResumePlantAfterWait(e);}
    bool FinishPlantRemoval(std::string& e){return work_->FinishPlantRemoval(e);}
    bool FinishAnnual(std::string& e){return work_->FinishAnnual(e);}
private:
    friend class Phase0Operation;
    explicit MonthlyFinanceExecution(MonthlyFinanceOperation& work):work_(&work){}
    MonthlyFinanceOperation* work_;
};
}
