#include "sim/RemovalCalls.h"
#include <limits>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>
namespace sc2k::sim {
struct RemovalCalls::Impl {
    struct Frame {std::uint64_t id;RemovalReceiver receiver;std::unique_ptr<RemovalOperation> operation;};
    std::vector<Frame> frames;std::uint64_t next=1;std::array<std::uint32_t,3> draws{};
    RemovalOperation* Active()const{return frames.empty()?nullptr:frames.back().operation.get();}
    RemovalOperation& Required()const{if(!Active())throw std::logic_error("No active removal call");return *Active();}
};
RemovalCalls::RemovalCalls():impl_(std::make_unique<Impl>()){}
RemovalCalls::~RemovalCalls()=default;
const RemovalOperation* RemovalCalls::Active()const{return impl_->Active();}
std::uint64_t RemovalCalls::Id()const{return impl_->frames.empty()?0:impl_->frames.back().id;}
std::size_t RemovalCalls::Depth()const{return impl_->frames.size();}
std::optional<RemovalReceiver> RemovalCalls::View()const{return impl_->frames.empty()?std::nullopt:std::optional<RemovalReceiver>(impl_->frames.back().receiver);}
std::optional<RemovalReceiver> RemovalCalls::ReturnView()const{
    if(Active()&&Active()->Stage()==RemovalStage::ChildReturnPending)return impl_->frames.back().receiver;
    if(impl_->frames.size()>1)return impl_->frames[impl_->frames.size()-2].receiver;
    return std::nullopt;
}
const std::array<std::uint32_t,3>& RemovalCalls::Draws()const{return impl_->draws;}
bool RemovalCalls::StartRoot(const CityModel& city,const SimulationState& state,const Random& random,const DirtyRedrawRuntime& runtime,
    RemovalInput input,RemovalReceiver receiver,const RemovalEnvironment& environment,const BuildingCatalog& catalog,const EntityDirtyTables& entities,std::string& error){
    auto& n=*impl_;
    if(n.Active()||!receiver.receiverToken||input.mainReceiver!=receiver.mainReceiver){error="Root removal requires an empty owner and matching receiver identity";return false;}
    if(n.next==std::numeric_limits<std::uint64_t>::max()){error="Removal call identity exhausted";return false;}
    n.frames.reserve(1);auto child=RemovalOperation::Begin(city,state,random,runtime,input,environment,catalog,entities,error);if(!child)return false;
    n.frames.push_back({n.next,receiver,std::move(child)});++n.next;error.clear();return true;
}
CityModel& RemovalCalls::City(){return impl_->Required().City();}
const CityModel& RemovalCalls::City()const{return std::as_const(impl_->Required()).City();}
SimulationState& RemovalCalls::State(){return impl_->Required().State();}
const SimulationState& RemovalCalls::State()const{return std::as_const(impl_->Required()).State();}
Random& RemovalCalls::Streams(){return impl_->Required().Streams();}
const Random& RemovalCalls::Streams()const{return std::as_const(impl_->Required()).Streams();}
DirtyRedrawRuntime& RemovalCalls::Runtime(){return impl_->Required().Runtime();}
const DirtyRedrawRuntime& RemovalCalls::Runtime()const{return std::as_const(impl_->Required()).Runtime();}
bool RemovalCalls::Advance(const RemovalEnvironment& environment,const RemovalResources& resources,RemovalStepEffects& effects,std::string& error){
    auto& n=*impl_;if(!n.Active()){error="No active removal call";return false;}
    if(!n.Active()->Advance(environment,resources,effects,error))return false;
    std::visit([&](const auto& step){using T=std::decay_t<decltype(step)>;
        if constexpr(!std::is_same_v<T,std::monostate>){
            if constexpr(std::is_same_v<T,OrdinaryRemovalStepEffects>){if(step.frame)n.draws[1]+=step.frame->crtDraws;if(step.footprint)n.draws[1]+=step.footprint->crtDraws;}
            else if constexpr(std::is_same_v<T,BridgeRemovalStepEffects>){for(const auto& span:step.spans)n.draws[1]+=span.crtDraws;}
            else n.draws[1]+=step.crtDraws;
            if(step.redraw){n.draws[1]+=step.redraw->redraw.overlay.crtDraws;n.draws[2]+=step.redraw->redraw.overlay.feedbackDraws;}
        }
    },effects);
    error.clear();return true;
}
bool RemovalCalls::ResumeAfterPresent(std::string& error){if(!impl_->Active()){error="No active removal call";return false;}return impl_->Active()->ResumeAfterPresent(error);}
bool RemovalCalls::ResumeAfterWait(std::string& error){if(!impl_->Active()){error="No active removal call";return false;}return impl_->Active()->ResumeAfterWait(error);}
bool RemovalCalls::ResumeAfterFrontend(std::string& error){if(!impl_->Active()){error="No active removal call";return false;}return impl_->Active()->ResumeAfterFrontend(error);}
bool RemovalCalls::StartNested(RemovalReceiver receiver,std::uint16_t zoom,const RemovalEnvironment& environment,const BuildingCatalog& catalog,const EntityDirtyTables& entities,std::string& error){
    auto& n=*impl_;
    if(!n.Active()||n.Active()->Stage()!=RemovalStage::NestedRemoval){error="Removal has no pending nested call";return false;}
    const auto& request=n.Active()->PendingRemoval();
    if(!receiver.receiverToken||receiver.receiverToken!=request.ViewToken()){error="Nested removal requires the captured receiver";return false;}
    if(n.next==std::numeric_limits<std::uint64_t>::max()){error="Removal call identity exhausted";return false;}
    n.frames.reserve(n.frames.size()+1);const auto& parent=std::as_const(*n.Active());
    auto child=RemovalOperation::Begin(parent.City(),parent.State(),parent.Streams(),parent.Runtime(),{request.X(),request.Y(),zoom,true,receiver.mainReceiver},environment,catalog,entities,error);
    if(!child)return false;
    n.frames.push_back({n.next,receiver,std::move(child)});++n.next;error.clear();return true;
}
bool RemovalCalls::FinishNested(RemovalReceiver receiver,const RemovalEnvironment& environment,const TerrainReconstructionTables& terrain,std::string& error){
    auto& n=*impl_;if(!n.Active()){error="Removal has no active nested return";return false;}
    const auto target=ReturnView();if(!target||receiver.receiverToken!=target->receiverToken||receiver.mainReceiver!=target->mainReceiver){error="Nested return requires the parent receiver";return false;}
    if(n.Active()->Stage()==RemovalStage::ChildReturnPending)return n.Active()->ResumeAfterNestedRemoval(environment,terrain,error);
    if(n.frames.size()<2||n.Active()->Stage()!=RemovalStage::Complete){error="Nested removal is not complete";return false;}
    auto& parent=*n.frames[n.frames.size()-2].operation;
    if(!n.Active()->Commit(parent.City(),parent.State(),parent.Streams(),parent.Runtime(),error))return false;
    n.frames.pop_back();return n.Active()->ResumeAfterNestedRemoval(environment,terrain,error);
}
bool RemovalCalls::FinishRoot(CityModel& city,SimulationState& state,Random& random,DirtyRedrawRuntime& runtime,std::string& error){
    auto& n=*impl_;if(n.frames.size()!=1||n.Active()->Stage()!=RemovalStage::Complete){error="Root removal is not complete";return false;}
    if(!n.Active()->Commit(city,state,random,runtime,error))return false;
    n.frames.clear();error.clear();return true;
}
}
