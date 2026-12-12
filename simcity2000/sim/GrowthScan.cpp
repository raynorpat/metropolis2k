#include "sim/GrowthScan.h"
#include "sim/GrowthClassification.h"
#include "sim/GrowthMetadata.h"
#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include "sim/DirtyRedraw.h"
#include <stdexcept>
#include <utility>
namespace sc2k::sim {
struct GrowthScanOperation::Impl {
    CityModel city;SimulationState state;Random random;EntityCreationRuntime vehicles;DirtyRedrawRuntime runtime;
    GrowthScanInput input;std::int16_t x=0,y=0;GrowthScanContext context;GrowthScanSummary summary;
    GrowthScanStage stage=GrowthScanStage::Ready;std::unique_ptr<GrowthMaintenanceOperation> child;
    void Readable()const{if(stage==GrowthScanStage::Failed||stage==GrowthScanStage::Committed)throw std::logic_error("Growth scan owners are sealed");}
    void Working()const{Readable();if(stage!=GrowthScanStage::Maintenance||!child)throw std::logic_error("Growth scan mutation requires an actual callback boundary");(void)child->City();}
    void FinishTile(){++summary.tiles;y=static_cast<std::int16_t>(y+4);if(y>=128){y=input.y;x=static_cast<std::int16_t>(x+4);}stage=x>=128?GrowthScanStage::Complete:GrowthScanStage::Ready;if(stage==GrowthScanStage::Complete)runtime.dirty.top=-1000;}
    bool FinishMaintenance(std::string& error){GrowthMaintenanceEffects effects;if(!child->Commit(city,state,random,runtime,effects,error))return false;summary.maintenanceNotices+=effects.noticeCalled;for(unsigned i=0;i<3;++i){summary.maintenanceDraws[i]+=effects.admissionDraws[i];summary.removalDraws[i]+=effects.removalDraws[i];}child.reset();FinishTile();return true;}
};
GrowthScanOperation::GrowthScanOperation():impl_(std::make_unique<Impl>()){}
GrowthScanOperation::~GrowthScanOperation()=default;
std::unique_ptr<GrowthScanOperation> GrowthScanOperation::Begin(const CityModel& city,const SimulationState& state,const Random& random,
    const EntityCreationRuntime& vehicles,const DirtyRedrawRuntime& runtime,GrowthScanInput input,RemovalReceiver receiver,
    const std::optional<std::array<std::uint16_t,4>>& masks,std::string& error){
    if(input.x<0||input.y<0||!masks||state.controls.rotation>=4){error="Growth scan requires nonnegative starts and valid prologue masks/rotation";return {};}
    auto result=std::unique_ptr<GrowthScanOperation>(new GrowthScanOperation);auto& n=*result->impl_;
    n.city=city;n.state=state;n.random=random;n.vehicles=vehicles;n.runtime=runtime;n.input=input;n.x=input.x;n.y=input.y;
    n.context={(*masks)[state.controls.rotation],static_cast<std::uint32_t>(int(state.buildingTileCounts[0xf7])*2500)<state.census.population,receiver};
    if(input.x>=128||input.y>=128){n.stage=GrowthScanStage::Complete;n.runtime.dirty.top=-1000;}error.clear();return result;
}
GrowthScanStage GrowthScanOperation::Stage()const{return impl_->stage;}
const GrowthScanContext& GrowthScanOperation::Context()const{return impl_->context;}
const GrowthScanSummary& GrowthScanOperation::Summary()const{return impl_->summary;}
std::optional<std::array<std::int16_t,2>> GrowthScanOperation::Current()const{if(impl_->stage==GrowthScanStage::Complete||impl_->stage==GrowthScanStage::Failed||impl_->stage==GrowthScanStage::Committed)return std::nullopt;return std::array<std::int16_t,2>{impl_->x,impl_->y};}
const GrowthMaintenanceOperation* GrowthScanOperation::Maintenance()const{return impl_->child.get();}
std::uint64_t GrowthScanOperation::MaintenanceInvocation()const{return impl_->child?impl_->summary.maintenanceInvocations:0;}
bool GrowthScanOperation::Advance(const GrowthScanEnvironment& environment,const GrowthScanResources& resources,GrowthScanTileEffects& effects,std::string& error){
    auto& n=*impl_;if(n.stage!=GrowthScanStage::Ready&&n.stage!=GrowthScanStage::Maintenance){error="Growth scan is not ready";return false;}
    if(n.child&&n.child->Stage()!=GrowthMaintenanceStage::Ready&&n.child->Stage()!=GrowthMaintenanceStage::Complete){error="Growth maintenance requires its pending host work";return false;}
    try{
        const auto fail=[&](){n.stage=GrowthScanStage::Failed;return false;};GrowthScanTileEffects output;
        if(n.child){if(n.child->Stage()==GrowthMaintenanceStage::Ready&&!n.child->Advance(environment.notices,error))return fail();if(n.child->Stage()==GrowthMaintenanceStage::Complete&&!n.FinishMaintenance(error))return fail();effects=output;error.clear();return true;}
        const auto index=int(n.x)*128+n.y;const auto id=n.city.xbld[index];const auto zone=n.city.xzon[index]&15;bool maintenance=false;
        if(zone>=1&&zone<=6){GrowthRciContext context{n.context.cornerMask,n.context.f7Gate,std::nullopt};if(environment.transportRootCost)context.transportRootCostSource=[&](){return environment.transportRootCost(n.x,n.y);};if(!UpdateRciGrowthTile(n.city,n.state,n.random,n.x,n.y,context,resources.rci,error))return fail();}
        else if(zone==7){TileDirtyEffects e;if(!UpdateMilitaryGrowthTile(n.city,n.state,n.random,n.runtime,n.x,n.y,environment.tile,resources.special,e,error))return fail();if(e.activeInvalidations)output.military=e;}
        else if(zone==8||zone==9){EntityCreationEffects e;if(!UpdatePortGrowthTile(n.city,n.state,n.vehicles,n.random,n.runtime,n.x,n.y,environment.tile,resources.special,e,error))return fail();if(e.activeInvalidations||e.shipSound)output.port=e;}
        else if(zone==0){using namespace growth_detail;
            if(id<0x1d){}
            else if(Road(id)||Rail(id)||(Bridge(id)&&!Highway(id))){if(!UpdateGrowthRoadRailBridgeWear(n.city,n.state,n.random,n.x,n.y,error))return fail();}
            else if(id==0xed||id==0xf8){if(!UpdateGrowthVehicleTile(n.city,n.state,n.vehicles,n.random,n.x,n.y,resources.vehicles,error))return fail();}
            else if(id>=0xfb&&id<=0xfe){if(!UpdateGrowthMetadataTile(n.city,n.random,n.x,n.y,error))return fail();}
            else maintenance=true;
        }else maintenance=true;
        if(maintenance){n.child=GrowthMaintenanceOperation::Begin(n.city,n.state,n.random,n.runtime,{n.x,n.y},n.context.receiver,error);if(!n.child)return fail();++n.summary.maintenanceInvocations;n.stage=GrowthScanStage::Maintenance;
            if(!n.child->Advance(environment.notices,error))return fail();if(n.child->Stage()==GrowthMaintenanceStage::Complete&&!n.FinishMaintenance(error))return fail();
        }else if(output.military||output.port)n.stage=GrowthScanStage::TileEffects;else n.FinishTile();
        effects=output;error.clear();return true;
    }catch(...){n.stage=GrowthScanStage::Failed;throw;}
}
bool GrowthScanOperation::ResumeAfterTileEffects(std::string& error){if(impl_->stage!=GrowthScanStage::TileEffects){error="Growth scan has no pending tile effects";return false;}impl_->FinishTile();error.clear();return true;}
CityModel& GrowthScanOperation::City(){impl_->Working();return impl_->child->City();}
SimulationState& GrowthScanOperation::State(){impl_->Working();return impl_->child->State();}
Random& GrowthScanOperation::Streams(){impl_->Working();return impl_->child->Streams();}
DirtyRedrawRuntime& GrowthScanOperation::Runtime(){impl_->Working();return impl_->child->Runtime();}
EntityCreationRuntime& GrowthScanOperation::Vehicles(){impl_->Working();return impl_->vehicles;}
const CityModel& GrowthScanOperation::City()const{impl_->Readable();return impl_->child?std::as_const(*impl_->child).City():impl_->city;}
const SimulationState& GrowthScanOperation::State()const{impl_->Readable();return impl_->child?std::as_const(*impl_->child).State():impl_->state;}
const Random& GrowthScanOperation::Streams()const{impl_->Readable();return impl_->child?std::as_const(*impl_->child).Streams():impl_->random;}
const DirtyRedrawRuntime& GrowthScanOperation::Runtime()const{impl_->Readable();return impl_->child?std::as_const(*impl_->child).Runtime():impl_->runtime;}
const EntityCreationRuntime& GrowthScanOperation::Vehicles()const{impl_->Readable();return impl_->vehicles;}
#define SCAN_CHILD(call) auto& n=*impl_;if(n.stage!=GrowthScanStage::Maintenance||!n.child){error="Growth scan has no active maintenance continuation";return false;}return n.child->call
bool GrowthScanOperation::ResumeAfterCenter(std::string& error){SCAN_CHILD(ResumeAfterCenter(error));}
bool GrowthScanOperation::StartRemoval(RemovalReceiver receiver,std::uint16_t zoom,const RemovalEnvironment& environment,const BuildingCatalog& catalog,const EntityDirtyTables& entities,std::string& error){SCAN_CHILD(StartRemoval(receiver,zoom,environment,catalog,entities,error));}
bool GrowthScanOperation::ResumeAfterPresent(std::string& error){SCAN_CHILD(ResumeAfterPresent(error));}
bool GrowthScanOperation::ResumeAfterWait(std::string& error){SCAN_CHILD(ResumeAfterWait(error));}
bool GrowthScanOperation::ResumeAfterFrontend(std::string& error){SCAN_CHILD(ResumeAfterFrontend(error));}
bool GrowthScanOperation::StartNestedRemoval(RemovalReceiver receiver,std::uint16_t zoom,const RemovalEnvironment& environment,const BuildingCatalog& catalog,const EntityDirtyTables& entities,std::string& error){SCAN_CHILD(StartNestedRemoval(receiver,zoom,environment,catalog,entities,error));}
bool GrowthScanOperation::FinishNestedRemoval(RemovalReceiver receiver,const RemovalEnvironment& environment,const TerrainReconstructionTables& terrain,std::string& error){SCAN_CHILD(FinishNestedRemoval(receiver,environment,terrain,error));}
bool GrowthScanOperation::FinishRemoval(std::string& error){SCAN_CHILD(FinishRemoval(error));}
#undef SCAN_CHILD
bool GrowthScanOperation::AdvanceRemoval(const RemovalEnvironment& environment,const RemovalResources& resources,RemovalStepEffects& effects,std::string& error){
    auto& n=*impl_;if(n.stage!=GrowthScanStage::Maintenance||!n.child){error="Growth scan has no active maintenance continuation";return false;}
    try{const auto ok=n.child->AdvanceRemoval(environment,resources,effects,error);if(!ok&&n.child->Stage()==GrowthMaintenanceStage::Failed)n.stage=GrowthScanStage::Failed;return ok;}catch(...){n.stage=GrowthScanStage::Failed;throw;}
}
bool GrowthScanOperation::Commit(CityModel& city,SimulationState& state,Random& random,EntityCreationRuntime& vehicles,DirtyRedrawRuntime& runtime,std::string& error){
    auto& n=*impl_;if(n.stage!=GrowthScanStage::Complete){error="Growth scan is not complete";return false;}city=std::move(n.city);state=std::move(n.state);random=n.random;vehicles=n.vehicles;runtime=n.runtime;n.stage=GrowthScanStage::Committed;error.clear();return true;
}
}
