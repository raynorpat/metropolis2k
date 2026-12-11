#include "sim/SimulationSession.h"
#include "sim/SimulationSchedule.h"
#include "sim/UtilityInitialization.h"
#include "sim/OriginalTables.h"

#include <climits>
#include <limits>
#include <exception>
#include <stdexcept>
#include <utility>

namespace sc2k::sim {
struct SimulationSession::Snapshot
{
    Snapshot(const CityModel& input,const SimulationInputs& inputs)
        : city(input),scratch(inputs.scratch),random(inputs.random),phase22(inputs.phase22),phase24(inputs.phase24)
    {
        if(inputs.phase0){phase0=inputs.phase0->annual;redraw=inputs.phase0->redraw;}
        if(inputs.phase23){
            phase23.emplace();phase23->metrics=inputs.phase23->metrics;
            redraw.dirty=inputs.phase23->runtime.dirty;redraw.shadowMode=inputs.phase23->runtime.shadowMode;
        }
    }
    CityModel city;
    SimulationState state;
    StatisticsScratch scratch;
    Random random;
    std::optional<Phase22Runtime> phase22;
    struct Phase23Storage{std::vector<MarkerSpriteMetrics> metrics;};
    std::optional<Phase23Storage> phase23;
    std::optional<EventSelectionRuntime> phase24;
    std::optional<AnnualMicroRuntime> phase0;
    DirtyRedrawRuntime redraw; // Sole committed native dirty/shadow owner.
};

struct SimulationSession::PendingStep
{
    std::unique_ptr<Snapshot> candidate;
    MilestoneContinuation milestone;
    AdvanceResult result;
    PendingDecision decision;
    std::optional<std::uint32_t> answer;
    std::uint32_t checkpoint=0;
};

namespace {
CalendarSnapshot CalendarOf(const SimulationClock& clock)
{
    return {clock.ElapsedSteps(),clock.Year(),clock.Month(),clock.Phase(),clock.Season()};
}
std::int16_t NativeShort(unsigned value)
{
    const auto raw=static_cast<std::uint16_t>(value);
    return static_cast<std::int16_t>(raw<32768u?int(raw):int(raw)-65536);
}
bool RequiredLayers(const CityModel& city,std::string& error)
{
    const struct {const char* name;bool present;} required[] = {
        {"XTRF",bool(city.xtrf)},{"XPLT",bool(city.xplt)},{"XVAL",bool(city.xval)},{"XCRM",bool(city.xcrm)},
        {"XPLC",bool(city.xplc)},{"XFIR",bool(city.xfir)},{"XPOP",bool(city.xpop)},{"XROG",bool(city.xrog)},
        {"XMIC",bool(city.xmic)},{"XTHG",bool(city.xthg)}};
    for (const auto& layer:required) if (!layer.present) {
        error=std::string("Simulation requires ")+layer.name+"; native absence initialization is unresolved";
        return false;
    }
    return true;
}
}

SimulationSession::SimulationSession():clock_(heartbeat_) {}
SimulationSession::~SimulationSession() = default;

bool SimulationSession::Load(const CityModel& city,const SimulationInputs& inputs,std::string& error)
{
    AvailabilityRefreshEffects ignored;
    return Load(city,inputs,ignored,error);
}
bool SimulationSession::Load(const CityModel& city,const SimulationInputs& inputs,
    AvailabilityRefreshEffects& effects,std::string& error)
{
    const auto validatedClock=SimulationClock::PrepareLoad(city,error);
    if (!validatedClock || !RequiredLayers(city,error)) return false;
    if(inputs.phase0&&inputs.phase23){
        const auto& a=inputs.phase0->redraw;const auto& b=inputs.phase23->runtime;
        if(a.shadowMode!=b.shadowMode||a.dirty.left!=b.dirty.left||a.dirty.top!=b.dirty.top||
           a.dirty.right!=b.dirty.right||a.dirty.bottom!=b.dirty.bottom){
            error="Phase0 and phase23 seeds disagree on shared dirty/shadow owners";return false;
        }
    }
    if (!OriginalGraphMinima() || !OriginalAvailabilityMasks() || !OriginalBuildingSizes() ||
        !OriginalCornerMarkers() || !OriginalZoneBuildingTables() || !OriginalStatisticsTables()) {
        error="Simulation requires verified original table assets";return false;
    }
    auto candidate=std::make_unique<Snapshot>(city,inputs);
    if (!candidate->state.Load(candidate->city,error))return false;
    auto names=neighbourNames_;
    std::array<std::uint16_t,4> kinds;
    for(std::size_t i=0;i<kinds.size();++i)kinds[i]=candidate->state.regionalDemand.neighbours[i].kind;
    if(!InitializeNeighbourNames(kinds,OriginalNeighbourNameResources(),names,error) ||
       !InitializeUtilityState(candidate->city,candidate->state,candidate->scratch,candidate->random,error))return false;
    candidate->state.RecountBuildingTiles(candidate->city);
    // State::Load retains the metadata prefix. The city-open boundary also
    // executes the numeric milestone/group setter after initialization.
    AvailabilityRefreshEffects output;
    if(!RefreshAvailability(candidate->state,OriginalAvailabilityMasks(),output,error))return false;
    committed_=std::move(candidate);
    neighbourNames_=names;
    clock_.CommitLoad(*validatedClock); // Only successful load publishes validated time/pacing.
    calendar_=CalendarOf(clock_);failed_=false;failure_={};pending_.reset();stopped_=false;stopCode_.reset();
    effects=output;
    error.clear();return true;
}

void SimulationSession::Reset()
{
    pending_.reset();committed_.reset();clock_.Reset();calendar_={};failed_=false;failure_={};stopped_=false;stopCode_.reset();
}
const CityModel& SimulationSession::City() const
{
    if (!Ready()) throw std::logic_error("Simulation session is not loaded");
    return committed_->city;
}
const SimulationState& SimulationSession::State() const
{
    if (!Ready()) throw std::logic_error("Simulation session is not loaded");
    return committed_->state;
}
const NeighbourNameRecords& SimulationSession::NeighbourNames() const
{
    if(!Ready())throw std::logic_error("Simulation session is not loaded");
    return neighbourNames_;
}
const StatisticsScratch& SimulationSession::Scratch() const
{
    if (!Ready()) throw std::logic_error("Simulation session is not loaded");
    return committed_->scratch;
}
RandomState SimulationSession::RandomStreams() const
{
    if (!Ready()) throw std::logic_error("Simulation session is not loaded");
    return committed_->random.State();
}

const std::optional<Phase22Runtime>& SimulationSession::Phase22State() const
{
    if(!Ready())throw std::logic_error("Simulation session is not loaded");
    return committed_->phase22;
}
std::optional<Phase23Runtime> SimulationSession::Phase23State() const
{
    if(!Ready())throw std::logic_error("Simulation session is not loaded");
    return committed_->phase23?std::optional<Phase23Runtime>(Phase23Runtime{committed_->redraw.shadowMode,committed_->redraw.dirty}):std::nullopt;
}
std::optional<Phase0Inputs> SimulationSession::Phase0State() const
{
    if(!Ready())throw std::logic_error("Simulation session is not loaded");
    return committed_->phase0?std::optional<Phase0Inputs>(Phase0Inputs{*committed_->phase0,committed_->redraw}):std::nullopt;
}
std::optional<PendingDecision> SimulationSession::PendingChoice() const
{
    return pending_?std::optional<PendingDecision>(pending_->decision):std::nullopt;
}
std::optional<EventSelectionRuntime> SimulationSession::Phase24State() const
{
    if(!Ready())throw std::logic_error("Simulation session is not loaded");
    return committed_->phase24;
}
bool SimulationSession::ResolveDecision(std::uint64_t id,std::uint32_t answer,std::string& error)
{
    if(!pending_||pending_->decision.id!=id||pending_->answer){error="Simulation decision is absent, stale or already answered";return false;}
    pending_->answer=answer;error.clear();return true;
}
AdvanceResult SimulationSession::Publish(std::unique_ptr<Snapshot> candidate,AdvanceResult result)
{
    result.cityChanged=candidate->city.xbld!=committed_->city.xbld||candidate->city.xbit!=committed_->city.xbit||candidate->city.xzon!=committed_->city.xzon||candidate->city.xtxt!=committed_->city.xtxt||
        candidate->city.xtrf!=committed_->city.xtrf||candidate->city.xplt!=committed_->city.xplt||candidate->city.xval!=committed_->city.xval||
        candidate->city.xcrm!=committed_->city.xcrm||candidate->city.xplc!=committed_->city.xplc||candidate->city.xfir!=committed_->city.xfir||
        candidate->city.xpop!=committed_->city.xpop||candidate->city.xrog!=committed_->city.xrog;
    result.calendarChanged=clock_.Month()!=calendar_.month||clock_.Year()!=calendar_.year;
    std::optional<std::int16_t> ending;
    for(unsigned i=0;i<result.phase22Effects.terminal.count;++i)if(result.phase22Effects.terminal.invocations[i].effects.stopsCity)ending=result.phase22Effects.terminal.invocations[i].code;
    result.completed=true;result.status=ending?AdvanceStatus::Stopped:AdvanceStatus::Advanced;result.stopCode=ending;result.decision.reset();
    committed_=std::move(candidate);calendar_=CalendarOf(clock_);stopped_=ending.has_value();stopCode_=ending;
    return result;
}
AdvanceResult SimulationSession::Reject(AdvanceResult result,std::uint32_t checkpoint)
{
    pending_.reset();clock_.RestoreTime(checkpoint);
    result.status=AdvanceStatus::Failed;result.completed=false;result.decision.reset();result.phase22Effects={};result.phase23Effects={};result.phase24Effects={};result.unlockEffects={};result.stopCode.reset();
    result.cityChanged=result.calendarChanged=false;failed_=true;failure_=result;return result;
}

AdvanceResult SimulationSession::TryAdvance()
{
    return TryAdvanceWithEnvironment(nullptr);
}
AdvanceResult SimulationSession::TryAdvance(const SimulationEnvironment& environment)
{
    return TryAdvanceWithEnvironment(&environment);
}
AdvanceResult SimulationSession::TryAdvanceWithEnvironment(const SimulationEnvironment* environment)
{
    if(!Ready())return {};
    if(failed_)return failure_;
    AdvanceResult result;result.step=calendar_.steps;result.phase=calendar_.phase;
    if(stopped_){result.status=AdvanceStatus::Stopped;result.stopCode=stopCode_;return result;}
    if(pending_){
        result=pending_->result;result.decision=pending_->decision;
        if(!pending_->answer){result.status=AdvanceStatus::NeedsDecision;return result;}
        if(clock_.CurrentSpeed()==Speed::Pause){result.status=AdvanceStatus::Paused;return result;}
        const auto checkpoint=pending_->checkpoint;
        try{
            auto& attempt=*pending_;
            if(!ResumeMilestoneProgression(attempt.candidate->city,attempt.candidate->state,attempt.candidate->random,*attempt.answer,attempt.milestone,result.error))return Reject(std::move(result),checkpoint);
            result.phase22Effects.milestone=attempt.milestone.Effects();auto& runtime=*attempt.candidate->phase22;
            result.phase22Effects.terminal=UpdatePhase22Tail(attempt.candidate->state,runtime.scenario,runtime.terminal);
            auto candidate=std::move(attempt.candidate);pending_.reset();return Publish(std::move(candidate),std::move(result));
        }catch(const std::exception& exception){result.error=exception.what();}
        return Reject(std::move(result),checkpoint);
    }
    if(clock_.CurrentSpeed()==Speed::Pause){result.status=AdvanceStatus::Paused;return result;}
    if(clock_.ElapsedSteps()==INT_MAX){result.status=AdvanceStatus::ClockLimit;return result;}
    const auto checkpoint=clock_.ElapsedSteps();
    if(!clock_.TryStep()){result.status=AdvanceStatus::NotDue;return result;}
    result.step=clock_.ElapsedSteps();result.phase=clock_.Phase();result.call=PhaseEntry(result.phase);
    try{
        auto candidate=std::make_unique<Snapshot>(*committed_);
        if(result.phase==22){
            if(!environment)result.error="Simulation phase22 requires an explicit notice environment";
            else if(!candidate->phase22)result.error="Simulation phase22 requires explicit initial runtime owners";
            else{
                auto attempt=std::make_unique<PendingStep>();attempt->candidate=std::move(candidate);attempt->checkpoint=checkpoint;
                if(BeginMilestoneProgression(attempt->candidate->state,environment->notices.insertion,attempt->milestone,result.error)){
                    if(attempt->milestone.Stage()==MilestoneProgressionStage::NeedsDecision){
                        if(nextDecisionId_==std::numeric_limits<std::uint64_t>::max())result.error="Simulation decision identity exhausted";
                        else{
                            attempt->decision={nextDecisionId_++,result.step,DecisionKind::SpecialAreaOffer};attempt->result=result;
                            result.status=AdvanceStatus::NeedsDecision;result.decision=attempt->decision;pending_=std::move(attempt);return result;
                        }
                    }else{
                        result.phase22Effects.milestone=attempt->milestone.Effects();auto& runtime=*attempt->candidate->phase22;
                        result.phase22Effects.terminal=UpdatePhase22Tail(attempt->candidate->state,runtime.scenario,runtime.terminal);
                        return Publish(std::move(attempt->candidate),std::move(result));
                    }
                }
            }
        }else if(result.phase==23){
            if(!environment||!environment->phase23)result.error="Simulation phase23 requires an explicit live view environment";
            else if(!candidate->phase23)result.error="Simulation phase23 requires explicit initial render runtime and metrics";
            else{
                const auto tables=OriginalEntitySpriteTables();
                if(!tables)result.error="Simulation phase23 requires verified original entity tables";
                else{
                    Phase23Runtime view{candidate->redraw.shadowMode,candidate->redraw.dirty};
                    if(UpdatePhase23(candidate->city,candidate->state,candidate->random,view,
                        *environment->phase23,neighbourNames_,*tables,candidate->phase23->metrics,result.phase23Effects,result.error)){
                        candidate->redraw.shadowMode=view.shadowMode;candidate->redraw.dirty=view.dirty;
                        return Publish(std::move(candidate),std::move(result));
                    }
                }
            }
        }else if(result.phase==24){
            if(!environment)result.error="Simulation phase24 requires an explicit notice environment";
            else if(!candidate->phase24)result.error="Simulation phase24 requires explicit initial event coordinates";
            else if(UpdatePhase24(candidate->city,candidate->state,candidate->random,*candidate->phase24,
                static_cast<std::int32_t>(clock_.ElapsedSteps()),OriginalCityAdviceTables(),environment->notices.insertion,
                OriginalEventDivisors(),result.phase24Effects,result.error))
                return Publish(std::move(candidate),std::move(result));
        }else{
            UnlockEffects effects;bool executed;
            if(environment){
                const Phase21Environment context{{NativeShort(static_cast<unsigned>(clock_.CurrentSpeed())),environment->playbackState,
                    NativeShort(clock_.baseYear_),NativeShort(clock_.ElapsedSteps()/300),NativeShort(clock_.Season())},clock_.Month()};
                executed=ExecuteSimulationPhase(result.phase,candidate->city,candidate->state,candidate->scratch,candidate->random,context,environment->notices,effects,result.error);
            }else executed=ExecuteSimulationPhase(result.phase,candidate->city,candidate->state,candidate->scratch,candidate->random,result.error);
            if(executed){result.unlockEffects=effects;return Publish(std::move(candidate),std::move(result));}
        }
    }catch(const std::exception& exception){result.error=exception.what();}
    return Reject(std::move(result),checkpoint);
}
} // namespace sc2k::sim
