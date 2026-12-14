#include "tools/SimulationRunner.h"
#include "tools/GameplayEncoding.h"
#include "tools/HeadlessSimulationHost.h"
#include <climits>
#include <stdexcept>
namespace sc2k::tools {
namespace {
using namespace sim;
bool Digest(const std::string& text){
    return text.size()==64&&text.find_first_not_of("0123456789abcdef")==std::string::npos;
}
bool Validate(const SimulationRunRequest& request,const std::optional<std::string>& tables,std::string& error){
    if(request.ticks>INT_MAX||request.traceLimit>1000000){error="Run tick/trace limit is out of range";return false;}
    if(request.buildIdentity.empty()){error="Run build identity is required";return false;}
    if(!tables){error="Run requires the compiled original table manifest";return false;}
    for(const auto* role:{"city","sprites-special","sprites-large","sprites-smallmed"}){
        if(request.artifacts.count(role)==0){error=std::string("Run artifact identity missing: ")+role;return false;}
    }
    for(const auto& item:request.artifacts)if(item.first.empty()||!Digest(item.second)){error="Run artifact SHA-256 is invalid";return false;}
    const auto supplied=request.artifacts.find("table-manifest");
    if(supplied!=request.artifacts.end()&&supplied->second!=*tables){error="Run table manifest conflicts with the compiled identity";return false;}
    if(bool(request.decisions)!=(request.artifacts.count("decision-script")!=0)){error="Decision script and artifact presence disagree";return false;}
    if(request.decisions){
        std::optional<std::uint32_t> previous;
        for(const auto& entry:request.decisions->records){
            if(entry.step>INT_MAX||(previous&&entry.step<=*previous)){error="Run decision records must have increasing clock-range steps";return false;}
            previous=entry.step;
        }
    }
    return true;
}
std::string Records(const std::vector<DecisionRecord>& records,std::size_t count){
    std::string text;for(std::size_t i=0;i<count;++i){if(i)text+=",";text+=std::to_string(records[i].step)+":"+std::to_string(records[i].answer);}return text;
}
template<std::size_t N> std::string Name(unsigned index,const char* const (&names)[N]){return index<N?names[index]:"unknown-"+std::to_string(index);}
std::string Route(const PendingPhase0Call& call){
    static const char* const kinds[]={"outer","finance","annual","plant-entry","plant-wait","plant-tail","plant-present","plant-frontend","plant-nested"};
    static const char* const outer[]={"ready","title","budget-prepare","budget-stop","budget-music","budget-dialog","budget-finish","needs-finance","finance","newspaper-construct","newspaper-show","newspaper-destroy","complete","failed","committed"};
    static const char* const finance[]={"ready","title","needs-annual","annual","disable-auto-budget","refresh-views","low-funds-message","complete","failed","committed"};
    static const char* const annual[]={"ready","newspaper","center","message","needs-plant-removal","removing","complete","failed","committed"};
    auto name="phase0/"+Name(static_cast<unsigned>(call.kind),kinds);
    if(call.kind==Phase0CallbackKind::Outer)name+="/"+Name(static_cast<unsigned>(call.outer),outer);
    if(call.kind==Phase0CallbackKind::Finance)name+="/"+Name(static_cast<unsigned>(call.finance),finance);
    if(call.kind==Phase0CallbackKind::Annual)name+="/"+Name(static_cast<unsigned>(call.annual),annual);
    if(call.removalCallId)name+="/leaf="+std::to_string(call.removalCallId);
    return name;
}
std::string Route(const PendingGrowthCall& call){
    static const char* const kinds[]={"center","tile-effects","entry","present","wait","frontend","nested","tail","repair"};
    return "growth/"+Name(static_cast<unsigned>(call.kind),kinds)+"/invocation="+std::to_string(call.invocation)+"/leaf="+std::to_string(call.removalCallId);
}
ReportAttempt Attempt(const AdvanceResult& result){
    ReportAttempt attempt;attempt.step=result.step;attempt.phase=result.phase;attempt.completed=result.completed;attempt.call=result.call;attempt.detail=result.error;attempt.stopCode=result.stopCode;
    if(result.callback){attempt.operationId=result.callback->operationId;attempt.callbackId=result.callback->id;attempt.pendingKind=Route(*result.callback);}
    if(result.growthCallback){attempt.operationId=result.growthCallback->operationId;attempt.callbackId=result.growthCallback->id;attempt.pendingKind=Route(*result.growthCallback);}
    if(result.decision){attempt.decisionId=result.decision->id;attempt.pendingKind="special-area-offer";}
    if(result.missingInput==SimulationInput::GrowthTransportRootCost)attempt.pendingKind="input/growth-transport-root-cost";
    return attempt;
}
void Boundary(SimulationReport& report,CalendarSnapshot calendar,const std::string& call,const std::string& reason){
    report.outcome=ReportOutcome::Failed;report.stopReason=reason;ReportAttempt attempt;
    attempt.step=calendar.steps;attempt.phase=calendar.phase;attempt.hostBoundary=true;attempt.call=call;attempt.detail=reason;report.attempt=std::move(attempt);
}
class Trace {
public:
    explicit Trace(SimulationReport& report):report_(report){}
    void Emit(std::string value){++report_.traceTotal;if(report_.trace.size()<report_.traceLimit)report_.trace.push_back(std::move(value));}
    void Drain(const HeadlessSimulationHost& host){
        const auto& source=host.RemovalEffects();const auto stored=source.Trace().size();
        for(std::size_t i=hostStored_;i<stored;++i)Emit(source.Trace()[i]);
        report_.traceTotal+=source.TraceTotal()-hostTotal_-(stored-hostStored_);
        hostTotal_=source.TraceTotal();hostStored_=stored;
    }
private:
    SimulationReport& report_;std::uint64_t hostTotal_=0;std::size_t hostStored_=0;
};
}
std::unique_ptr<SimulationReport> RunSimulation(const sim::CityModel& city,const HeadlessNumericProfile& profile,
    const SimulationRunRequest& request,std::string& error)
{
    const auto tables=CompiledTableManifestSha256();if(!Validate(request,tables,error))return nullptr;
    auto report=std::make_unique<SimulationReport>();auto& out=*report;
    out.engineContract="sc2k-session-numeric-v1";out.buildIdentity=request.buildIdentity;out.policy=HeadlessNumericProfile::Policy;
    out.artifacts=request.artifacts;out.artifacts["table-manifest"]=*tables;out.configuration=profile.Configuration();out.metadata=request.metadata;
    out.initialRandom=profile.Inputs().random;out.requested=request.ticks;out.traceLimit=request.traceLimit;
    const std::vector<DecisionRecord> empty;const auto& decisions=request.decisions?request.decisions->records:empty;std::size_t consumed=0;
    std::optional<PendingDecision> acceptedDecision;
    out.configuration["decisions.present"]=std::to_string(bool(request.decisions));out.configuration["decisions.planned.count"]=std::to_string(decisions.size());
    out.configuration["decisions.planned"]=Records(decisions,decisions.size());
    SimulationSession session;if(!session.Load(city,profile.Inputs(),error))return nullptr;
    out.start=session.Calendar();HeadlessSimulationHost host(profile.Environment(),request.traceLimit);Trace trace(out);
    session.SetSpeed(Speed::Swallow);out.metadata["pacing"]="swallow";out.metadata["heartbeats"]="0";
    {
        Phase0CallbackDriver driver(session,host);
        if(request.ticks){session.Heartbeat();out.metadata["heartbeats"]="1";}
        for(;;){
            const auto calendar=session.Calendar();
            if(out.completed==request.ticks){
                if(consumed<decisions.size())Boundary(out,calendar,"decision-script",decisions[consumed].step<=calendar.steps?"Stale decision-script entry at committed boundary":"Unused decision-script entries remain after requested count");
                break;
            }
            // A saturated clock remains the primary stop, even with stale entries.
            if(calendar.steps!=INT_MAX&&consumed<decisions.size()&&decisions[consumed].step<=calendar.steps){Boundary(out,calendar,"decision-script","Stale decision-script entry at step "+std::to_string(decisions[consumed].step));break;}
            const auto next=driver.Advance();
            if(!next){Boundary(out,calendar,"callback-driver","Callback driver replaced or reentered the simulation root");break;}
            const auto& result=*next;
            if(result.completed){
                acceptedDecision.reset();
                ++out.completed;trace.Emit("tick.commit:"+std::to_string(result.step)+":"+std::to_string(result.phase));
                const bool presented=host.ConsumeCommitted(result,error);trace.Drain(host);
                if(result.status==AdvanceStatus::Stopped){
                    out.outcome=ReportOutcome::Terminal;out.attempt=Attempt(result);out.stopReason="Original terminal stop";
                    if(!presented){out.stopReason+="; "+error;out.attempt->detail=error;}
                    break;
                }
                if(!presented){Boundary(out,session.Calendar(),"committed-intents",error);break;}
                continue;
            }
            if(result.status==AdvanceStatus::NeedsCallback){
                // Capture identity before dispatch: a rejected callback clears it.
                auto attempt=Attempt(result);trace.Emit("callback:"+attempt.pendingKind+":"+std::to_string(*attempt.callbackId));
                const auto status=driver.DispatchPending(error);trace.Drain(host);
                if(status==Phase0DispatchStatus::Handled)continue;
                out.outcome=result.growthCallback&&result.growthCallback->kind==GrowthCallbackKind::Repair?ReportOutcome::MissingInput:ReportOutcome::Failed;
                out.stopReason=error.empty()?"Callback driver did not handle the current request":error;attempt.detail=out.stopReason;out.attempt=std::move(attempt);break;
            }
            if(result.status==AdvanceStatus::NeedsDecision){
                if(!result.decision||result.decision->kind!=DecisionKind::SpecialAreaOffer){
                    out.outcome=ReportOutcome::Failed;out.attempt=Attempt(result);out.stopReason="Unsupported simulation decision request";break;
                }
                if(consumed<decisions.size()&&decisions[consumed].step==result.decision->step){
                    const auto& answer=decisions[consumed];
                    if(!session.ResolveDecision(result.decision->id,answer.answer,error)){
                        out.outcome=ReportOutcome::Failed;out.attempt=Attempt(result);out.stopReason=error;break;
                    }
                    acceptedDecision=result.decision;
                    ++consumed;trace.Emit("decision.consume:"+std::to_string(answer.step)+":"+std::to_string(answer.answer));
                    continue; // Same tick, no extra heartbeat and no completed count.
                }
                out.outcome=ReportOutcome::NeedsDecision;out.attempt=Attempt(result);
                out.stopReason="Decision script has no answer for step "+std::to_string(result.step);
                if(consumed<decisions.size())out.stopReason+="; next entry is step "+std::to_string(decisions[consumed].step);
                break;
            }
            if(result.status==AdvanceStatus::ClockLimit){out.outcome=ReportOutcome::ClockLimit;out.attempt=Attempt(result);out.stopReason="Original simulation clock limit";break;}
            if(result.status==AdvanceStatus::Failed){
                out.outcome=result.missingInput?ReportOutcome::MissingInput:ReportOutcome::Failed;out.attempt=Attempt(result);
                if(acceptedDecision&&acceptedDecision->step==result.step){
                    out.attempt->decisionId=acceptedDecision->id;out.attempt->pendingKind="special-area-offer";
                }
                out.stopReason=result.error.empty()?"Simulation tick failed":result.error;break;
            }
            Boundary(out,session.Calendar(),"callback-driver","Unexpected non-progress simulation status "+std::to_string(static_cast<unsigned>(result.status)));break;
        }
    } // Cancel any suspended callback operation before recording cleanup/state.
    trace.Drain(host);out.metadata["host.outstanding-bindings"]=std::to_string(host.RemovalEffects().OutstandingBindings());out.metadata["host.retired-bindings"]=std::to_string(host.RemovalEffects().RetiredBindings());
    out.configuration["decisions.consumed.count"]=std::to_string(consumed);out.configuration["decisions.consumed"]=Records(decisions,consumed);out.configuration["decisions.remaining.count"]=std::to_string(decisions.size()-consumed);
    const auto gameplay=EncodeSessionGameplay(session,error);if(!gameplay)return nullptr;out.gameplay=*gameplay;
    if(!SerializeSimulationReport(out,error))return nullptr;
    error.clear();return report;
}
}
