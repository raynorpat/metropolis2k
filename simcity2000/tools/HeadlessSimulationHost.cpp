#include "tools/HeadlessSimulationHost.h"
#include <utility>
namespace sc2k::tools {
using namespace sim;
HeadlessSimulationHost::HeadlessSimulationHost(SimulationEnvironment environment):environment_(std::move(environment)){}
SimulationEnvironment HeadlessSimulationHost::Environment(const SimulationSession&){return environment_;}
bool HeadlessSimulationHost::Handle(SimulationSession& session,const PendingPhase0Call& request,std::string& error)
{
    const auto pending=session.PendingPhase0Callback();
    if(!request.claimed||!pending||!pending->claimed||pending->id!=request.id||pending->operationId!=request.operationId){
        error="Headless callback is not the current claimed identity";return false;
    }
    // Read the current Session payload, never a caller-supplied forged stage.
    const auto& call=*pending;
    if(call.kind==Phase0CallbackKind::Outer){
        switch(call.outer){
        case Phase0Stage::NeedsTitle:
        case Phase0Stage::NeedsBudgetPrepare:
        case Phase0Stage::NeedsBudgetStop:
        case Phase0Stage::NeedsBudgetDialog:
        case Phase0Stage::NeedsBudgetFinish:
            error.clear();return true; // Logical title/cursor/audio/dialog consumption; owners unchanged.
        case Phase0Stage::NeedsBudgetMusic:
            if(!call.music){error="Headless budget music has no selection";return false;}
            error.clear();return true; // Core owns selection and its feedback draw, even with playback=1.
        case Phase0Stage::NeedsNewspaperConstruct:
            if(newspaper_){error="Headless newspaper already constructed";return false;}
            newspaper_=Newspaper{call.operationId};error.clear();return true;
        case Phase0Stage::NeedsNewspaperShow:
            if(!newspaper_||newspaper_->operation!=call.operationId||newspaper_->shown||!call.newspaperSelection){
                error="Headless newspaper show has no matching constructed object or selection";return false;
            }
            newspaper_->shown=true;error.clear();return true;
        case Phase0Stage::NeedsNewspaperDestroy:
            if(!newspaper_||newspaper_->operation!=call.operationId||!newspaper_->shown){
                error="Headless newspaper destroy has no matching shown object";return false;
            }
            newspaper_.reset();error.clear();return true;
        default:break;
        }
    }else if(call.kind==Phase0CallbackKind::Finance){
        switch(call.finance){
        case MonthlyFinanceStage::NeedsTitle:
        case MonthlyFinanceStage::NeedsDisableAutoBudget:
        case MonthlyFinanceStage::NeedsRefreshViews:
        case MonthlyFinanceStage::NeedsLowFundsMessage:
            // Numeric changes, including automaticBudget=0, belong to ResumeAfterCallback.
            error.clear();return true;
        default:break;
        }
    }
    error="Headless phase0 callback route is not implemented";return false;
}
bool HeadlessSimulationHost::HandleGrowth(SimulationSession&,const PendingGrowthCall&,std::string& error)
{
    error="Headless growth callback route is not implemented; resource repair is not fabricated";return false;
}
void HeadlessSimulationHost::ReleaseOperation(std::uint64_t operation) noexcept
{
    if(newspaper_&&newspaper_->operation==operation)newspaper_.reset();
}
}
