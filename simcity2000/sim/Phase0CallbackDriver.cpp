#include "sim/Phase0CallbackDriver.h"
#include <stdexcept>
#include <utility>
namespace sc2k::sim {
namespace {
struct BusyScope{bool& busy;explicit BusyScope(bool& value):busy(value){busy=true;}~BusyScope(){busy=false;}};
}
Phase0CallbackDriver::Phase0CallbackDriver(SimulationSession& session,Phase0CallbackHost& host):session_(session),host_(host)
{
    if(session.callbackDriver_||session.PendingPhase0OperationId())throw std::logic_error("Session already has a driver or live phase0 operation");
    session.callbackDriver_=this;
}
Phase0CallbackDriver::~Phase0CallbackDriver()
{
    session_.callbackDriverTearingDown_=true;
    BusyScope scope(busy_);const auto operation=std::exchange(operation_,std::nullopt);
    if(operation){session_.CancelPhase0Operation(*operation,"Callback driver ended");host_.ReleaseOperation(*operation);}
    session_.callbackDriver_=nullptr;
    session_.callbackDriverTearingDown_=false;
}
void Phase0CallbackDriver::Synchronize()
{
    if(busy_)return;
    const auto current=session_.PendingPhase0OperationId();
    if(operation_==current)return;
    const auto previous=std::exchange(operation_,std::nullopt);
    if(previous){BusyScope scope(busy_);host_.ReleaseOperation(*previous);}
    operation_=session_.PendingPhase0OperationId(); // Cleanup may have reset/reloaded the session.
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
    Synchronize();auto request=session_.PendingPhase0Callback();
    if(!request){error.clear();return Phase0DispatchStatus::Idle;}
    if(request->claimed){error.clear();return Phase0DispatchStatus::Busy;}
    if(!session_.ClaimCallback(request->id,error)){Synchronize();return Phase0DispatchStatus::Cancelled;}
    request->claimed=true;
    const auto lifetime=session_.lifetime_;
    bool handled=false;
    {
        BusyScope scope(busy_);
        try{handled=host_.Handle(session_,*request,error);}
        catch(const std::exception& e){error=e.what();}
        catch(...){error="Phase0 host threw an unknown exception";}
    }
    const auto current=session_.PendingPhase0Callback();
    if(!current||current->id!=request->id){Synchronize();error.clear();return Phase0DispatchStatus::Cancelled;}
    if(!handled){
        if(error.empty())error="Phase0 host declined callback";
        const auto reason=error;std::string failure;
        session_.FailCallback(request->id,reason,failure);Synchronize();
        if(lifetime!=session_.lifetime_){error.clear();return Phase0DispatchStatus::Cancelled;}
        error=reason;return Phase0DispatchStatus::Failed;
    }
    if(!session_.ResolveCallback(request->id,error)){Synchronize();return Phase0DispatchStatus::Cancelled;}
    Synchronize();error.clear();return Phase0DispatchStatus::Handled;
}
}
