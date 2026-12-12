#include "tools/HeadlessSimulationHost.h"
#include <utility>
namespace sc2k::tools {
using namespace sim;
HeadlessSimulationHost::HeadlessSimulationHost(SimulationEnvironment environment,std::size_t traceLimit):environment_(std::move(environment)),removal_(traceLimit){}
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
    }else if(call.kind==Phase0CallbackKind::Annual){
        switch(call.annual){
        case AnnualMicroStage::NeedsNewspaper:
            if(!call.notice){error="Headless annual newspaper has no notice";return false;}
            // Extra edition is one synchronous logical operation, independent of
            // the subscribed newspaper's outer construct/show/destroy lifetime.
            error.clear();return true;
        case AnnualMicroStage::NeedsCenter:
            if(!call.location){error="Headless annual center has no location";return false;}
            // No physical viewport or message pump; never edit the building or
            // simulation centre to simulate a completed removal.
            error.clear();return true;
        case AnnualMicroStage::NeedsMessage:
            if(!call.message){error="Headless annual message has no identifier";return false;}
            error.clear();return true;
        default:break;
        }
    }
    const RemovalBindingKey key{call.operationId,0,call.removalCallId};
    switch(call.kind){
    case Phase0CallbackKind::PlantEntry:
        if(!call.entry){error="Headless plant entry payload missing";return false;}
        return removal_.Begin(key,*call.entry,error);
    case Phase0CallbackKind::PlantTail:
        if(!call.removal){error="Headless plant tail payload missing";return false;}
        return removal_.Finish(key,*call.removal,error);
    case Phase0CallbackKind::PlantNested:
        if(!call.nestedReceiverToken||!call.location){error="Headless nested plant target missing";return false;}
        [[fallthrough]];
    case Phase0CallbackKind::PlantPresent:
    case Phase0CallbackKind::PlantWait:
    case Phase0CallbackKind::PlantFrontend:
        if(!call.removal){error="Headless plant effects missing";return false;}
        return removal_.Consume(key,*call.removal,error);
    default:break;
    }
    error="Headless phase0 callback route is not implemented";return false;
}
bool HeadlessSimulationHost::HandleGrowth(SimulationSession& session,const PendingGrowthCall& request,std::string& error)
{
    const auto pending=session.PendingGrowthCallback();
    if(!request.claimed||!pending||!pending->claimed||pending->id!=request.id||pending->operationId!=request.operationId){
        error="Headless growth callback is not the current claimed identity";return false;
    }
    const auto& call=*pending;const RemovalBindingKey key{call.operationId,call.invocation,call.removalCallId};
    switch(call.kind){
    case GrowthCallbackKind::Center:
        if(!call.location){error="Headless growth center has no location";return false;}
        removal_.RecordIntent("growth.center");error.clear();return true;
    case GrowthCallbackKind::TileEffects:
        return removal_.Tile(call.tile,error);
    case GrowthCallbackKind::Entry:
        if(!call.entry){error="Headless growth entry payload missing";return false;}
        return removal_.Begin(key,*call.entry,error);
    case GrowthCallbackKind::Tail:
        if(!call.removal){error="Headless growth tail payload missing";return false;}
        return removal_.Finish(key,*call.removal,error);
    case GrowthCallbackKind::Nested:
        if(!call.nestedReceiverToken||!call.location){error="Headless nested growth target missing";return false;}
        [[fallthrough]];
    case GrowthCallbackKind::Present:
    case GrowthCallbackKind::Wait:
    case GrowthCallbackKind::Frontend:
        if(!call.removal){error="Headless growth effects missing";return false;}
        return removal_.Consume(key,*call.removal,error);
    case GrowthCallbackKind::Repair:
        error="Headless host cannot fabricate missing underground resources";return false;
    }
    error="Headless growth callback route is not implemented";return false;
}
void HeadlessSimulationHost::ReleaseOperation(std::uint64_t operation) noexcept
{
    if(newspaper_&&newspaper_->operation==operation)newspaper_.reset();
    removal_.ReleaseOperation(operation);
}
}
