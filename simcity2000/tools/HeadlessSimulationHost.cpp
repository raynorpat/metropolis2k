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
bool HeadlessSimulationHost::ConsumeCommitted(const AdvanceResult& result,std::string& error)
{
    if(!result.completed){error="Headless committed intents require a completed tick";return false;}
    const auto emit=[&](std::string text){removal_.RecordIntent(std::move(text));};
    const auto& unlock=result.unlockEffects.presentation;
    if(unlock.markToolbarItem5)emit("unlock.mark5");
    for(unsigned i=0;i<unlock.menuRefreshCount;++i)emit("unlock.menu");
    // Phase0/growth callback intents were already consumed before publication.
    const auto& milestone=result.phase22Effects.milestone;
    if(milestone.count>milestone.events.size()){error="Headless milestone event count out of range";return false;}
    for(unsigned i=0;i<milestone.count;++i){const auto& event=milestone.events[i];switch(event.kind){
    case MilestoneEffectKind::Cursor:emit("milestone.cursor:"+std::to_string(event.first));break;
    case MilestoneEffectKind::NewspaperMenu:emit("milestone.newspaper-menu");break;
    case MilestoneEffectKind::Selection21:emit("milestone.selection21");break;
    case MilestoneEffectKind::Mark5:emit("milestone.mark5:"+std::to_string(event.mask5));break;
    case MilestoneEffectKind::Menu:emit("milestone.menu:"+std::to_string(event.mask5));break;
    case MilestoneEffectKind::Message:emit("milestone.message:"+std::to_string(event.first)+":"+std::to_string(event.second));break;
    case MilestoneEffectKind::Center:emit("milestone.center:"+std::to_string(event.first)+":"+std::to_string(event.second));break;
    default:error="Unknown headless milestone event";return false;
    }}
    const auto& ending=result.phase22Effects.terminal;
    if(ending.count>ending.invocations.size()){error="Headless ending count out of range";return false;}
    for(unsigned i=0;i<ending.count;++i){const auto& effects=ending.invocations[i].effects;
        if(effects.count>effects.events.size()){error="Headless terminal event count out of range";return false;}
        for(unsigned j=0;j<effects.count;++j){const auto& event=effects.events[j];switch(event.kind){
        case TerminalEffectKind::Sound:
            emit("terminal.sound:"+std::to_string(event.resource));
            if (sound_) sound_(event.resource);
            break;
        case TerminalEffectKind::Text:emit("terminal.text:"+std::to_string(event.resource)+":"+std::to_string(event.messageResource));break;
        case TerminalEffectKind::Dialog:emit("terminal.dialog:"+std::to_string(event.resource)+":"+std::to_string(event.messageResource));break;
        default:error="Unknown headless terminal event";return false;
        }}
    }
    for(const auto& event:result.phase23Effects.events)switch(event.kind){
    case Phase23EventKind::RefreshPanel:emit("phase23.panel:"+std::to_string(event.value));break;
    case Phase23EventKind::InitializationRequested:
    case Phase23EventKind::DrawView:
    case Phase23EventKind::PresentView:
        error="Canonical headless profile has no registered phase23 view";return false;
    default:error="Unknown headless phase23 event";return false;
    }
    const auto& phase24=result.phase24Effects;
    for(const auto& event:phase24.events)switch(event.kind){
    case Phase24EventKind::RefreshToolbar:emit("phase24.toolbar");break;
    case Phase24EventKind::RefreshPanel:emit("phase24.panel:"+std::to_string(event.value));break;
    case Phase24EventKind::SetAdvice:
        emit("phase24.advice:"+std::to_string(phase24.advice.code)+":"+(phase24.advice.statusResource?std::to_string(*phase24.advice.statusResource):"clear"));break;
    case Phase24EventKind::RefreshStatus:
        emit("phase24.status:"+std::to_string(phase24.status.treasury)+":"+std::to_string(phase24.status.activeEvent)+":"+
            std::to_string(phase24.status.eventType)+":"+std::to_string(phase24.status.weather));break;
    default:error="Unknown headless phase24 event";return false;
    }
    error.clear();return true;
}
void HeadlessSimulationHost::ReleaseOperation(std::uint64_t operation) noexcept
{
    if(newspaper_&&newspaper_->operation==operation)newspaper_.reset();
    removal_.ReleaseOperation(operation);
}
}
