#include "sim/SimulationSession.h"
#include "sim/SimulationSchedule.h"
#include "sim/UtilityInitialization.h"
#include "sim/OriginalTables.h"

#include <climits>
#include <exception>
#include <stdexcept>
#include <utility>

namespace sc2k::sim {
struct SimulationSession::Snapshot
{
    Snapshot(const CityModel& input,const SimulationInputs& inputs) : city(input),scratch(inputs.scratch),random(inputs.random) {}
    CityModel city;
    SimulationState state;
    StatisticsScratch scratch;
    Random random;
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

SimulationSession::SimulationSession() = default;
SimulationSession::~SimulationSession() = default;

bool SimulationSession::Load(const CityModel& city,const SimulationInputs& inputs,std::string& error)
{
    AvailabilityRefreshEffects ignored;
    return Load(city,inputs,ignored,error);
}
bool SimulationSession::Load(const CityModel& city,const SimulationInputs& inputs,
    AvailabilityRefreshEffects& effects,std::string& error)
{
    SimulationClock validatedClock;
    if (!validatedClock.Load(city,error) || !RequiredLayers(city,error)) return false;
    if (!OriginalGraphMinima() || !OriginalAvailabilityMasks() || !OriginalBuildingSizes() ||
        !OriginalCornerMarkers() || !OriginalZoneBuildingTables() || !OriginalStatisticsTables()) {
        error="Simulation requires verified original table assets";return false;
    }
    auto candidate=std::make_unique<Snapshot>(city,inputs);
    if (!candidate->state.Load(candidate->city,error) ||
        !InitializeUtilityState(candidate->city,candidate->state,candidate->scratch,candidate->random,error))
        return false;
    candidate->state.RecountBuildingTiles(candidate->city);
    // State::Load retains the metadata prefix. The city-open boundary also
    // executes the numeric milestone/group setter after initialization.
    AvailabilityRefreshEffects output;
    if(!RefreshAvailability(candidate->state,OriginalAvailabilityMasks(),output,error))return false;
    committed_=std::move(candidate);
    clock_=validatedClock; // Successful reload initializes pacing; ticks never assign a clock copy.
    calendar_=CalendarOf(clock_);failed_=false;failure_={};
    effects=output;
    error.clear();return true;
}

void SimulationSession::Reset()
{
    committed_.reset();clock_={};calendar_={};failed_=false;failure_={};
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
    if (!Ready()) return {};
    if (failed_) return failure_;
    AdvanceResult result;
    result.step=calendar_.steps;result.phase=calendar_.phase;
    if (clock_.CurrentSpeed()==Speed::Pause) {result.status=AdvanceStatus::Paused;return result;}
    if (clock_.ElapsedSteps()==INT_MAX) {result.status=AdvanceStatus::ClockLimit;return result;}
    const auto checkpoint=clock_.ElapsedSteps();
    if (!clock_.TryStep()) {result.status=AdvanceStatus::NotDue;return result;}
    result.step=clock_.ElapsedSteps();result.phase=clock_.Phase();result.call=PhaseEntry(result.phase);
    try {
        auto candidate=std::make_unique<Snapshot>(*committed_);
        UnlockEffects effects;
        bool executed;
        if(environment){
            const Phase21Environment context{{NativeShort(static_cast<unsigned>(clock_.CurrentSpeed())),environment->playbackState,
                NativeShort(clock_.baseYear_),NativeShort(clock_.ElapsedSteps()/300),NativeShort(clock_.Season())},clock_.Month()};
            executed=ExecuteSimulationPhase(result.phase,candidate->city,candidate->state,candidate->scratch,candidate->random,
                                            context,environment->notices,effects,result.error);
        }else executed=ExecuteSimulationPhase(result.phase,candidate->city,candidate->state,candidate->scratch,candidate->random,result.error);
        if (executed) {
            result.status=AdvanceStatus::Advanced;
            result.cityChanged=candidate->city.xbld!=committed_->city.xbld || candidate->city.xbit!=committed_->city.xbit || candidate->city.xtrf!=committed_->city.xtrf ||
                candidate->city.xplt!=committed_->city.xplt || candidate->city.xval!=committed_->city.xval ||
                candidate->city.xcrm!=committed_->city.xcrm || candidate->city.xplc!=committed_->city.xplc ||
                candidate->city.xfir!=committed_->city.xfir || candidate->city.xpop!=committed_->city.xpop ||
                candidate->city.xrog!=committed_->city.xrog;
            result.calendarChanged=clock_.Month()!=calendar_.month || clock_.Year()!=calendar_.year;
            result.unlockEffects=effects;
            committed_=std::move(candidate);calendar_=CalendarOf(clock_);
            return result;
        }
    } catch (const std::exception& exception) {
        result.error=exception.what();
    }
    clock_.RestoreTime(checkpoint);
    result.status=AdvanceStatus::Failed;failed_=true;failure_=result;
    return result;
}
} // namespace sc2k::sim
