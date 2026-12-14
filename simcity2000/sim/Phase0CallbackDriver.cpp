#include "sim/Phase0CallbackDriver.h"
#include <stdexcept>
#include <utility>
#include <type_traits>
#include <variant>
namespace sc2k::sim {
namespace {
std::optional<std::uint64_t> Operation(const SimulationSession& session)
{
    if(const auto phase0=session.PendingPhase0OperationId())return phase0;
    return session.PendingGrowthOperationId();
}
using Callback=std::variant<PendingPhase0Call,PendingGrowthCall>;
std::optional<Callback> Pending(const SimulationSession& session)
{
    if(const auto phase0=session.PendingPhase0Callback())return Callback{*phase0};
    if(const auto growth=session.PendingGrowthCallback())return Callback{*growth};
    return std::nullopt;
}
std::uint64_t Identity(const Callback& call){return std::visit([](const auto& c){return c.id;},call);}
struct BusyScope{bool& busy;explicit BusyScope(bool& value):busy(value){busy=true;}~BusyScope(){busy=false;}};
}
Phase0CallbackDriver::Phase0CallbackDriver(SimulationSession& session,Phase0CallbackHost& host):session_(session),host_(host)
{
    if(session.callbackDriver_||Operation(session))throw std::logic_error("Session already has a driver or live callback operation");
    session.callbackDriver_=this;
}
Phase0CallbackDriver::~Phase0CallbackDriver()
{
    session_.callbackDriverTearingDown_=true;
    BusyScope scope(busy_);const auto operation=std::exchange(operation_,std::nullopt);
    if(operation){session_.CancelCallbackOperation(*operation,"Callback driver ended");host_.ReleaseOperation(*operation);}
    session_.callbackDriver_=nullptr;
    session_.callbackDriverTearingDown_=false;
}
void Phase0CallbackDriver::Synchronize()
{
    if(busy_)return;
    const auto current=Operation(session_);
    if(operation_==current)return;
    const auto previous=std::exchange(operation_,std::nullopt);
    if(previous){BusyScope scope(busy_);host_.ReleaseOperation(*previous);}
    operation_=Operation(session_); // Cleanup may have reset/reloaded the session.
}
std::optional<AdvanceResult> Phase0CallbackDriver::Advance()
{
    if(busy_)return std::nullopt;
    Synchronize();const auto lifetime=session_.lifetime_;std::optional<AdvanceResult> result;
    {
        BusyScope scope(busy_);
        if(!session_.Ready())result=session_.TryAdvance();
        else{
            const auto environment=host_.Environment(session_);
            if(lifetime==session_.lifetime_)result=session_.TryAdvance(environment);
        }
    }
    Synchronize();
    if(lifetime!=session_.lifetime_)return std::nullopt;
    return result;
}
Phase0DispatchStatus Phase0CallbackDriver::DispatchPending(std::string& error)
{
    if(busy_){error.clear();return Phase0DispatchStatus::Busy;}
    Synchronize();auto request=Pending(session_);
    if(!request){error.clear();return Phase0DispatchStatus::Idle;}
    if(std::visit([](const auto& c){return c.claimed;},*request)){error.clear();return Phase0DispatchStatus::Busy;}
    const auto id=Identity(*request);const bool growth=std::holds_alternative<PendingGrowthCall>(*request);
    if(!(growth?session_.ClaimGrowthCallback(id,error):session_.ClaimCallback(id,error))){Synchronize();return Phase0DispatchStatus::Cancelled;}
    std::visit([](auto& c){c.claimed=true;},*request);
    const auto lifetime=session_.lifetime_;
    bool handled=false;
    {
        BusyScope scope(busy_);
        try{handled=std::visit([&](const auto& call){if constexpr(std::is_same_v<std::decay_t<decltype(call)>,PendingGrowthCall>)return host_.HandleGrowth(session_,call,error);else return host_.Handle(session_,call,error);},*request);}
        catch(const std::exception& e){error=e.what();}
        catch(...){error=growth?"Growth host threw an unknown exception":"Phase0 host threw an unknown exception";}
    }
    const auto current=Pending(session_);
    if(!current||Identity(*current)!=id){Synchronize();error.clear();return Phase0DispatchStatus::Cancelled;}
    if(!handled){
        if(error.empty())error=growth?"Growth host declined callback":"Phase0 host declined callback";
        const auto reason=error;std::string failure;
        if(growth)session_.FailGrowthCallback(id,reason,failure);else session_.FailCallback(id,reason,failure);Synchronize();
        if(lifetime!=session_.lifetime_){error.clear();return Phase0DispatchStatus::Cancelled;}
        error=reason;return Phase0DispatchStatus::Failed;
    }
    if(!(growth?session_.ResolveGrowthCallback(id,error):session_.ResolveCallback(id,error))){Synchronize();return Phase0DispatchStatus::Cancelled;}
    Synchronize();error.clear();return Phase0DispatchStatus::Handled;
}
}
