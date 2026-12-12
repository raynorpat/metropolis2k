#pragma once
#include "sim/Growth.h"
#include "sim/GrowthMaintenance.h"
#include "sim/MilitaryGrowth.h"
#include "sim/PortGrowth.h"
#include "sim/GrowthVehicles.h"
namespace sc2k::sim {
enum class GrowthScanStage : std::uint8_t {Ready,Maintenance,TileEffects,Complete,Failed,Committed};
struct GrowthScanInput {std::int16_t x=0,y=0;};
struct GrowthScanContext {std::uint16_t cornerMask=0;bool f7Gate=false;RemovalReceiver receiver;};
struct GrowthScanEnvironment {
    TileDirtyEnvironment tile;
    std::function<std::optional<std::uint8_t>(std::int16_t,std::int16_t)> transportRootCost; // Binding at actual entry; no dispatch or owner mutation.
    NoticeInsertionInputs notices{std::nullopt,0,0};
};
struct GrowthScanResources {GrowthRciResources rci;SpecialZoneResources special;const EntityTransportTables* vehicles=nullptr;};
struct GrowthScanTileEffects {std::optional<TileDirtyEffects> military;std::optional<EntityCreationEffects> port;};
struct GrowthScanSummary {std::uint32_t tiles=0,maintenanceNotices=0;std::uint64_t maintenanceInvocations=0;std::array<std::uint32_t,3> maintenanceDraws{},removalDraws{};};
// Private complete00429D26 owner. One Ready Advance processes one tile; later
// tiles read prior mutations. Capture the four-WORD admission mask and F7 gate
// once, independently of placement corners and later rotation changes. Prologue
// resources are unconditional, including empty scans. Plain low-ID no-ops do
// not construct a child. Numeric failures seal all private owners; Commit is
// final-only and single-use. Footer changes dirty.top only on completed scan.
// TileEffects must be consumed in tile order without pumping, then resumed.
// Maintenance callbacks retain their existing actual host preconditions. Bitmap
// identity is (scan identity,MaintenanceInvocation,RemovalCallId), not leaf ID
// alone. Mutable owners exist only at actual maintenance callback boundaries.
// Discard after an escaping host callback exception; graphics cannot roll back.
// A sequence input cursor belongs to this attempt: retire it if the scan fails.
class GrowthScanOperation {
public:
    static std::unique_ptr<GrowthScanOperation> Begin(const CityModel&,const SimulationState&,const Random&,
        const EntityCreationRuntime&,const DirtyRedrawRuntime&,GrowthScanInput,RemovalReceiver,
        const std::optional<std::array<std::uint16_t,4>>& admissionMasks,std::string& error);
    ~GrowthScanOperation();GrowthScanOperation(const GrowthScanOperation&)=delete;GrowthScanOperation& operator=(const GrowthScanOperation&)=delete;
    GrowthScanStage Stage()const;const GrowthScanContext& Context()const;const GrowthScanSummary& Summary()const;
    std::optional<std::array<std::int16_t,2>> Current()const;
    bool Advance(const GrowthScanEnvironment&,const GrowthScanResources&,GrowthScanTileEffects&,std::string& error);
    bool ResumeAfterTileEffects(std::string& error);
    const GrowthMaintenanceOperation* Maintenance()const;std::uint64_t MaintenanceInvocation()const;
    CityModel& City();SimulationState& State();Random& Streams();DirtyRedrawRuntime& Runtime();EntityCreationRuntime& Vehicles();
    const CityModel& City()const;const SimulationState& State()const;const Random& Streams()const;const DirtyRedrawRuntime& Runtime()const;const EntityCreationRuntime& Vehicles()const;
    bool ResumeAfterCenter(std::string& error);
    bool StartRemoval(RemovalReceiver,std::uint16_t,const RemovalEnvironment&,const BuildingCatalog&,const EntityDirtyTables&,std::string& error);
    bool AdvanceRemoval(const RemovalEnvironment&,const RemovalResources&,RemovalStepEffects&,std::string& error);
    bool ResumeAfterPresent(std::string& error);bool ResumeAfterWait(std::string& error);bool ResumeAfterFrontend(std::string& error);
    bool StartNestedRemoval(RemovalReceiver,std::uint16_t,const RemovalEnvironment&,const BuildingCatalog&,const EntityDirtyTables&,std::string& error);
    bool FinishNestedRemoval(RemovalReceiver,const RemovalEnvironment&,const TerrainReconstructionTables&,std::string& error);
    bool FinishRemoval(std::string& error);
    bool Commit(CityModel&,SimulationState&,Random&,EntityCreationRuntime&,DirtyRedrawRuntime&,std::string& error);
private:
    GrowthScanOperation();struct Impl;std::unique_ptr<Impl> impl_;
};
}
