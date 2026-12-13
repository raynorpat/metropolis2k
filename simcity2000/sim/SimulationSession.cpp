#include "sim/SimulationSession.h"
#include "sim/CitySnapshot.h"
#include "sim/SimulationSchedule.h"
#include "sim/UtilityInitialization.h"
#include "sim/DisasterEffects.h"
#include "sim/Power.h"
#include "sim/Water.h"
#include "sim/OriginalTables.h"
#include "sim/BuildingCatalog.h"
#include "sim/BuildingEdits.h"
#include "sim/EntityTransport.h"
#include "sim/Budget.h"
#include "sim/TerrainEdits.h"
#include "sim/Phase0CallbackDriver.h"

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
        if(inputs.growth){growth=inputs.growth->vehicles;redraw=inputs.growth->redraw;}
        if(inputs.phase23){
            phase23.emplace();phase23->metrics=inputs.phase23->metrics;
            redraw.dirty=inputs.phase23->runtime.dirty;redraw.shadowMode=inputs.phase23->runtime.shadowMode;
        }
    }
    CityModel city;
    bool unmodeledChunks=false;
    SimulationState state;
    StatisticsScratch scratch;
    Random random;
    std::optional<Phase22Runtime> phase22;
    struct Phase23Storage{std::vector<MarkerSpriteMetrics> metrics;};
    std::optional<Phase23Storage> phase23;
    std::optional<EventSelectionRuntime> phase24;
    DisasterRuntime disasters;
    std::optional<AnnualMicroRuntime> phase0;
    std::optional<EntityCreationRuntime> growth;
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
    std::unique_ptr<Phase0Operation> phase0;
    std::unique_ptr<GrowthScanOperation> growth;
    std::optional<PendingGrowthCall> growthCallback;
    std::vector<GrowthTransportScratch> scratchInputs;std::size_t scratchCursor=0;
    std::optional<std::uint8_t> transportRootCost;
    std::optional<RemovalReceiver> repairReturn;
    std::optional<PendingPhase0Call> callback;
    bool callbackResolved=false;
    std::optional<AnnualMicroView> capturedView;
    std::uint64_t operationId=0;
};

