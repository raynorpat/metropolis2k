#pragma once

#include "sim/CityModel.h"
#include "sim/Zoning.h"
#include "sim/TransportEdits.h"
#include "sim/FacilityEdits.h"
#include "sim/SimulationState.h"
#include "sim/SimulationClock.h"
#include "sim/MapLayers.h"
#include "sim/Random.h"
#include "sim/Advisories.h"
#include "sim/Availability.h"
#include "sim/Phase22.h"
#include "sim/Phase23.h"
#include "sim/Phase24.h"
#include "sim/Disaster.h"
#include "sim/AnnualMicro.h"
#include "sim/Phase0.h"
#include "sim/EntityCreation.h"
#include "sim/GrowthScan.h"

#include <memory>
#include <string>

namespace sc2k::sim {
struct Phase22Runtime
{
    ScenarioProgression scenario;
    TerminalRuntime terminal;
};
struct Phase23Inputs
{
    Phase23Runtime runtime;
    std::vector<MarkerSpriteMetrics> metrics; // Copied into the session at load.
};
struct Phase0Inputs
{
    AnnualMicroRuntime annual;
    DirtyRedrawRuntime redraw;
};
struct GrowthInputs
{
    EntityCreationRuntime vehicles; // Explicit frame owner; never inferred from saved XTHG.
    DirtyRedrawRuntime redraw; // Same native owner as phases0/23, validated at load.
};
struct SimulationInputs
{
    SimulationInputs(RandomState streams,const StatisticsScratch::Storage& seed) : random(streams),scratch(seed) {}
    RandomState random;
    StatisticsScratch::Storage scratch;
    std::optional<Phase22Runtime> phase22; // Explicit runtime initialization; no implicit scenario/app policy.
    std::optional<Phase23Inputs> phase23;
    std::optional<EventSelectionRuntime> phase24; // Explicit native event coordinates.
    std::optional<GrowthInputs> growth;
    std::optional<Phase0Inputs> phase0; // Explicit runtime initialization; callback consumer required.
};
struct CalendarSnapshot
{
    std::uint32_t steps = 0;
    unsigned year = 1950, month = 0, phase = 0, season = 0;
};
struct Phase0RemovalInput
{
    std::uint32_t receiverToken=0;
    std::uint16_t receiverZoom=0;
    RemovalEnvironment environment;
    bool mainReceiver=false; // Required when resolving a captured nested receiver.
};
struct Phase0Environment
{
    std::optional<bool> minimized;
    std::optional<AnnualMicroView> annualView;
    std::optional<Phase0RemovalInput> removal;
    // Additional current registered receiver snapshots. Requested tokens must
    // resolve uniquely;
    // the active helper view can differ from every captured receiver.
    std::vector<Phase0RemovalInput> removalReceivers;
};
struct GrowthTransportScratch
{
    GrowthTransportScratch(std::int16_t px,std::int16_t py,std::uint8_t byte):x(px),y(py),cost(byte){}
    std::int16_t x,y;std::uint8_t cost; // No implicit initialization for the native unresolved byte.
};
struct GrowthEnvironment
{
    std::optional<RemovalReceiver> receiver; // Captured once at pass entry.
    TileDirtyEnvironment tile;
    std::vector<GrowthTransportScratch> transportScratch; // Copied into the attempt; consumed only at reached searches.
    std::vector<Phase0RemovalInput> removalReceivers; // Fresh unique registered receiver snapshots.
    // Explicit headless input, captured at pass entry and used only when a
    // transport search is reached. Mutually exclusive with a nonempty strict
    // coordinate sequence; no implicit native root byte is inferred.
    std::optional<std::uint8_t> transportRootCost;
};
struct SimulationEnvironment
{
    std::uint32_t playbackState; // Live music-object DWORD, supplied per attempt.
    AdvisoryInputs notices; // Explicit resource and suppression environment.
    std::optional<Phase23Environment> phase23; // Live registered views and app gates, per attempt.
    std::optional<Phase0Environment> phase0;
    std::optional<GrowthEnvironment> growth;
};
enum class Phase0CallbackKind {Outer,Finance,Annual,PlantEntry,PlantWait,PlantTail,PlantPresent,PlantFrontend,PlantNested};
struct PendingPhase0Call
{
    std::uint64_t id=0;
    std::uint64_t operationId=0; // First callback identity, stable through all callbacks of this tick.
    std::uint32_t step=0;
    Phase0CallbackKind kind=Phase0CallbackKind::Outer;
    Phase0Stage outer=Phase0Stage::Ready;
    MonthlyFinanceStage finance=MonthlyFinanceStage::Ready;
    AnnualMicroStage annual=AnnualMicroStage::Ready;
    bool claimed=false;
    std::optional<AnnualMicroView> receiver; // Captured annual target, distinct from fresh active helper view.
    std::optional<std::uint32_t> music;
    std::optional<std::int32_t> newspaperSelection;
    std::optional<AnnualMicroNotice> notice;
    std::optional<std::uint16_t> message;
    std::optional<std::array<std::int16_t,2>> location;
    // Scope bitmap bindings by (operationId,removalCallId), not depth. Tail
    // retires that binding before a child pop, including failed return tails.
    // Entry/Tail/Nested consume ordered graphics without dispatching messages.
    // Present/Wait/Frontend permit the actual corresponding callbacks only.
    // Nested carries parent effects and the separately captured target token.
    std::uint64_t removalCallId=0;
    std::size_t removalDepth=0;
    std::optional<std::uint32_t> nestedReceiverToken;
    std::optional<RemovalEntryEffects> entry;
    std::optional<RemovalStepEffects> removal;
};
enum class GrowthCallbackKind {Center,TileEffects,Entry,Present,Wait,Frontend,Nested,Tail,Repair};
// Entry/TileEffects/Nested/Tail consume ordered intents without pumping and
// expose const owners only. Center/Present/Wait/Frontend permit their actual
// callbacks. Repair is non-pumping and can restore only missing XUND. Bitmap
// bindings use (operationId,invocation,removalCallId); retire a child at Tail
// before its return is retried on the parent. Location is the scan tile except
// Nested, where it is the requested child coordinate.
struct PendingGrowthCall
{
    std::uint64_t id=0,operationId=0,invocation=0,removalCallId=0;
    std::uint32_t step=0;std::size_t removalDepth=0;bool claimed=false;
    GrowthCallbackKind kind=GrowthCallbackKind::Center;
    RemovalReceiver receiver;
    std::optional<std::array<std::int16_t,2>> location;
    std::optional<std::uint32_t> nestedReceiverToken;
    std::optional<RemovalEntryEffects> entry;
    std::optional<RemovalStepEffects> removal;
    GrowthScanTileEffects tile;
    std::string repairError; // Non-pumping resource repair after child binding retirement; no child replay.
};
enum class DecisionKind { SpecialAreaOffer };
struct PendingDecision
{
    std::uint64_t id=0;
    std::uint32_t step=0;
    DecisionKind kind=DecisionKind::SpecialAreaOffer;
};
// Transient reached-input diagnosis, never part of committed gameplay state.
enum class SimulationInput { GrowthTransportRootCost };
enum class AdvanceStatus { Advanced, NotLoaded, NotDue, Paused, ClockLimit, Failed, NeedsDecision, Stopped,NeedsCallback,Busy };
struct AdvanceResult
{
    AdvanceStatus status = AdvanceStatus::NotLoaded;
    std::uint32_t step = 0; // Attempted tick for failure/suspension; completed tick otherwise.
    unsigned phase = 0;
    bool calendarChanged = false, cityChanged = false;
    bool mapChanged = false; // Surface and underground planes, including utility flags.
    bool statisticsChanged = false; // Coarse planes used by data maps.
    bool completed=false; // Includes a valid terminal tick; false for later stopped attempts.
    std::optional<PendingDecision> decision;
    std::optional<PendingPhase0Call> callback;
    std::optional<PendingGrowthCall> growthCallback;
    GrowthScanSummary growthEffects;
    Phase0Effects phase0Effects; // Completed tick only; transient graphics live in callback payloads.
    Phase22Effects phase22Effects; // Only from this committed tick.
    Phase23Effects phase23Effects; // Numeric frames and ordered callback intents; committed tick only.
    Phase24Effects phase24Effects;
    std::optional<std::int16_t> stopCode;
    UnlockEffects unlockEffects; // Only from this successful committed step.
    std::optional<SimulationInput> missingInput; // Set by the exact unavailable input provider.
    std::string call, error;
};

enum class EditTool { Trees, Water, Clear, Level, Raise, Lower };
struct EditRequest
{
    EditTool tool;
    int x, y;
    bool cancelled = false;
    int level = 0; // Ground elevation at the start of a Level stroke.
    bool underground = false;
    bool overrideProtection = false; // Alt on a marked connection.
};
enum class EditStatus { Committed, Unchanged, NotLoaded, Busy, Stopped, Cancelled, InvalidTile, Blocked, InsufficientFunds };
struct EditResult
{
    EditStatus status;
    int charge = 0;
    int removalSound = 0;
};

enum class CityOption { AutoBudget, AutoGoto, Subscription, Extra };
inline unsigned PublicationCount(const SimulationState& state)
{
    const auto index=state.controls.milestoneIndex;
    return index>=0x8000 ? 0 : index>=5 ? 6 : index+1;
}
class BudgetDraft;
enum class DebugAction { Funds, Gifts, Graphs, Riots, Volcano, Toxic, FireStorm, Meltdown, Microwave, Flood };
class Phase0CallbackDriver;
class SimulationSession
{
public:
    SimulationSession();
    ~SimulationSession();
    SimulationSession(const SimulationSession&) = delete;
    SimulationSession& operator=(const SimulationSession&) = delete;
    bool Load(const CityModel& city,const SimulationInputs& inputs,std::string& error);
    // Full numeric open refresh. On success, the caller may present toolbar5
    // before the requested menu refreshes. Failure preserves effects. The
    // overload without this output deliberately discards presentation only.
    bool Load(const CityModel& city,const SimulationInputs& inputs,
              AvailabilityRefreshEffects& effects,std::string& error);
    void Reset();
    bool Ready() const { return committed_!=nullptr; } // Loaded, not full phase coverage.
    // One synchronous tool sample. Accepted samples survive later drag cancellation.
    EditResult CommitEdit(EditRequest request);
    bool ToggleOption(CityOption);
    bool SelectPublication(unsigned index);
    bool ApplyDebugAction(DebugAction action);
    bool QueueDemoEvent(std::string& error);
    bool RequestDisaster(Disaster kind,EventSelectionRuntime centre);
    bool ToggleDisasters();
    // The live host calls this after a calendar commit and on emergency idle.
    enum class EmergencyStep { Idle, Advanced, Finished, Failed };
    EmergencyStep AdvanceEmergency(std::uint32_t milliseconds,bool afterTick,std::string& error);
    const DisasterRuntime& Disasters() const;
    DispatchStatus Dispatch(unsigned service,int x,int y);
    bool CommitLabel(int x,int y,unsigned expected,const std::string& name,int team=-1);
    std::uint32_t SelectBudgetMusic();
    bool CommitBudget(const BudgetDraft&);
    EditResult CommitFacility(FacilitySite);
    EditResult CommitTransport(TransportDrag);
    EditResult CommitZone(ZoneDrag drag);
    // Views require Ready and last until successful load, step, edit or Reset.
    // Owns its file planes and remains valid after later edits, steps or Reset.
    // Returns null with a reason if SC2 cannot represent the current boundary.
    std::unique_ptr<CityModel> CaptureCity(std::string& error) const;
    const CityModel& City() const;
    const SimulationState& State() const;
    const NeighbourNameRecords& NeighbourNames() const;
    const StatisticsScratch& Scratch() const;
    RandomState RandomStreams() const;
    CalendarSnapshot Calendar() const { return calendar_; }
    Speed CurrentSpeed() const { return clock_.CurrentSpeed(); }
    void SetSpeed(Speed speed) { clock_.SetSpeed(speed); }
    void Heartbeat() { if (Ready()) clock_.Heartbeat(); }
    std::uint32_t HeartbeatTicks() const { return heartbeat_.ticks; }
    const std::optional<Phase22Runtime>& Phase22State() const;
    std::optional<Phase23Runtime> Phase23State() const;
    std::optional<GrowthInputs> GrowthState() const;
    std::optional<Phase0Inputs> Phase0State() const; // Redraw shares phase23 dirty/shadow storage.
    std::optional<EventSelectionRuntime> Phase24State() const;
    std::optional<PendingDecision> PendingChoice() const;
    // Queue a matching answer once. A paused live clock delays continuation.
    bool ResolveDecision(std::uint64_t id,std::uint32_t answer,std::string& error);
    std::optional<PendingPhase0Call> PendingPhase0Callback()const;
    std::optional<std::uint64_t> PendingPhase0OperationId()const;
    // Claim/resolve once; borrows require a claimed unresolved identity and
    // expire across resolve/advance/reset/reload. In-flight growth can finish
    // while paused; Pause prevents the next tick. No implicit host receipt.
    std::optional<PendingGrowthCall> PendingGrowthCallback()const;
    std::optional<std::uint64_t> PendingGrowthOperationId()const;
    bool ClaimGrowthCallback(std::uint64_t id,std::string& error);
    bool ResolveGrowthCallback(std::uint64_t id,std::string& error);
    bool FailGrowthCallback(std::uint64_t id,const std::string& reason,std::string& error);
    CityModel& GrowthCallbackCity(std::uint64_t);const CityModel& GrowthCallbackCity(std::uint64_t)const;
    SimulationState& GrowthCallbackState(std::uint64_t);const SimulationState& GrowthCallbackState(std::uint64_t)const;
    Random& GrowthCallbackStreams(std::uint64_t);const Random& GrowthCallbackStreams(std::uint64_t)const;
    DirtyRedrawRuntime& GrowthCallbackRedraw(std::uint64_t);const DirtyRedrawRuntime& GrowthCallbackRedraw(std::uint64_t)const;
    EntityCreationRuntime& GrowthCallbackVehicles(std::uint64_t);const EntityCreationRuntime& GrowthCallbackVehicles(std::uint64_t)const;
    // Only a claimed mutable host boundary may append future search inputs.
    bool RepairGrowthUnderground(std::uint64_t,const std::array<std::uint8_t,kTileCount>&,std::string& error);
    bool AppendGrowthScratch(std::uint64_t,const std::vector<GrowthTransportScratch>&,std::string& error);
    bool ClaimCallback(std::uint64_t id,std::string& error);
    bool ResolveCallback(std::uint64_t id,std::string& error);
    bool FailCallback(std::uint64_t id,const std::string& reason,std::string& error);
    // Borrowed candidate views: require a claimed, unresolved id. Reacquire after
    // Resolve/advance/reset/reload. Entry/tail graphics permit const views only
    // and must not dispatch messages or edit already-computed numeric outcomes.
    CityModel& CallbackCity(std::uint64_t id);const CityModel& CallbackCity(std::uint64_t id)const;
    SimulationState& CallbackState(std::uint64_t id);const SimulationState& CallbackState(std::uint64_t id)const;
    Random& CallbackStreams(std::uint64_t id);const Random& CallbackStreams(std::uint64_t id)const;
    AnnualMicroRuntime& CallbackAnnualRuntime(std::uint64_t id);
    const AnnualMicroRuntime& CallbackAnnualRuntime(std::uint64_t id)const;
    DirtyRedrawRuntime& CallbackRedraw(std::uint64_t id);
    const DirtyRedrawRuntime& CallbackRedraw(std::uint64_t id)const;
    std::int16_t& CallbackMonth(std::uint64_t id);
    const std::int16_t& CallbackMonth(std::uint64_t id)const;
    std::int32_t& CallbackSteps(std::uint64_t id);
    const std::int32_t& CallbackSteps(std::uint64_t id)const;
    AdvanceResult TryAdvance();
    AdvanceResult TryAdvance(const SimulationEnvironment& environment);

private:
    friend class Phase0CallbackDriver;
    std::optional<EditStatus> EditRefusal() const;
    void NotifyCallbackDriver();
    bool CancelCallbackOperation(std::uint64_t operationId,const std::string& reason);
    AdvanceResult TryAdvanceWithEnvironment(const SimulationEnvironment* environment);
    struct Snapshot;
    struct PendingStep;
    AdvanceResult ContinueGrowth(const SimulationEnvironment* environment);
    GrowthScanOperation& RequireGrowthCallback(std::uint64_t,bool writable)const;
    AdvanceResult ContinuePhase0(const SimulationEnvironment* environment);
    Phase0Operation& RequireCallback(std::uint64_t id,bool writable)const;
    AdvanceResult Publish(std::unique_ptr<Snapshot> candidate,AdvanceResult result);
    AdvanceResult Reject(AdvanceResult result,std::uint32_t checkpoint);
    std::unique_ptr<Snapshot> committed_;
    std::unique_ptr<PendingStep> pending_;
    std::uint64_t nextDecisionId_=1; // Never reset by reload/reset; stale IDs cannot match.
    std::uint64_t nextCallbackId_=1;
    Phase0CallbackDriver* callbackDriver_=nullptr; // Exclusive nonowning UI/headless driver binding.
    bool callbackDriverTearingDown_=false;
    std::shared_ptr<const char> lifetime_; // Held identities prevent ABA across successful reload/reset.
    bool stopped_=false;
    std::optional<std::int16_t> stopCode_;
    HeartbeatRuntime heartbeat_; // Stable owner; never part of a phase candidate.
    SimulationClock clock_; // Bound to heartbeat_; only completed time can roll back.
    CalendarSnapshot calendar_;
    // Application-lifetime native004B3958 storage, initially zero (.bss).
    // Successful loads overwrite through NUL only. Reset unloads the city;
    // it does not recreate this application buffer or erase its retained tails.
    NeighbourNameRecords neighbourNames_{};
    bool failed_ = false;
    AdvanceResult failure_;
};
} // namespace sc2k::sim
