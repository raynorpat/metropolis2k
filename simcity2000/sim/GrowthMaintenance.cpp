#include "sim/GrowthMaintenance.h"
#include "sim/GrowthClassification.h"
#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include "sim/MapLayers.h"
#include "sim/Funding.h"
#include "sim/UndergroundEdits.h"
#include <stdexcept>
#include <utility>
namespace sc2k::sim {
struct GrowthMaintenanceOperation::Impl {
    CityModel city;SimulationState state;Random random;DirtyRedrawRuntime runtime;RemovalCalls calls;
    GrowthMaintenanceInput input;RemovalReceiver receiver;GrowthMaintenanceEffects effects;
    GrowthMaintenanceStage stage=GrowthMaintenanceStage::Ready;std::uint8_t original=0,zone=0;bool highway=false,afterRemoval=false;
    void Readable()const{if(stage==GrowthMaintenanceStage::Failed||stage==GrowthMaintenanceStage::Committed)throw std::logic_error("Growth maintenance owners are sealed");}
    void Working()const{
        Readable();if(stage==GrowthMaintenanceStage::NeedsCenter)return;
        if(stage==GrowthMaintenanceStage::Removing&&calls.Active()){const auto s=calls.Active()->Stage();if(s!=RemovalStage::Ready&&s!=RemovalStage::Complete&&s!=RemovalStage::Failed&&s!=RemovalStage::Committed)return;}
        throw std::logic_error("Growth maintenance mutable owners require a callback boundary");
    }
};
GrowthMaintenanceOperation::GrowthMaintenanceOperation():impl_(std::make_unique<Impl>()){}
GrowthMaintenanceOperation::~GrowthMaintenanceOperation()=default;
std::unique_ptr<GrowthMaintenanceOperation> GrowthMaintenanceOperation::Begin(const CityModel& city,const SimulationState& state,const Random& random,const DirtyRedrawRuntime& runtime,
    GrowthMaintenanceInput input,RemovalReceiver receiver,std::string& error){
    const auto index=TileIndex(input.x,input.y);if(!index){error="Growth maintenance requires owned coordinates";return {};}
    const auto zone=city.xzon[*index]&15;const auto id=city.xbld[*index];using namespace growth_detail;
    if((zone!=0&&zone<10)||(zone==0&&(Road(id)||Rail(id)||(Bridge(id)&&!Highway(id))||id==0xed||id==0xf8||(id>=0xfb&&id<=0xfe)))){error="Growth tile belongs to a different helper";return {};}
    auto result=std::unique_ptr<GrowthMaintenanceOperation>(new GrowthMaintenanceOperation);auto& n=*result->impl_;
    n.city=city;n.state=state;n.random=random;n.runtime=runtime;n.input=input;n.receiver=receiver;n.zone=static_cast<std::uint8_t>(zone);n.original=id;n.highway=zone==0&&Highway(id);error.clear();return result;
}
GrowthMaintenanceStage GrowthMaintenanceOperation::Stage()const{return impl_->stage;}
const GrowthMaintenanceEffects& GrowthMaintenanceOperation::Effects()const{return impl_->effects;}
std::optional<std::array<std::int16_t,2>> GrowthMaintenanceOperation::PendingCenter()const{return impl_->stage==GrowthMaintenanceStage::NeedsCenter?std::optional<std::array<std::int16_t,2>>({impl_->input.x,impl_->input.y}):std::nullopt;}
std::optional<GrowthRemovalRequest> GrowthMaintenanceOperation::PendingRemoval()const{return impl_->stage==GrowthMaintenanceStage::NeedsRemoval?std::optional<GrowthRemovalRequest>{{impl_->receiver,impl_->input.x,impl_->input.y,impl_->highway}}:std::nullopt;}
bool GrowthMaintenanceOperation::Advance(const NoticeInsertionInputs& notices,std::string& error){
    auto& n=*impl_;if(n.stage!=GrowthMaintenanceStage::Ready){error="Growth maintenance is not ready";return false;}
    try{
        const auto fail=[&](){n.stage=GrowthMaintenanceStage::Failed;return false;};
        if(n.afterRemoval){if(!InsertNotice(n.state.messages,notices,39,0,error))return fail();n.effects.noticeCalled=true;n.stage=GrowthMaintenanceStage::Complete;error.clear();return true;}
        if(n.zone==0&&n.original<0x1d){n.stage=GrowthMaintenanceStage::Complete;error.clear();return true;}
        ++n.effects.admissionDraws[2];if(n.random.Feedback(128)!=0){n.stage=GrowthMaintenanceStage::Complete;error.clear();return true;}
        if(n.zone==0&&!n.highway){n.stage=GrowthMaintenanceStage::Complete;error.clear();return true;}
        const auto index=*TileIndex(n.input.x,n.input.y);
        if(n.zone!=0){if(!n.city.xund){error="Underground maintenance requires retained XUND";return fail();}if(!growth_detail::Underground((*n.city.xund)[index])){n.stage=GrowthMaintenanceStage::Complete;error.clear();return true;}}
        const auto account=n.highway?12:14;const auto rule=n.highway?MaintenanceRule::WeatherSensitive:MaintenanceRule::Ordinary;
        auto decision=MaintenanceFunding(n.state.accounts[account].rate,rule,n.input.x,n.input.y,n.state.weather.supportB);
        if(decision==MaintenanceDecision::DrawRequired){++n.effects.admissionDraws[1];decision=MaintenanceFunding(n.state.accounts[account].rate,rule,n.input.x,n.input.y,n.state.weather.supportB,n.random.Crt());}
        if(decision==MaintenanceDecision::Preserve)n.stage=GrowthMaintenanceStage::Complete;
        else if(n.highway)n.stage=GrowthMaintenanceStage::NeedsCenter;
        else if((*n.city.xund)[index]==35)n.stage=GrowthMaintenanceStage::NeedsRemoval;
        else{if(!ReplaceUndergroundTile(n.city,n.state,n.input.x,n.input.y,0,error))return fail();n.effects.undergroundWrite=true;n.stage=GrowthMaintenanceStage::Complete;}
        error.clear();return true;
    }catch(...){n.stage=GrowthMaintenanceStage::Failed;throw;}
}
bool GrowthMaintenanceOperation::ResumeAfterCenter(std::string& error){if(impl_->stage!=GrowthMaintenanceStage::NeedsCenter){error="Growth maintenance has no pending Center";return false;}impl_->stage=GrowthMaintenanceStage::NeedsRemoval;error.clear();return true;}
CityModel& GrowthMaintenanceOperation::City(){impl_->Working();return impl_->calls.Active()?impl_->calls.City():impl_->city;}
const CityModel& GrowthMaintenanceOperation::City()const{impl_->Readable();return impl_->calls.Active()?std::as_const(impl_->calls).City():impl_->city;}
SimulationState& GrowthMaintenanceOperation::State(){impl_->Working();return impl_->calls.Active()?impl_->calls.State():impl_->state;}
const SimulationState& GrowthMaintenanceOperation::State()const{impl_->Readable();return impl_->calls.Active()?std::as_const(impl_->calls).State():impl_->state;}
Random& GrowthMaintenanceOperation::Streams(){impl_->Working();return impl_->calls.Active()?impl_->calls.Streams():impl_->random;}
const Random& GrowthMaintenanceOperation::Streams()const{impl_->Readable();return impl_->calls.Active()?std::as_const(impl_->calls).Streams():impl_->random;}
DirtyRedrawRuntime& GrowthMaintenanceOperation::Runtime(){impl_->Working();return impl_->calls.Active()?impl_->calls.Runtime():impl_->runtime;}
const DirtyRedrawRuntime& GrowthMaintenanceOperation::Runtime()const{impl_->Readable();return impl_->calls.Active()?std::as_const(impl_->calls).Runtime():impl_->runtime;}
bool GrowthMaintenanceOperation::StartRemoval(RemovalReceiver receiver,std::uint16_t zoom,const RemovalEnvironment& environment,const BuildingCatalog& catalog,const EntityDirtyTables& entities,std::string& error){
    auto& n=*impl_;if(n.stage!=GrowthMaintenanceStage::NeedsRemoval||receiver.receiverToken!=n.receiver.receiverToken||receiver.mainReceiver!=n.receiver.mainReceiver){error="Growth removal requires its captured pass receiver";return false;}
    if(!n.calls.StartRoot(n.city,n.state,n.random,n.runtime,{n.input.x,n.input.y,zoom,n.highway,n.receiver.mainReceiver},receiver,environment,catalog,entities,error))return false;
    n.stage=GrowthMaintenanceStage::Removing;error.clear();return true;
}
const RemovalOperation* GrowthMaintenanceOperation::Removal()const{return impl_->calls.Active();}
std::uint64_t GrowthMaintenanceOperation::RemovalCallId()const{return impl_->calls.Id();}
std::size_t GrowthMaintenanceOperation::RemovalDepth()const{return impl_->calls.Depth();}
std::optional<RemovalReceiver> GrowthMaintenanceOperation::RemovalView()const{return impl_->calls.View();}
std::optional<RemovalReceiver> GrowthMaintenanceOperation::RemovalReturnView()const{return impl_->calls.ReturnView();}
bool GrowthMaintenanceOperation::AdvanceRemoval(const RemovalEnvironment& environment,const RemovalResources& resources,RemovalStepEffects& effects,std::string& error){
    auto& n=*impl_;if(n.stage!=GrowthMaintenanceStage::Removing){error="Growth has no active removal call";return false;}
    try{
        if(!n.calls.Advance(environment,resources,effects,error)){if(n.calls.Active()&&n.calls.Active()->Stage()==RemovalStage::Failed)n.stage=GrowthMaintenanceStage::Failed;return false;}
        n.effects.removalDraws=n.calls.Draws();error.clear();return true;
    }catch(...){n.stage=GrowthMaintenanceStage::Failed;throw;}
}
bool GrowthMaintenanceOperation::ResumeAfterPresent(std::string& error){if(impl_->stage!=GrowthMaintenanceStage::Removing){error="Growth has no active removal call";return false;}return impl_->calls.ResumeAfterPresent(error);}
bool GrowthMaintenanceOperation::ResumeAfterWait(std::string& error){if(impl_->stage!=GrowthMaintenanceStage::Removing){error="Growth has no active removal call";return false;}return impl_->calls.ResumeAfterWait(error);}
bool GrowthMaintenanceOperation::ResumeAfterFrontend(std::string& error){if(impl_->stage!=GrowthMaintenanceStage::Removing){error="Growth has no active removal call";return false;}return impl_->calls.ResumeAfterFrontend(error);}
bool GrowthMaintenanceOperation::StartNestedRemoval(RemovalReceiver receiver,std::uint16_t zoom,const RemovalEnvironment& environment,const BuildingCatalog& catalog,const EntityDirtyTables& entities,std::string& error){
    if(impl_->stage!=GrowthMaintenanceStage::Removing){error="Growth has no active removal call";return false;}
    return impl_->calls.StartNested(receiver,zoom,environment,catalog,entities,error);
}
bool GrowthMaintenanceOperation::FinishNestedRemoval(RemovalReceiver receiver,const RemovalEnvironment& environment,const TerrainReconstructionTables& terrain,std::string& error){
    if(impl_->stage!=GrowthMaintenanceStage::Removing){error="Growth has no active removal call";return false;}
    return impl_->calls.FinishNested(receiver,environment,terrain,error);
}
bool GrowthMaintenanceOperation::FinishRemoval(std::string& error){
    auto& n=*impl_;if(n.stage!=GrowthMaintenanceStage::Removing){error="Growth has no active removal call";return false;}
    if(!n.calls.FinishRoot(n.city,n.state,n.random,n.runtime,error))return false;
    n.afterRemoval=n.highway;n.stage=n.highway?GrowthMaintenanceStage::Ready:GrowthMaintenanceStage::Complete;error.clear();return true;
}
bool GrowthMaintenanceOperation::Commit(CityModel& city,SimulationState& state,Random& random,DirtyRedrawRuntime& runtime,GrowthMaintenanceEffects& effects,std::string& error){
    auto& n=*impl_;if(n.stage!=GrowthMaintenanceStage::Complete){error="Growth maintenance is not complete";return false;}
    city=std::move(n.city);state=std::move(n.state);random=n.random;runtime=n.runtime;effects=n.effects;n.stage=GrowthMaintenanceStage::Committed;error.clear();return true;
}
}