namespace {
bool SameRectangle(const MarkerRectangle& a,const MarkerRectangle& b)
{
    return a.left==b.left&&a.top==b.top&&a.right==b.right&&a.bottom==b.bottom;
}
bool SameRedraw(const DirtyRedrawRuntime& a,const DirtyRedrawRuntime& b)
{
    return SameRectangle(a.dirty,b.dirty)&&SameRectangle(a.traversalClip,b.traversalClip)&&
        SameRectangle(a.rasterClip,b.rasterClip)&&a.shadowMode==b.shadowMode&&a.redrawWord==b.redrawWord&&
        a.diagonalBounds==b.diagonalBounds&&a.bufferBound==b.bufferBound;
}
CalendarSnapshot CalendarOf(const SimulationClock& clock)
{
    return {clock.ElapsedSteps(),clock.Year(),clock.Month(),clock.Phase(),clock.Season()};
}
std::int16_t NativeShort(unsigned value)
{
    const auto raw=static_cast<std::uint16_t>(value);
    return static_cast<std::int16_t>(raw<32768u?int(raw):int(raw)-65536);
}
std::size_t ModeledChunks(const CityModel& c)
{
    return 6 + bool(c.cnam) + bool(c.xund) + bool(c.xtxt) + bool(c.xlab) + bool(c.xmic) +
        bool(c.xthg) + bool(c.xtrf) + bool(c.xplt) + bool(c.xval) + bool(c.xcrm) +
        bool(c.xplc) + bool(c.xfir) + bool(c.xpop) + bool(c.xrog) + bool(c.xgrp);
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
    if(inputs.growth&&inputs.phase0&&!SameRedraw(inputs.growth->redraw,inputs.phase0->redraw)){
        error="Growth and phase0 seeds disagree on the shared redraw owner";return false;
    }
    if(inputs.growth&&inputs.phase23){
        const auto& a=inputs.growth->redraw;const auto& b=inputs.phase23->runtime;
        if(a.shadowMode!=b.shadowMode||!SameRectangle(a.dirty,b.dirty)){
            error="Growth and phase23 seeds disagree on shared dirty/shadow owners";return false;
        }
    }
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
    // Check before initialization can materialize an absent optional plane.
    candidate->unmodeledChunks=city.chunkCount && city.chunkCount!=ModeledChunks(city);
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
    if (candidate->state.controls.mode==2)
        RestoreDispatch(candidate->city,candidate->state,candidate->disasters);
    auto lifetime=std::make_shared<const char>(0);
    committed_=std::move(candidate);lifetime_=std::move(lifetime);
    neighbourNames_=names;
    heartbeat_.appMode=committed_->state.controls.mode;
    heartbeat_.trialParity=0;
    clock_.CommitLoad(*validatedClock); // Only successful load publishes validated time/pacing.
    calendar_=CalendarOf(clock_);failed_=false;failure_={};pending_.reset();stopped_=false;stopCode_.reset();
    effects=output;
    error.clear();NotifyCallbackDriver();return true;
}

void SimulationSession::Reset()
{
    pending_.reset();committed_.reset();lifetime_.reset();clock_.Reset();calendar_={};failed_=false;failure_={};stopped_=false;stopCode_.reset();
    NotifyCallbackDriver();
}
std::optional<EditStatus> SimulationSession::EditRefusal() const
{
    if (!Ready()) return EditStatus::NotLoaded;
    if (pending_ || (callbackDriver_ && callbackDriver_->Busy())) return EditStatus::Busy;
    if (failed_ || stopped_) return EditStatus::Stopped;
    return std::nullopt;
}

bool SimulationSession::ToggleOption(CityOption option)
{
    if (EditRefusal() || (!State().controls.mode && option!=CityOption::Extra)) return false;
    auto& settings=committed_->state.settings;
    switch (option) {
    case CityOption::AutoBudget: settings.automaticBudget=!settings.automaticBudget; break;
    case CityOption::AutoGoto: settings.autoGoto=!settings.autoGoto; break;
    case CityOption::Subscription: settings.newspaperSubscription=!settings.newspaperSubscription; break;
    case CityOption::Extra: settings.newspaperExtra=!settings.newspaperExtra; break;
    }
    return true;
}

bool SimulationSession::ApplyDebugAction(DebugAction action)
{
    if (EditRefusal() || !committed_->phase24) return false;
    auto& live=*committed_;
    auto& state=live.state;
    if (action==DebugAction::Funds || action==DebugAction::Gifts) {
        if (action==DebugAction::Gifts) {
            auto candidate=std::make_unique<SimulationState>(state);
            candidate->availability.years.fill(0);
            candidate->controls.milestoneIndex=6;
            AvailabilityRefreshEffects effects;
            std::string error;
            if (!RefreshAvailability(*candidate,OriginalAvailabilityMasks(),effects,error)) return false;
            for (int i=0;i<5;++i) SetAvailabilityFeature(*candidate,i,1);
            state=std::move(*candidate);
        }
        state.treasury=static_cast<std::int32_t>(static_cast<std::uint32_t>(state.treasury)+500000u);
    } else if (action==DebugAction::Graphs) {
        // 0040E2EB uses only the first 12 samples to cap all 52.
        auto maxima=OriginalGraphMinima();
        if (!maxima) return false;
        for (unsigned i=0;i<state.graphHistory.size();++i) {
            auto& peak=(*maxima)[i];
            auto& series=state.graphHistory[i];
            for (int j=0;j<12;++j) if (series[j]>peak) peak=series[j];
            for (auto& sample:series) if (sample>peak) sample=peak;
        }
        for (int i=1;i<4;++i) (*maxima)[i]=(*maxima)[0];
        state.graphMaxima=*maxima;
    } else {
        constexpr unsigned short types[]={13,11,4,12,9,10,14};
        const auto index=unsigned(action)-unsigned(DebugAction::Riots);
        if (index>=7) return false;
        const auto type=types[index];
        auto& point=*live.phase24;
        if (type==9 || type==10) point={};
        else if (type==11 || type==14) {
            point.y=1+live.random.Crt()%126;
            point.x=1+live.random.Crt()%126;
        } else point={state.viewport.centreX,state.viewport.centreY};
        live.disasters.fireCentre.reset();
        state.events.pending=type;
    }
    return true;
}

bool SimulationSession::QueueDemoEvent(std::string& error)
{
    if (EditRefusal() || !committed_->phase24) {
        error="Demo event requires an idle city with an event location.";
        return false;
    }
    auto& live=*committed_;
    EventSelectionEffects effects;
    if (!GenerateDemoEvent(live.city,live.state,live.random,*live.phase24,effects,error))
        return false;
    live.disasters.fireCentre.reset();
    return true;
}

bool SimulationSession::RequestDisaster(Disaster kind,EventSelectionRuntime centre)
{
    if (EditRefusal() || !committed_->phase24) return false;
    auto& live=*committed_;
    if (!QueueDisaster(live.state,live.random,*live.phase24,kind,centre)) return false;
    live.disasters.fireCentre=kind==Disaster::Fire ? std::optional{centre} : std::nullopt;
    return true;
}

bool SimulationSession::ToggleDisasters()
{
    if (EditRefusal()) return false;
    auto& flag=committed_->state.settings.eventSuppression;
    flag=!flag;
    return true;
}

const DisasterRuntime& SimulationSession::Disasters() const
{
    return committed_->disasters;
}

SimulationSession::EmergencyStep SimulationSession::AdvanceEmergency(
    std::uint32_t milliseconds,bool afterTick,std::string& error)
{
    if (EditRefusal() || !committed_->phase24 || CurrentSpeed()==Speed::Pause)
        return EmergencyStep::Idle;
    const bool active=State().controls.mode==2;
    if (!active && (!afterTick || !State().events.pending)) return EmergencyStep::Idle;
    const bool scan=afterTick || heartbeat_.pending!=0;
    auto schedule=committed_->disasters;
    const bool motion=active && HasDisasterMotion(City()) && DisasterMotionDue(schedule,milliseconds);
    if (!scan && !motion) return EmergencyStep::Idle;

    auto next=std::make_unique<Snapshot>(*committed_);
    auto& state=next->state;
    auto& runtime=next->disasters;
    runtime.nextMotion=schedule.nextMotion;
    auto& location=*next->phase24;
    const bool launch=scan && state.events.pending &&
        RouteDisaster(next->city,state,next->random,location,runtime);
    if (!active && !launch) {
        committed_=std::move(next); // A failed search still consumes the request and random draws.
        return EmergencyStep::Idle;
    }
    const auto raise=[&](int x,int y) {
        // A declined terrain operation must leave no partial smoothing.
        auto edit=std::make_unique<Snapshot>(*next);
        const std::vector<MarkerSpriteMetrics> empty;
        const auto result=ApplyTerrainEdit(edit->city,edit->state,edit->random,edit->redraw,
            neighbourNames_,edit->phase23 ? edit->phase23->metrics : empty,{EditTool::Raise,x,y});
        if (result.status!=EditStatus::Committed) return false;
        next->city=std::move(edit->city);
        state=std::move(edit->state);
        next->random=edit->random;
        next->redraw=std::move(edit->redraw);
        return true;
    };
    if (!UpdateDisasterEffects(next->city,state,next->random,location,runtime,
            launch,motion,scan,error,raise)) return EmergencyStep::Failed;

    const bool finished=state.controls.mode==1;
    if (finished) {
        // Only refresh the networks. Opening a city would reset unrelated counters.
        const auto power=RebuildPower(next->city,state,next->random,error);
        if (!power) return EmergencyStep::Failed;
        const auto water=RebuildWater(next->city,state);
        state.utilities->powerCapacity=power->unboostedCapacity;
        state.utilities->powerMetric=power->loadMetricPercent;
        state.utilities->waterSupply=water.rawSupply;
        state.utilities->waterMetric=water.nativeMetric;
        state.feedback.waterCapacityPredicate=water.capacityPredicate;
        constexpr std::int16_t notices[]={0,22,23,35,32,24,27,26,28,29,30,31,22,35,23,33,34,25,24};
        const auto type=state.events.last;
        if (type && type<19 && !InsertNotice(state.messages,{OriginalNoticePriorities(),0,0},
                notices[type],0,error)) return EmergencyStep::Failed;
    }
    heartbeat_.appMode=state.controls.mode;
    if (launch && !active && !finished) runtime.nextMotion=milliseconds+30;
    if (launch && CurrentSpeed()==Speed::Swallow) clock_.SetSpeed(Speed::Cheetah);
    if (scan) heartbeat_.pending=0;
    committed_=std::move(next);
    return finished ? EmergencyStep::Finished : EmergencyStep::Advanced;
}

DispatchStatus SimulationSession::Dispatch(unsigned service,int x,int y)
{
    if (EditRefusal()) return DispatchStatus::Busy;
    return DispatchUnit(committed_->city,committed_->disasters,service,x,y);
}

bool SimulationSession::SelectPublication(unsigned index)
{
    if (EditRefusal() || index>=PublicationCount(State())) return false;
    committed_->state.settings.newspaperSelection=static_cast<std::uint16_t>(index);
    return true;
}

// 0043FF74 / 00440102. Sign slots are separate from XMIC facility tags.
bool SimulationSession::CommitLabel(int x,int y,unsigned expected,const std::string& name,int team)
{
    const auto tile=TileIndex(x,y);
    if (EditRefusal() || !tile || !City().xtxt || name.size()>24 ||
        name.find('\0')!=std::string::npos || expected>200 ||
        (*City().xtxt)[*tile]!=expected) return false;
    auto& labels=committed_->state.labels;
    auto& city=committed_->city;
    unsigned slot=expected;
    if (!slot) {
        if (name.empty()) return true;
        for (slot=1;slot<=50 && labels[slot][0];++slot) {}
        if (slot>50) return false;
    }
    if (slot>50) {
        if (!city.xmic || !(*city.xmic)[(slot-51)*8]) return false;
        if (team>=0) {
            auto* record=city.xmic->data()+(slot-51)*8;
            if (record[0]!=0xd7 || team>4) return false;
            if (committed_->state.feedback.sectorMask & (1u<<team)) return false;
            committed_->state.feedback.sectorMask|=std::uint16_t(1u<<team);
            slot=251+team;
            record[4]=record[6]=0;
            record[5]=std::uint8_t(team);
            record[7]=std::uint8_t(slot);
        }
    } else {
        if (team>=0) return false;
        (*city.xtxt)[*tile]=name.empty()?0:std::uint8_t(slot);
    }
    labels[slot].fill(0);
    std::copy(name.begin(),name.end(),labels[slot].begin());
    return true;
}

std::uint32_t SimulationSession::SelectBudgetMusic()
{
    // 00463C4E consumes a feedback draw even when music is muted or the user cancels.
    return EditRefusal() ? 0 : BudgetMusic(committed_->random);
}

bool SimulationSession::CommitBudget(const BudgetDraft& budget)
{
    return !EditRefusal() && budget.Apply(committed_->state);
}

EditResult SimulationSession::CommitFacility(FacilitySite site)
{
    if (const auto refusal=EditRefusal()) return {*refusal};
    if (!TileIndex(site.x,site.y)) return {EditStatus::InvalidTile};
    const auto* spec=FacilityOption(State(),site.kind);
    if (!spec) return {EditStatus::Blocked};
    if (spec->cost>State().treasury) return {EditStatus::InsufficientFunds};
    auto next=std::make_unique<Snapshot>(*committed_);
    const auto placement=PlaceFacility(next->city,next->state,next->random,site,calendar_.year,
        next->phase0 && next->phase0->locale=="aus");
    if (placement!=FacilityPlacement::Placed) {
        // 0043391C consumes the feedback draw even on a neighborhood veto.
        if (placement==FacilityPlacement::Opposed) committed_->random=next->random;
        return {EditStatus::Blocked};
    }
    next->state.treasury-=spec->cost;
    std::string error;
    if (next->state.census.population<50000) {
        const auto flags=next->city.xbit[site.x*128+site.y];
        if (((flags&0x80) && !ExecuteSimulationPhase(1,next->city,next->state,next->scratch,next->random,error)) ||
            (site.kind!=FacilityKind::Hydro && (flags&0x20) &&
             !ExecuteSimulationPhase(20,next->city,next->state,next->scratch,next->random,error)))
            return {EditStatus::Blocked};
    }
    if (spec->group==5 && spec->choice<4)
        SetAvailabilityFeature(next->state,short(spec->choice),0);
    if (site.kind==FacilityKind::RailDepot && next->growth) {
        const auto tables=OriginalEntityTransportTables();
        if (!CreateTrainNear(next->city,*next->growth,next->random,short(site.x),short(site.y),
                tables ? &*tables : nullptr,error)) return {EditStatus::Blocked};
    }
    committed_=std::move(next);
    return {EditStatus::Committed,spec->cost};
}

EditResult SimulationSession::CommitTransport(TransportDrag drag)
{
    if (const auto refusal=EditRefusal()) return {*refusal};
    if (!TileIndex(drag.x,drag.y) || !TileIndex(drag.endX,drag.endY)) return {EditStatus::InvalidTile};
    const auto route=PlanTransport(City(),State(),drag);
    if (!route) return {EditStatus::Blocked};
    if (route->charge>State().treasury) return {EditStatus::InsufficientFunds};
    auto next=std::make_unique<Snapshot>(*committed_);
    if (!WriteTransport(next->city,next->state,drag.tool,*route)) return {EditStatus::Blocked};
    next->state.treasury-=route->charge;
    // 00432A85 refreshes only the purchased network below 50,000.
    if (next->state.census.population<50000 &&
        (drag.tool==TransportTool::PowerLine || drag.tool==TransportTool::Pipe)) {
        std::string error;
        if (!ExecuteSimulationPhase(drag.tool==TransportTool::PowerLine ? 1 : 20,
                next->city,next->state,next->scratch,next->random,error)) return {EditStatus::Blocked};
    }
    committed_=std::move(next);
    return {EditStatus::Committed,route->charge};
}

EditResult SimulationSession::CommitZone(ZoneDrag drag)
{
    if (const auto refusal=EditRefusal()) return {*refusal};
    if (!TileIndex(drag.x,drag.y) || !TileIndex(drag.endX,drag.endY)) return {EditStatus::InvalidTile};
    const auto price=ZonePrice(City(),drag);
    if (!price) return {EditStatus::Blocked};
    // Group 8's second choice is unlocked by the airport invention.
    if (drag.zone==8 && !(State().availability.masks[8]&2)) return {EditStatus::Blocked};
    if (!*price) return {EditStatus::Unchanged};
    if (*price>State().treasury) return {EditStatus::InsufficientFunds};
    auto next=std::make_unique<Snapshot>(*committed_);
    if (!WriteZone(next->city,next->state,drag)) return {EditStatus::Blocked};
    next->state.treasury-=*price;
    committed_=std::move(next);
    return {EditStatus::Committed,*price};
}

EditResult SimulationSession::CommitEdit(EditRequest request)
{
    if (const auto refusal=EditRefusal()) return {*refusal};
    if (request.cancelled) return {EditStatus::Cancelled};
    const auto index = TileIndex(request.x,request.y);
    if (!index) return {EditStatus::InvalidTile};

    if (request.underground && request.tool!=EditTool::Clear) return {EditStatus::Blocked};
    if (request.tool != EditTool::Trees) {
        auto next = std::make_unique<Snapshot>(*committed_);
        const std::vector<MarkerSpriteMetrics> empty;
        const auto result = ApplyTerrainEdit(next->city,next->state,next->random,next->redraw,
            neighbourNames_,next->phase23 ? next->phase23->metrics : empty,request);
        if (result.status == EditStatus::Committed) committed_ = std::move(next);
        return result;
    }
    // 00435900 checks signed funds for each sample before invoking 00433378.
    constexpr int charge = 3; // 004C3BA8[0]
    if (State().treasury < charge) return {EditStatus::InsufficientFunds};
    const auto old = City().xbld[*index];
    const auto terrain = City().xter[*index];
    if ((City().xbit[*index] & 4) || old == 5 || old > 12 || terrain == 0x2e || terrain == 0x3e)
        return {EditStatus::Blocked};

    auto next = std::make_unique<Snapshot>(*committed_);
    const int tree = old < 6 ? 6 + (next->random.Crt() & 1) :
                     old < 11 ? old + 1 : 11 + (next->random.Crt() & 1);
    std::string error;
    if (!ReplaceBuildingTile(next->city,next->state,static_cast<std::int16_t>(request.x),
            static_cast<std::int16_t>(request.y),static_cast<std::int16_t>(tree),error))
        return {EditStatus::Blocked};
    next->state.treasury -= charge;
    committed_ = std::move(next);
    return {EditStatus::Committed,charge};
}

std::unique_ptr<CityModel> SimulationSession::CaptureCity(std::string& error) const
{
    if (const auto refusal=EditRefusal()) {
        error=*refusal==EditStatus::NotLoaded ? "No city is loaded" :
              *refusal==EditStatus::Busy ? "Finish the pending simulation action before saving" :
              "Cannot save a stopped simulation";
        return {};
    }
    const auto& live=*committed_;
    if (live.phase22 && live.phase22->terminal.scenarioActive) {
        error="Cannot save active scenario objectives in a city file";
        return {};
    }
    if (live.unmodeledChunks) {
        error="The source contains additional or duplicate chunks that cannot be saved safely";
        return {};
    }
    if (live.state.controls.mode==2 || live.state.events.active || live.state.events.pending) {
        error="Wait for the pending or active emergency to finish before saving";
        return {};
    }
    auto city=std::make_unique<CityModel>(live.city);
    // Base year is immutable. The live clock owns elapsed time and speed.
    if (!StoreCityFields(*city,live.state,calendar_.steps,static_cast<unsigned>(CurrentSpeed()),error))
        return {};
    if (!SimulationClock::PrepareLoad(*city,error)) return {};
    city->chunkCount=ModeledChunks(*city);
    error.clear();
    return city;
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
std::optional<GrowthInputs> SimulationSession::GrowthState() const
{
    if(!Ready())throw std::logic_error("Simulation session is not loaded");
    return committed_->growth?std::optional<GrowthInputs>(GrowthInputs{*committed_->growth,committed_->redraw}):std::nullopt;
}
std::optional<Phase0Inputs> SimulationSession::Phase0State() const
{
    if(!Ready())throw std::logic_error("Simulation session is not loaded");
    return committed_->phase0?std::optional<Phase0Inputs>(Phase0Inputs{*committed_->phase0,committed_->redraw}):std::nullopt;
}
std::optional<PendingDecision> SimulationSession::PendingChoice() const
{
    return pending_&&!pending_->phase0&&!pending_->growth?std::optional<PendingDecision>(pending_->decision):std::nullopt;
}
std::optional<EventSelectionRuntime> SimulationSession::Phase24State() const
{
    if(!Ready())throw std::logic_error("Simulation session is not loaded");
    return committed_->phase24;
}
bool SimulationSession::ResolveDecision(std::uint64_t id,std::uint32_t answer,std::string& error)
{
    if(!pending_||pending_->phase0||pending_->growth||pending_->decision.id!=id||pending_->answer){error="Simulation decision is absent, stale or already answered";return false;}
    pending_->answer=answer;error.clear();return true;
}
AdvanceResult SimulationSession::Publish(std::unique_ptr<Snapshot> candidate,AdvanceResult result)
{
    const auto& before = committed_->city;
    const auto& after = candidate->city;
    result.mapChanged = before.altm != after.altm || before.xter != after.xter ||
        before.xbld != after.xbld || before.xzon != after.xzon || before.xbit != after.xbit ||
        before.xund != after.xund;
    result.statisticsChanged = before.xtrf != after.xtrf || before.xplt != after.xplt ||
        before.xval != after.xval || before.xcrm != after.xcrm || before.xplc != after.xplc ||
        before.xfir != after.xfir || before.xpop != after.xpop || before.xrog != after.xrog;
    result.cityChanged=candidate->city.xbld!=committed_->city.xbld||candidate->city.xbit!=committed_->city.xbit||candidate->city.xzon!=committed_->city.xzon||candidate->city.xtxt!=committed_->city.xtxt||
        candidate->city.xmic!=committed_->city.xmic||candidate->city.xthg!=committed_->city.xthg||candidate->city.altm!=committed_->city.altm||candidate->city.xter!=committed_->city.xter||candidate->city.xund!=committed_->city.xund||
        result.statisticsChanged||
        candidate->city.misc!=committed_->city.misc||candidate->city.cnam!=committed_->city.cnam||candidate->city.xlab!=committed_->city.xlab||
        candidate->city.xgrp!=committed_->city.xgrp||candidate->city.name!=committed_->city.name||candidate->city.chunkCount!=committed_->city.chunkCount;
    result.calendarChanged=clock_.Month()!=calendar_.month||clock_.Year()!=calendar_.year;
    std::optional<std::int16_t> ending;
    for(unsigned i=0;i<result.phase22Effects.terminal.count;++i)if(result.phase22Effects.terminal.invocations[i].effects.stopsCity)ending=result.phase22Effects.terminal.invocations[i].code;
    result.completed=true;result.status=ending?AdvanceStatus::Stopped:AdvanceStatus::Advanced;result.stopCode=ending;result.decision.reset();result.callback.reset();result.growthCallback.reset();
    committed_=std::move(candidate);calendar_=CalendarOf(clock_);stopped_=ending.has_value();stopCode_=ending;NotifyCallbackDriver();
    return result;
}
AdvanceResult SimulationSession::Reject(AdvanceResult result,std::uint32_t checkpoint)
{
    pending_.reset();clock_.RestoreTime(checkpoint);
    result.status=AdvanceStatus::Failed;result.completed=false;result.decision.reset();result.callback.reset();result.growthCallback.reset();result.growthEffects={};result.phase0Effects={};result.phase22Effects={};result.phase23Effects={};result.phase24Effects={};result.unlockEffects={};result.stopCode.reset();
    result.cityChanged=result.calendarChanged=false;failed_=true;failure_=result;NotifyCallbackDriver();return result;
}

AdvanceResult SimulationSession::TryAdvance()
{
    return TryAdvanceWithEnvironment(nullptr);
}
std::optional<PendingPhase0Call> SimulationSession::PendingPhase0Callback()const
{
    return pending_&&pending_->phase0&&!pending_->callbackResolved?pending_->callback:std::nullopt;
}
std::optional<std::uint64_t> SimulationSession::PendingPhase0OperationId()const
{
    return pending_&&pending_->phase0&&pending_->operationId?std::optional<std::uint64_t>(pending_->operationId):std::nullopt;
}
void SimulationSession::NotifyCallbackDriver(){if(callbackDriver_)callbackDriver_->Synchronize();}
bool SimulationSession::CancelCallbackOperation(std::uint64_t id,const std::string& reason)
{
    if(PendingPhase0OperationId()!=id&&PendingGrowthOperationId()!=id)return false;
    auto result=pending_->result;const auto checkpoint=pending_->checkpoint;result.error=reason;
    Reject(std::move(result),checkpoint);return true;
}
bool SimulationSession::ClaimCallback(std::uint64_t id,std::string& error)
{
    if(!pending_||!pending_->callback||pending_->callback->id!=id||pending_->callbackResolved||pending_->callback->claimed){error="Callback is absent, stale or already claimed";return false;}
    pending_->callback->claimed=true;error.clear();return true;
}
Phase0Operation& SimulationSession::RequireCallback(std::uint64_t id,bool writable)const
{
    if(!pending_||!pending_->phase0||!pending_->callback||pending_->callback->id!=id||
       pending_->callbackResolved||!pending_->callback->claimed)throw std::logic_error("Callback candidate requires a claimed unresolved identity");
    const auto kind=pending_->callback->kind;
    if(writable&&(kind==Phase0CallbackKind::PlantEntry||kind==Phase0CallbackKind::PlantTail||kind==Phase0CallbackKind::PlantNested))
        throw std::logic_error("Computed graphics effects allow read-only candidate access");
    return *pending_->phase0;
}
bool SimulationSession::ResolveCallback(std::uint64_t id,std::string& error)
{
    try{RequireCallback(id,false);}catch(const std::logic_error& e){error=e.what();return false;}
    pending_->callbackResolved=true;error.clear();return true;
}
bool SimulationSession::FailCallback(std::uint64_t id,const std::string& reason,std::string& error)
{
    try{RequireCallback(id,false);}catch(const std::logic_error& e){error=e.what();return false;}
    auto result=pending_->result;const auto checkpoint=pending_->checkpoint;
    result.error=reason.empty()?"Phase0 callback failed":reason;Reject(std::move(result),checkpoint);error.clear();return true;
}
CityModel& SimulationSession::CallbackCity(std::uint64_t id){return RequireCallback(id,true).City();}
const CityModel& SimulationSession::CallbackCity(std::uint64_t id)const{return std::as_const(RequireCallback(id,false)).City();}
SimulationState& SimulationSession::CallbackState(std::uint64_t id){return RequireCallback(id,true).State();}
const SimulationState& SimulationSession::CallbackState(std::uint64_t id)const{return std::as_const(RequireCallback(id,false)).State();}
Random& SimulationSession::CallbackStreams(std::uint64_t id){return RequireCallback(id,true).Streams();}
const Random& SimulationSession::CallbackStreams(std::uint64_t id)const{return std::as_const(RequireCallback(id,false)).Streams();}
AnnualMicroRuntime& SimulationSession::CallbackAnnualRuntime(std::uint64_t id){return RequireCallback(id,true).AnnualRuntime();}
const AnnualMicroRuntime& SimulationSession::CallbackAnnualRuntime(std::uint64_t id)const{return std::as_const(RequireCallback(id,false)).AnnualRuntime();}
DirtyRedrawRuntime& SimulationSession::CallbackRedraw(std::uint64_t id){return RequireCallback(id,true).Redraw();}
const DirtyRedrawRuntime& SimulationSession::CallbackRedraw(std::uint64_t id)const{return std::as_const(RequireCallback(id,false)).Redraw();}
std::int16_t& SimulationSession::CallbackMonth(std::uint64_t id){return RequireCallback(id,true).Month();}
const std::int16_t& SimulationSession::CallbackMonth(std::uint64_t id)const{return std::as_const(RequireCallback(id,false)).Month();}
std::int32_t& SimulationSession::CallbackSteps(std::uint64_t id){return RequireCallback(id,true).Steps();}
const std::int32_t& SimulationSession::CallbackSteps(std::uint64_t id)const{return std::as_const(RequireCallback(id,false)).Steps();}

std::optional<PendingGrowthCall> SimulationSession::PendingGrowthCallback()const
{return pending_&&pending_->growth&&!pending_->callbackResolved?pending_->growthCallback:std::nullopt;}
std::optional<std::uint64_t> SimulationSession::PendingGrowthOperationId()const
{return pending_&&pending_->growth?std::optional<std::uint64_t>(pending_->operationId):std::nullopt;}
GrowthScanOperation& SimulationSession::RequireGrowthCallback(std::uint64_t id,bool writable)const
{
    if(!pending_||!pending_->growth||!pending_->growthCallback||pending_->growthCallback->id!=id||pending_->callbackResolved||!pending_->growthCallback->claimed)
        throw std::logic_error("Growth candidate requires a claimed unresolved callback");
    const auto kind=pending_->growthCallback->kind;
    if(writable&&kind!=GrowthCallbackKind::Center&&kind!=GrowthCallbackKind::Present&&kind!=GrowthCallbackKind::Wait&&kind!=GrowthCallbackKind::Frontend)
        throw std::logic_error("Computed growth effects allow read-only candidate access");
    return *pending_->growth;
}
bool SimulationSession::ClaimGrowthCallback(std::uint64_t id,std::string& error)
{
    if(!pending_||!pending_->growthCallback||pending_->growthCallback->id!=id||pending_->callbackResolved||pending_->growthCallback->claimed){error="Growth callback is absent, stale or already claimed";return false;}
    pending_->growthCallback->claimed=true;error.clear();return true;
}
bool SimulationSession::ResolveGrowthCallback(std::uint64_t id,std::string& error)
{try{RequireGrowthCallback(id,false);}catch(const std::logic_error& e){error=e.what();return false;}pending_->callbackResolved=true;error.clear();return true;}
bool SimulationSession::FailGrowthCallback(std::uint64_t id,const std::string& reason,std::string& error)
{
    try{RequireGrowthCallback(id,false);}catch(const std::logic_error& e){error=e.what();return false;}
    auto result=pending_->result;const auto checkpoint=pending_->checkpoint;result.error=reason.empty()?"Growth callback failed":reason;Reject(std::move(result),checkpoint);error.clear();return true;
}
#define GROWTH_VIEW(Type,Name,Member) Type& SimulationSession::GrowthCallback##Name(std::uint64_t id){return RequireGrowthCallback(id,true).Member();} const Type& SimulationSession::GrowthCallback##Name(std::uint64_t id)const{return std::as_const(RequireGrowthCallback(id,false)).Member();}
GROWTH_VIEW(CityModel,City,City)
GROWTH_VIEW(SimulationState,State,State)
GROWTH_VIEW(Random,Streams,Streams)
GROWTH_VIEW(DirtyRedrawRuntime,Redraw,Runtime)
GROWTH_VIEW(EntityCreationRuntime,Vehicles,Vehicles)
#undef GROWTH_VIEW
bool SimulationSession::RepairGrowthUnderground(std::uint64_t id,const std::array<std::uint8_t,kTileCount>& values,std::string& error)
{
    try{auto& work=RequireGrowthCallback(id,false);if(pending_->growthCallback->kind!=GrowthCallbackKind::Repair){error="Growth underground repair is not pending";return false;}if(std::as_const(work).City().xund){error="Growth underground repair is already supplied";return false;}work.City().xund=values;}
    catch(const std::logic_error& e){error=e.what();return false;}error.clear();return true;
}
bool SimulationSession::AppendGrowthScratch(std::uint64_t id,const std::vector<GrowthTransportScratch>& values,std::string& error)
{
    try{RequireGrowthCallback(id,true);}catch(const std::logic_error& e){error=e.what();return false;}
    if(!values.empty()&&pending_->transportRootCost.has_value()){error="Growth scratch sequence conflicts with captured constant root cost policy";return false;}
    pending_->scratchInputs.insert(pending_->scratchInputs.end(),values.begin(),values.end());error.clear();return true;
}

AdvanceResult SimulationSession::ContinueGrowth(const SimulationEnvironment* environment)
{
    auto result=pending_->result;const auto checkpoint=pending_->checkpoint;
    const auto fail=[&](const std::string& error){result.error=error;return Reject(std::move(result),checkpoint);};
    try{
        auto& attempt=*pending_;auto& work=*attempt.growth;std::string error;
        const auto suspend=[&](PendingGrowthCall call){
            if(nextCallbackId_==std::numeric_limits<std::uint64_t>::max())throw std::runtime_error("Growth callback identity exhausted");
            call.id=nextCallbackId_++;call.operationId=attempt.operationId;call.step=result.step;call.invocation=work.MaintenanceInvocation();
            if(!call.location)call.location=work.Current();call.receiver=work.Context().receiver;
            if(const auto* maintenance=work.Maintenance();maintenance&&maintenance->Removal()){
                call.receiver=*maintenance->RemovalView();call.removalCallId=maintenance->RemovalCallId();call.removalDepth=maintenance->RemovalDepth();
            }
            attempt.growthCallback=std::move(call);attempt.callbackResolved=false;NotifyCallbackDriver();
            auto output=result;output.status=AdvanceStatus::NeedsCallback;output.growthCallback=attempt.growthCallback;return output;
        };
        if(attempt.growthCallback&&!attempt.callbackResolved){result.status=AdvanceStatus::NeedsCallback;result.growthCallback=attempt.growthCallback;return result;}
        const auto* live=environment&&environment->growth?&*environment->growth:nullptr;
        if(!live)return fail("Growth continuation requires current live inputs");
        const auto receiverSnapshot=[&](RemovalReceiver receiver)->const Phase0RemovalInput*{
            const Phase0RemovalInput* found=nullptr;
            for(const auto& value:live->removalReceivers)if(value.receiverToken==receiver.receiverToken){if(found){error="Growth removal receiver snapshot is ambiguous";return nullptr;}found=&value;}
            if(!found)error="Growth removal snapshot does not describe the captured receiver";
            else if(found->mainReceiver!=receiver.mainReceiver){error="Growth removal receiver kind changed";return nullptr;}
            return found;
        };
        bool recoverableNested=false;
        const auto finishNested=[&](RemovalReceiver receiver){
            const auto* snapshot=receiverSnapshot(receiver);if(!snapshot)return false;
            const auto terrain=OriginalTerrainReconstructionTables();if(!terrain){error="Growth nested terrain rules unavailable";return false;}
            const bool finished=work.FinishNestedRemoval(receiver,snapshot->environment,*terrain,error);
            recoverableNested=!finished&&work.Maintenance()&&work.Maintenance()->Removal()&&work.Maintenance()->Removal()->Stage()==RemovalStage::ChildReturnPending&&!std::as_const(work).City().xund;
            return finished;
        };
        if(attempt.growthCallback){
            const auto kind=attempt.growthCallback->kind;bool resumed=false;
            switch(kind){
            case GrowthCallbackKind::Center:resumed=work.ResumeAfterCenter(error);break;
            case GrowthCallbackKind::TileEffects:resumed=work.ResumeAfterTileEffects(error);break;
            case GrowthCallbackKind::Entry:case GrowthCallbackKind::Nested:resumed=true;break;
            case GrowthCallbackKind::Present:resumed=work.ResumeAfterPresent(error);break;
            case GrowthCallbackKind::Wait:resumed=work.ResumeAfterWait(error);break;
            case GrowthCallbackKind::Frontend:resumed=work.ResumeAfterFrontend(error);break;
            case GrowthCallbackKind::Repair:resumed=finishNested(*attempt.repairReturn);break;
            case GrowthCallbackKind::Tail:
                if(work.Maintenance()->RemovalDepth()>1){attempt.repairReturn=work.Maintenance()->RemovalReturnView();resumed=finishNested(*attempt.repairReturn);}else resumed=work.FinishRemoval(error);break;
            }
            if(!resumed){
                if(recoverableNested){PendingGrowthCall call;call.kind=GrowthCallbackKind::Repair;call.repairError=error;return suspend(std::move(call));}
                return fail(error);
            }
            attempt.repairReturn.reset();attempt.growthCallback.reset();attempt.callbackResolved=false;
        }
        const auto tiles=OriginalTileDirtyTables();const auto entities=OriginalEntityDirtyTables();const auto sprites=OriginalEntitySpriteTables();const auto terrain=OriginalTerrainReconstructionTables();const auto transport=OriginalEntityTransportTables();
        const TileDirtyTables emptyTiles;const EntityDirtyTables emptyEntities;const EntitySpriteTables emptySprites;const TerrainReconstructionTables emptyTerrain;const std::vector<MarkerSpriteMetrics> emptyMetrics;
        const auto& metrics=attempt.candidate->phase23?attempt.candidate->phase23->metrics:emptyMetrics;
        GrowthScanResources resources;resources.rci={OriginalZoneBuildingTables(),OriginalGrowthTransportTables(),OriginalGrowthBuildingTables(),OriginalCornerMarkers()};
        resources.special={OriginalSpecialZoneTables(),OriginalCornerMarkers(),tiles?&*tiles:nullptr,entities?&*entities:nullptr,&metrics};resources.vehicles=transport?&*transport:nullptr;
        GrowthScanEnvironment input{live->tile,{},environment->notices.insertion};
        input.transportRootCost=[&](std::int16_t x,std::int16_t y)->std::optional<std::uint8_t>{
            if(attempt.transportRootCost.has_value())return attempt.transportRootCost;
            if(attempt.scratchCursor>=attempt.scratchInputs.size()){
                result.missingInput=SimulationInput::GrowthTransportRootCost;return std::nullopt;
            }
            const auto& value=attempt.scratchInputs[attempt.scratchCursor];
            if(value.x!=x||value.y!=y){result.missingInput=SimulationInput::GrowthTransportRootCost;return std::nullopt;}
            ++attempt.scratchCursor;return value.cost;
        };
        for(;;){
            if(work.Stage()==GrowthScanStage::Complete){
                result.growthEffects=work.Summary();if(!work.Commit(attempt.candidate->city,attempt.candidate->state,attempt.candidate->random,*attempt.candidate->growth,attempt.candidate->redraw,error))return fail(error);
                auto candidate=std::move(attempt.candidate);pending_.reset();return Publish(std::move(candidate),std::move(result));
            }
            const auto* maintenance=work.Maintenance();
            if(work.Stage()==GrowthScanStage::Ready||(maintenance&&(maintenance->Stage()==GrowthMaintenanceStage::Ready||maintenance->Stage()==GrowthMaintenanceStage::Complete))){
                const auto tile=work.Current();GrowthScanTileEffects effects;if(!work.Advance(input,resources,effects,error))return fail("Growth tile ("+std::to_string((*tile)[0])+","+std::to_string((*tile)[1])+"): "+error);
                if(work.Stage()==GrowthScanStage::TileEffects){PendingGrowthCall call;call.kind=GrowthCallbackKind::TileEffects;call.tile=std::move(effects);return suspend(std::move(call));}continue;
            }
            if(!maintenance)return fail("Growth scan has no required maintenance continuation");
            if(maintenance->Stage()==GrowthMaintenanceStage::NeedsCenter){PendingGrowthCall call;call.kind=GrowthCallbackKind::Center;return suspend(std::move(call));}
            if(maintenance->Stage()==GrowthMaintenanceStage::NeedsRemoval){
                const auto request=*maintenance->PendingRemoval();const auto* snapshot=receiverSnapshot(request.receiver);if(!snapshot)return fail(error);
                if(!entities)return fail("Growth removal entity tables unavailable");BuildingCatalog catalog;
                if(!work.StartRemoval(request.receiver,snapshot->receiverZoom,snapshot->environment,catalog,*entities,error))return fail(error);
                PendingGrowthCall call;call.kind=GrowthCallbackKind::Entry;call.entry=work.Maintenance()->Removal()->EntryEffects();return suspend(std::move(call));
            }
            if(maintenance->Stage()!=GrowthMaintenanceStage::Removing)return fail("Growth maintenance reached an unsupported stage");
            const auto* child=maintenance->Removal();
            if(child->Stage()==RemovalStage::NestedRemoval){
                const auto& request=child->PendingRemoval();const Phase0RemovalInput* snapshot=nullptr;
                for(const auto& value:live->removalReceivers)if(value.receiverToken==request.ViewToken()){if(snapshot)return fail("Nested growth receiver snapshot is ambiguous");snapshot=&value;}
                if(!snapshot||!entities)return fail("Nested growth receiver/entity rules unavailable");BuildingCatalog catalog;
                if(!work.StartNestedRemoval({snapshot->receiverToken,snapshot->mainReceiver},snapshot->receiverZoom,snapshot->environment,catalog,*entities,error))return fail(error);
                PendingGrowthCall call;call.kind=GrowthCallbackKind::Entry;call.entry=work.Maintenance()->Removal()->EntryEffects();return suspend(std::move(call));
            }
            const auto* snapshot=receiverSnapshot(*maintenance->RemovalView());if(!snapshot)return fail(error);
            const bool noop=child->Route()==RemovalRoute::Noop;
            if(!noop&&(!tiles||!entities||!sprites))return fail("Growth removal requires original rules and owned sprite metrics");
            if((child->Route()==RemovalRoute::Bridge||child->Route()==RemovalRoute::Ordinary)&&!terrain)return fail("Growth removal terrain rules unavailable");
            RemovalResources removal{tiles?*tiles:emptyTiles,entities?*entities:emptyEntities,neighbourNames_,sprites?*sprites:emptySprites,metrics,terrain?*terrain:emptyTerrain};RemovalStepEffects effects;
            if(!work.AdvanceRemoval(snapshot->environment,removal,effects,error))return fail(error);
            PendingGrowthCall call;switch(work.Maintenance()->Removal()->Stage()){
            case RemovalStage::Presenting:call.kind=GrowthCallbackKind::Present;break;
            case RemovalStage::Waiting:call.kind=GrowthCallbackKind::Wait;break;
            case RemovalStage::Frontend:call.kind=GrowthCallbackKind::Frontend;break;
            case RemovalStage::NestedRemoval:{call.kind=GrowthCallbackKind::Nested;const auto& request=work.Maintenance()->Removal()->PendingRemoval();call.nestedReceiverToken=request.ViewToken();call.location=std::array<std::int16_t,2>{request.X(),request.Y()};break;}
            case RemovalStage::Complete:call.kind=GrowthCallbackKind::Tail;break;
            default:return fail("Growth removal advanced to an unsupported host boundary");}
            call.removal=std::move(effects);return suspend(std::move(call));
        }
    }catch(const std::exception& e){return fail(e.what());}
}

AdvanceResult SimulationSession::ContinuePhase0(const SimulationEnvironment* environment)
{
    auto result=pending_->result;const auto checkpoint=pending_->checkpoint;
    const auto fail=[&](const std::string& error){result.error=error;return Reject(std::move(result),checkpoint);};
    try{
        auto& attempt=*pending_;auto& work=*attempt.phase0;std::string error;
        const auto suspend=[&](PendingPhase0Call request){
            if(nextCallbackId_==std::numeric_limits<std::uint64_t>::max())throw std::runtime_error("Callback identity exhausted");
            request.id=nextCallbackId_++;if(!attempt.operationId)attempt.operationId=request.id;
            request.operationId=attempt.operationId;request.step=result.step;
            if(!request.receiver)request.receiver=attempt.capturedView;
            if(request.kind==Phase0CallbackKind::PlantEntry||request.kind==Phase0CallbackKind::PlantWait||request.kind==Phase0CallbackKind::PlantTail||request.kind==Phase0CallbackKind::PlantPresent||request.kind==Phase0CallbackKind::PlantFrontend||request.kind==Phase0CallbackKind::PlantNested){
                const auto* annual=work.PendingFinance()->Annual();request.receiver=annual->RemovalView();request.removalCallId=annual->RemovalCallId();request.removalDepth=annual->RemovalDepth();
            }
            attempt.callback=std::move(request);attempt.callbackResolved=false;
            NotifyCallbackDriver();
            auto output=result;output.status=AdvanceStatus::NeedsCallback;output.callback=attempt.callback;return output;
        };
        const auto* live=environment&&environment->phase0?&*environment->phase0:nullptr;
        const auto receiverSnapshot=[&](std::uint32_t token)->const Phase0RemovalInput*{
            if(!live){error="Removal requires current receiver snapshots";return nullptr;}
            const Phase0RemovalInput* found=nullptr;
            if(live->removal&&live->removal->receiverToken==token)found=&*live->removal;
            for(const auto& e:live->removalReceivers)if(e.receiverToken==token){if(found){error="Removal receiver snapshot is ambiguous";return nullptr;}found=&e;}
            if(!found)error="Removal snapshot does not describe the captured receiver";
            return found;
        };
        if(attempt.callback){
            if(!attempt.callbackResolved){result.status=AdvanceStatus::NeedsCallback;result.callback=attempt.callback;return result;}
            const auto kind=attempt.callback->kind;bool resumed=false;
            if(kind==Phase0CallbackKind::Outer)resumed=work.ResumeAfterCallback(error);
            else if(kind==Phase0CallbackKind::Finance)resumed=work.Finance().ResumeAfterCallback(error);
            else if(kind==Phase0CallbackKind::Annual)resumed=work.Finance().ResumeAnnualAfterCallback(error);
            else if(kind==Phase0CallbackKind::PlantEntry||kind==Phase0CallbackKind::PlantNested)resumed=true;
            else if(kind==Phase0CallbackKind::PlantPresent)resumed=work.Finance().ResumePlantAfterPresent(error);
            else if(kind==Phase0CallbackKind::PlantFrontend)resumed=work.Finance().ResumePlantAfterFrontend(error);
            else if(kind==Phase0CallbackKind::PlantWait)resumed=work.Finance().ResumePlantAfterWait(error);
            else if(kind==Phase0CallbackKind::PlantTail){
                auto finance=work.Finance();
                if(finance.Annual()->RemovalDepth()>1){
                    const auto view=finance.Annual()->RemovalReturnView();const auto* snapshot=receiverSnapshot(view->receiverToken);if(!snapshot)return fail(error);
                    const auto terrain=OriginalTerrainReconstructionTables();if(!terrain)return fail("Nested removal terrain rules unavailable");
                    resumed=finance.FinishNestedRemoval(*view,snapshot->environment,*terrain,error);
                }else resumed=finance.FinishPlantRemoval(error);
            }
            if(!resumed)return fail(error);
            attempt.callback.reset();attempt.callbackResolved=false;
        }
        for(;;){
            const auto stage=work.Stage();
            if(stage==Phase0Stage::Ready){if(!work.Advance(live?live->minimized:std::nullopt,error))return fail(error);continue;}
            if(stage==Phase0Stage::NeedsFinance){if(!work.StartFinance(error))return fail(error);continue;}
            if(stage==Phase0Stage::Complete){
                const auto steps=std::as_const(work).Steps();if(steps<0)return fail("Phase0 callback produced negative simulation time");
                Phase0Calendar calendar;
                if(!work.Commit(attempt.candidate->city,attempt.candidate->state,attempt.candidate->random,*attempt.candidate->phase0,
                    attempt.candidate->redraw,calendar,result.phase0Effects,error))return fail(error);
                clock_.RestoreTime(static_cast<std::uint32_t>(steps));result.step=static_cast<std::uint32_t>(steps);
                auto candidate=std::move(attempt.candidate);pending_.reset();return Publish(std::move(candidate),std::move(result));
            }
            if(stage==Phase0Stage::Failed)return fail("Phase0 child operation failed");
            if(stage!=Phase0Stage::Finance){
                PendingPhase0Call call;call.outer=stage;call.music=work.PendingMusic();call.newspaperSelection=work.PendingNewspaperSelection();return suspend(std::move(call));
            }
            auto finance=work.Finance();
            if(finance.Stage()==MonthlyFinanceStage::Ready){
                if(!environment)return fail("Phase0 finance requires current notice inputs");
                if(!finance.Advance(OriginalSettlementFactors(),environment->notices.insertion,error))return fail(error);continue;
            }
            if(finance.Stage()==MonthlyFinanceStage::NeedsAnnual){
                if(!live||!live->annualView)return fail("Phase0 annual call requires its current registered receiver");
                if(!finance.StartAnnual(*live->annualView,error))return fail(error);attempt.capturedView=*live->annualView;continue;
            }
            if(finance.Stage()==MonthlyFinanceStage::Complete){if(!work.FinishFinance(error))return fail(error);continue;}
            if(finance.Stage()!=MonthlyFinanceStage::Annual){
                PendingPhase0Call call;call.kind=Phase0CallbackKind::Finance;call.finance=finance.Stage();
                if(finance.Stage()==MonthlyFinanceStage::NeedsLowFundsMessage)call.message=0x124;
                return suspend(std::move(call));
            }
            const auto* annual=finance.Annual();
            if(annual->Stage()==AnnualMicroStage::Ready){
                if(!environment)return fail("Phase0 annual producer requires current notice inputs");
                if(!finance.AdvanceAnnual(OriginalPlantRenewalCosts(),environment->notices.insertion,error))return fail(error);continue;
            }
            if(annual->Stage()==AnnualMicroStage::Complete){if(!finance.FinishAnnual(error))return fail(error);attempt.capturedView.reset();continue;}
            if(annual->Stage()==AnnualMicroStage::NeedsPlantRemoval){
                if(!attempt.capturedView)return fail("Removal has no captured annual receiver");
                const auto* snapshot=receiverSnapshot(attempt.capturedView->receiverToken);if(!snapshot)return fail(error);
                const auto entities=OriginalEntityDirtyTables();if(!entities)return fail("Removal entity tables unavailable");
                BuildingCatalog catalog;
                if(!finance.StartPlantRemoval(snapshot->receiverToken,snapshot->receiverZoom,snapshot->environment,catalog,*entities,error))return fail(error);
                PendingPhase0Call call;call.kind=Phase0CallbackKind::PlantEntry;call.entry=finance.Annual()->PendingPlant()->EntryEffects();return suspend(std::move(call));
            }
            if(annual->Stage()==AnnualMicroStage::Removing){
                const auto* child=annual->PendingPlant();
                if(child->Stage()==RemovalStage::NestedRemoval){
                    const auto& request=child->PendingRemoval();const auto* snapshot=receiverSnapshot(request.ViewToken());if(!snapshot)return fail(error);
                    const auto entities=OriginalEntityDirtyTables();if(!entities)return fail("Nested removal entity rules unavailable");
                    BuildingCatalog catalog;
                    if(!finance.StartNestedRemoval({snapshot->receiverToken,snapshot->mainReceiver},snapshot->receiverZoom,snapshot->environment,catalog,*entities,error))return fail(error);
                    PendingPhase0Call call;call.kind=Phase0CallbackKind::PlantEntry;call.entry=finance.Annual()->PendingPlant()->EntryEffects();return suspend(std::move(call));
                }
                const auto* snapshot=receiverSnapshot(annual->RemovalView()->receiverToken);if(!snapshot)return fail(error);
                const bool noop=child->Route()==RemovalRoute::Noop;
                if(!noop&&!attempt.candidate->phase23)return fail("Phase0 removal requires owned sprite metrics");
                const auto tiles=noop?std::optional<TileDirtyTables>{}:OriginalTileDirtyTables();const auto entities=noop?std::optional<EntityDirtyTables>{}:OriginalEntityDirtyTables();const auto sprites=noop?std::optional<EntitySpriteTables>{}:OriginalEntitySpriteTables();
                const auto terrain=child->Route()==RemovalRoute::Bridge||child->Route()==RemovalRoute::Ordinary?OriginalTerrainReconstructionTables():std::optional<TerrainReconstructionTables>{};
                if(!noop&&(!tiles||!entities||!sprites))return fail("Phase0 removal tables unavailable");
                if((child->Route()==RemovalRoute::Bridge||child->Route()==RemovalRoute::Ordinary)&&!terrain)return fail("Phase0 removal terrain rules unavailable");
                const TileDirtyTables emptyTiles;const EntityDirtyTables emptyEntities;const EntitySpriteTables emptySprites;const TerrainReconstructionTables emptyTerrain;const std::vector<MarkerSpriteMetrics> emptyMetrics;
                RemovalResources resources{tiles?*tiles:emptyTiles,entities?*entities:emptyEntities,neighbourNames_,sprites?*sprites:emptySprites,noop?emptyMetrics:attempt.candidate->phase23->metrics,terrain?*terrain:emptyTerrain};RemovalStepEffects effects;
                if(!finance.AdvancePlantRemoval(snapshot->environment,resources,effects,error))return fail(error);
                PendingPhase0Call call;
                switch(finance.Annual()->PendingPlant()->Stage()){
                case RemovalStage::Presenting:call.kind=Phase0CallbackKind::PlantPresent;break;
                case RemovalStage::Waiting:call.kind=Phase0CallbackKind::PlantWait;break;
                case RemovalStage::Frontend:call.kind=Phase0CallbackKind::PlantFrontend;break;
                case RemovalStage::NestedRemoval:{call.kind=Phase0CallbackKind::PlantNested;const auto& r=finance.Annual()->PendingPlant()->PendingRemoval();call.nestedReceiverToken=r.ViewToken();call.location=std::array<std::int16_t,2>{r.X(),r.Y()};break;}
                case RemovalStage::Complete:call.kind=Phase0CallbackKind::PlantTail;break;
                default:return fail("Removal advanced to an unsupported host boundary");
                }
                call.removal=std::move(effects);return suspend(std::move(call));
            }
            PendingPhase0Call call;call.kind=Phase0CallbackKind::Annual;call.annual=annual->Stage();call.notice=annual->PendingNotice();call.message=annual->PendingMessage();call.location=annual->PendingLocation();return suspend(std::move(call));
        }
    }catch(const std::exception& e){return fail(e.what());}
}
AdvanceResult SimulationSession::TryAdvance(const SimulationEnvironment& environment)
{
    return TryAdvanceWithEnvironment(&environment);
}
AdvanceResult SimulationSession::TryAdvanceWithEnvironment(const SimulationEnvironment* environment)
{
    if(callbackDriverTearingDown_){AdvanceResult busy;busy.status=AdvanceStatus::Busy;busy.step=calendar_.steps;busy.phase=calendar_.phase;return busy;}
    if(!Ready())return {};
    if(failed_)return failure_;
    AdvanceResult result;result.step=calendar_.steps;result.phase=calendar_.phase;
    if(stopped_){result.status=AdvanceStatus::Stopped;result.stopCode=stopCode_;return result;}
    if(pending_){
        if(pending_->phase0)return ContinuePhase0(environment);
        if(pending_->growth)return ContinueGrowth(environment);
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
        if(result.phase==0){
            if(!candidate->phase0)result.error="Simulation phase0 requires explicit annual/redraw runtime";
            else{
                auto attempt=std::make_unique<PendingStep>();attempt->checkpoint=checkpoint;attempt->result=result;
                attempt->phase0=Phase0Operation::Begin(candidate->city,candidate->state,candidate->random,*candidate->phase0,candidate->redraw,
                    {static_cast<std::int32_t>(clock_.ElapsedSteps()),NativeShort(clock_.Month()),NativeShort(clock_.Season()),NativeShort(clock_.ElapsedSteps()/300)},result.error);
                if(attempt->phase0){attempt->candidate=std::move(candidate);pending_=std::move(attempt);return ContinuePhase0(environment);}
            }
        }else if(result.phase>=3&&result.phase<=18){
            if(!candidate->growth)result.error="Simulation growth requires explicit frame runtime";
            else if(!environment||!environment->growth||(!environment->growth->receiver||!environment->growth->receiver->receiverToken))result.error="Simulation growth requires its registered pass receiver and live environment";
            else if(environment->growth->transportRootCost.has_value()&&!environment->growth->transportScratch.empty())result.error="Growth constant root cost conflicts with coordinate scratch sequence";
            else{
                const auto tiles=OriginalTileDirtyTables();
                if(!tiles)result.error="Simulation growth requires original prologue corner masks";
                else if(nextCallbackId_==std::numeric_limits<std::uint64_t>::max())result.error="Growth operation identity exhausted";
                else{
                    auto attempt=std::make_unique<PendingStep>();attempt->checkpoint=checkpoint;attempt->result=result;attempt->operationId=nextCallbackId_++;
                    const auto offset=result.phase-3;attempt->scratchInputs=environment->growth->transportScratch;attempt->transportRootCost=environment->growth->transportRootCost;
                    attempt->growth=GrowthScanOperation::Begin(candidate->city,candidate->state,candidate->random,*candidate->growth,candidate->redraw,
                        {static_cast<std::int16_t>(offset/4),static_cast<std::int16_t>(offset%4)},*environment->growth->receiver,tiles->corners,result.error);
                    if(attempt->growth){attempt->candidate=std::move(candidate);pending_=std::move(attempt);return ContinueGrowth(environment);}
                }
            }
        }else if(result.phase==22){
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
