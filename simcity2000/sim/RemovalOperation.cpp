#include "sim/RemovalOperation.h"
#include "sim/BuildingCatalog.h"
#include "sim/BridgeSegment.h"
#include "sim/MapLayers.h"
#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include <stdexcept>
#include <type_traits>
#include <utility>
namespace sc2k::sim {
namespace {
struct Noop {
    CityModel city;SimulationState state;Random random;DirtyRedrawRuntime runtime;
    RemovalStage stage=RemovalStage::Ready;
    Noop(const CityModel& c,const SimulationState& s,const Random& r,const DirtyRedrawRuntime& d):city(c),state(s),random(r),runtime(d){}
};
std::int16_t Word(int v){const auto n=static_cast<std::uint16_t>(v);return static_cast<std::int16_t>(n<32768?int(n):int(n)-65536);}
template<class T> RemovalStage StageOf(const T& op){
    const auto s=op.Stage();using S=decltype(s);
    if(s==S::Ready)return RemovalStage::Ready;
    if(s==S::Waiting)return RemovalStage::Waiting;
    if(s==S::Complete)return RemovalStage::Complete;
    if(s==S::Failed)return RemovalStage::Failed;
    if(s==S::Committed)return RemovalStage::Committed;
    if constexpr(std::is_same_v<T,BridgeRemovalOperation>){
        if(s==S::NestedRemoval)return RemovalStage::NestedRemoval;
        if(s==S::ChildReturnPending)return RemovalStage::ChildReturnPending;
    }else {
        if(s==S::Presenting)return RemovalStage::Presenting;
        if constexpr(std::is_same_v<T,OrdinaryRemovalOperation>)if(s==S::Frontend)return RemovalStage::Frontend;
    }
    throw std::logic_error("Unknown removal stage");
}
}
struct RemovalOperation::Impl {
    std::variant<std::unique_ptr<Noop>,std::unique_ptr<BridgeRemovalOperation>,std::unique_ptr<TunnelRemovalOperation>,std::unique_ptr<PortClusterRemovalOperation>,std::unique_ptr<OrdinaryRemovalOperation>> owner;
    RemovalEntryEffects entry;bool faulted=false;
};
RemovalOperation::RemovalOperation():impl_(std::make_unique<Impl>()){}
RemovalOperation::~RemovalOperation()=default;
std::unique_ptr<RemovalOperation> RemovalOperation::Begin(const CityModel& city,const SimulationState& state,const Random& random,const DirtyRedrawRuntime& runtime,
    RemovalInput input,const RemovalEnvironment& env,const BuildingCatalog& catalog,const EntityDirtyTables& entities,std::string& error){
    const auto index=TileIndex(input.x,input.y);if(!index){error="Removal requires owned input coordinates";return {};}
    auto result=std::unique_ptr<RemovalOperation>(new RemovalOperation);auto& n=*result->impl_;const auto original=city.xbld[*index];
    if(original<6){n.owner=std::make_unique<Noop>(city,state,random,runtime);error.clear();return result;}
    const auto origin=catalog.QueryRemovalOrigin(city,input.x,input.y,state.controls.rotation);
    if(!origin||origin->size<0||origin->size>4){error="Removal footprint is unavailable or unsupported";return {};}
    bool bridge=origin->size==1&&((original>=0x51&&original<=0x5c)||original==0x6a||original==0x6b);
    if(origin->size==2){const auto segment=QueryBridgeSegment(city,Word(origin->x),Word(origin->y-1));
        if(!segment){error="Removal bridge classifier reaches unsafe storage";return {};}bridge=*segment>12;}
    auto tile=env.tile;tile.rotation=state.controls.rotation;
    if(bridge){auto op=BridgeRemovalOperation::Begin(city,state,random,runtime,{input.x,input.y,input.receiverZoom,input.animated,input.mainReceiver},
        {tile,env.redraw,{state.controls.mode,state.waterLevel,env.activeViewToken}},catalog,entities,error);if(!op)return {};n.owner=std::move(op);}
    else if(original>=0xdd&&original<=0xe0){auto op=PortClusterRemovalOperation::Begin(city,state,random,runtime,{input.x,input.y,input.receiverZoom,input.animated,input.mainReceiver},{tile,env.redraw},catalog,entities,error);if(!op)return {};n.owner=std::move(op);}
    else if(original>=0x3f&&original<=0x42){auto op=TunnelRemovalOperation::Begin(city,state,random,runtime,{input.x,input.y,input.receiverZoom,input.animated,input.mainReceiver},{tile,env.redraw},entities,error);if(!op)return {};n.owner=std::move(op);}
    else {auto op=OrdinaryRemovalOperation::Begin(city,state,random,runtime,input,{tile,env.redraw},catalog,entities,error);if(!op)return {};n.owner=std::move(op);}
    std::visit([&](const auto& ptr){using T=std::decay_t<decltype(*ptr)>;if constexpr(!std::is_same_v<T,Noop>){const auto& e=ptr->EntryEffects();n.entry={e.acquireBitmapBuffer,e.entity};}},n.owner);
    error.clear();return result;
}
RemovalRoute RemovalOperation::Route()const{return std::visit([](const auto& p){using T=std::decay_t<decltype(*p)>;
    if constexpr(std::is_same_v<T,Noop>)return RemovalRoute::Noop;
    else if constexpr(std::is_same_v<T,BridgeRemovalOperation>)return RemovalRoute::Bridge;
    else if constexpr(std::is_same_v<T,TunnelRemovalOperation>)return RemovalRoute::Tunnel;
    else if constexpr(std::is_same_v<T,PortClusterRemovalOperation>)return RemovalRoute::Port;
    else return RemovalRoute::Ordinary;
},impl_->owner);}
RemovalStage RemovalOperation::Stage()const{if(impl_->faulted)return RemovalStage::Failed;return std::visit([](const auto& p){using T=std::decay_t<decltype(*p)>;if constexpr(std::is_same_v<T,Noop>)return p->stage;else return StageOf(std::as_const(*p));},impl_->owner);}
const RemovalEntryEffects& RemovalOperation::EntryEffects()const{return impl_->entry;}
CityModel& RemovalOperation::City(){
    const auto stage=Stage();if(stage!=RemovalStage::Presenting&&stage!=RemovalStage::Waiting&&stage!=RemovalStage::Frontend&&stage!=RemovalStage::NestedRemoval&&stage!=RemovalStage::ChildReturnPending)throw std::logic_error("Removal mutable owners require a callback boundary");
    return std::visit([](auto& p)->CityModel&{using T=std::decay_t<decltype(*p)>;if constexpr(std::is_same_v<T,Noop>)return p->city;else return p->City();},impl_->owner);
}
const CityModel& RemovalOperation::City()const{
    if(Stage()==RemovalStage::Failed||Stage()==RemovalStage::Committed)throw std::logic_error("Removal owners are sealed");
    return std::visit([](const auto& p)->const CityModel&{using T=std::decay_t<decltype(*p)>;if constexpr(std::is_same_v<T,Noop>)return p->city;else return std::as_const(*p).City();},impl_->owner);
}
SimulationState& RemovalOperation::State(){
    const auto stage=Stage();if(stage!=RemovalStage::Presenting&&stage!=RemovalStage::Waiting&&stage!=RemovalStage::Frontend&&stage!=RemovalStage::NestedRemoval&&stage!=RemovalStage::ChildReturnPending)throw std::logic_error("Removal mutable owners require a callback boundary");
    return std::visit([](auto& p)->SimulationState&{using T=std::decay_t<decltype(*p)>;if constexpr(std::is_same_v<T,Noop>)return p->state;else return p->State();},impl_->owner);
}
const SimulationState& RemovalOperation::State()const{
    if(Stage()==RemovalStage::Failed||Stage()==RemovalStage::Committed)throw std::logic_error("Removal owners are sealed");
    return std::visit([](const auto& p)->const SimulationState&{using T=std::decay_t<decltype(*p)>;if constexpr(std::is_same_v<T,Noop>)return p->state;else return std::as_const(*p).State();},impl_->owner);
}
Random& RemovalOperation::Streams(){
    const auto stage=Stage();if(stage!=RemovalStage::Presenting&&stage!=RemovalStage::Waiting&&stage!=RemovalStage::Frontend&&stage!=RemovalStage::NestedRemoval&&stage!=RemovalStage::ChildReturnPending)throw std::logic_error("Removal mutable owners require a callback boundary");
    return std::visit([](auto& p)->Random&{using T=std::decay_t<decltype(*p)>;if constexpr(std::is_same_v<T,Noop>)return p->random;else return p->Streams();},impl_->owner);
}
const Random& RemovalOperation::Streams()const{
    if(Stage()==RemovalStage::Failed||Stage()==RemovalStage::Committed)throw std::logic_error("Removal owners are sealed");
    return std::visit([](const auto& p)->const Random&{using T=std::decay_t<decltype(*p)>;if constexpr(std::is_same_v<T,Noop>)return p->random;else return std::as_const(*p).Streams();},impl_->owner);
}
DirtyRedrawRuntime& RemovalOperation::Runtime(){
    const auto stage=Stage();if(stage!=RemovalStage::Presenting&&stage!=RemovalStage::Waiting&&stage!=RemovalStage::Frontend&&stage!=RemovalStage::NestedRemoval&&stage!=RemovalStage::ChildReturnPending)throw std::logic_error("Removal mutable owners require a callback boundary");
    return std::visit([](auto& p)->DirtyRedrawRuntime&{using T=std::decay_t<decltype(*p)>;if constexpr(std::is_same_v<T,Noop>)return p->runtime;else return p->Runtime();},impl_->owner);
}
const DirtyRedrawRuntime& RemovalOperation::Runtime()const{
    if(Stage()==RemovalStage::Failed||Stage()==RemovalStage::Committed)throw std::logic_error("Removal owners are sealed");
    return std::visit([](const auto& p)->const DirtyRedrawRuntime&{using T=std::decay_t<decltype(*p)>;if constexpr(std::is_same_v<T,Noop>)return p->runtime;else return std::as_const(*p).Runtime();},impl_->owner);
}
const TerrainReconstructionContinuation& RemovalOperation::PendingRemoval()const{
    if(Stage()!=RemovalStage::NestedRemoval)throw std::logic_error("Removal has no pending child");
    return std::get<std::unique_ptr<BridgeRemovalOperation>>(impl_->owner)->PendingRemoval();
}
bool RemovalOperation::Advance(const RemovalEnvironment& env,const RemovalResources& r,RemovalStepEffects& effects,std::string& error){
    if(Stage()!=RemovalStage::Ready){error="Removal is not ready";return false;}
    try {
        auto tile=env.tile;const auto& state=std::as_const(*this).State();tile.rotation=state.controls.rotation;
        RemovalStepEffects output;
        const bool ok=std::visit([&](auto& p){using T=std::decay_t<decltype(*p)>;
            if constexpr(std::is_same_v<T,Noop>){p->stage=RemovalStage::Complete;return true;}
            else if constexpr(std::is_same_v<T,BridgeRemovalOperation>){BridgeRemovalStepEffects step;if(!p->Advance({tile,env.redraw,{state.controls.mode,state.waterLevel,env.activeViewToken}},{r.tiles,r.entities,r.names,r.sprites,r.metrics,r.terrain},step,error))return false;output=std::move(step);return true;}
            else if constexpr(std::is_same_v<T,TunnelRemovalOperation>){TunnelRemovalStepEffects step;if(!p->Advance({tile,env.redraw},{r.tiles,r.entities,r.names,r.sprites,r.metrics},step,error))return false;output=std::move(step);return true;}
            else if constexpr(std::is_same_v<T,PortClusterRemovalOperation>){PortClusterRemovalStepEffects step;if(!p->Advance({tile,env.redraw},{r.tiles,r.entities,r.names,r.sprites,r.metrics},step,error))return false;output=std::move(step);return true;}
            else {OrdinaryRemovalStepEffects step;if(!p->Advance({tile,env.redraw},r,step,error))return false;output=std::move(step);return true;}
        },impl_->owner);
        if(!ok){impl_->faulted=true;return false;}effects=std::move(output);error.clear();return true;
    }catch(...){impl_->faulted=true;throw;}
}
bool RemovalOperation::ResumeAfterPresent(std::string& error){
    if(Stage()!=RemovalStage::Presenting){error="Removal is not at the requested callback boundary";return false;}
    return std::visit([&](auto& p){using T=std::decay_t<decltype(*p)>;if constexpr(std::is_same_v<T,TunnelRemovalOperation>||std::is_same_v<T,PortClusterRemovalOperation>||std::is_same_v<T,OrdinaryRemovalOperation>)return p->ResumeAfterPresent(error);else return false;},impl_->owner);
}
bool RemovalOperation::ResumeAfterWait(std::string& error){
    if(Stage()!=RemovalStage::Waiting){error="Removal is not at the requested callback boundary";return false;}
    return std::visit([&](auto& p){using T=std::decay_t<decltype(*p)>;if constexpr(std::is_same_v<T,BridgeRemovalOperation>||std::is_same_v<T,TunnelRemovalOperation>||std::is_same_v<T,PortClusterRemovalOperation>||std::is_same_v<T,OrdinaryRemovalOperation>)return p->ResumeAfterWait(error);else return false;},impl_->owner);
}
bool RemovalOperation::ResumeAfterFrontend(std::string& error){
    if(Stage()!=RemovalStage::Frontend){error="Removal is not at the requested callback boundary";return false;}
    return std::visit([&](auto& p){using T=std::decay_t<decltype(*p)>;if constexpr(std::is_same_v<T,OrdinaryRemovalOperation>)return p->ResumeAfterFrontend(error);else return false;},impl_->owner);
}
bool RemovalOperation::ResumeAfterNestedRemoval(const RemovalEnvironment& env,const TerrainReconstructionTables& terrain,std::string& error){
    if(Stage()!=RemovalStage::NestedRemoval&&Stage()!=RemovalStage::ChildReturnPending){error="Removal is not returning from a child";return false;}
    const auto& state=std::as_const(*this).State();auto tile=env.tile;tile.rotation=state.controls.rotation;
    return std::get<std::unique_ptr<BridgeRemovalOperation>>(impl_->owner)->ResumeAfterNestedRemoval({tile,env.redraw,{state.controls.mode,state.waterLevel,env.activeViewToken}},terrain,error);
}
bool RemovalOperation::Commit(CityModel& city,SimulationState& state,Random& random,DirtyRedrawRuntime& runtime,std::string& error){
    if(Stage()!=RemovalStage::Complete){error="Removal is not complete";return false;}
    return std::visit([&](auto& p){using T=std::decay_t<decltype(*p)>;if constexpr(std::is_same_v<T,Noop>){city=std::move(p->city);state=std::move(p->state);random=p->random;runtime=p->runtime;p->stage=RemovalStage::Committed;error.clear();return true;}else return p->Commit(city,state,random,runtime,error);},impl_->owner);
}
}
