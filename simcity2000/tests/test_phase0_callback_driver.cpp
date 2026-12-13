#include "sim/Phase0CallbackDriver.h"
#include "sim/OriginalTables.h"
#include <cstdio>
#include <functional>
#include <memory>
#include <stdexcept>
#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"FAIL callback driver:%d: %s (%s)\n",__LINE__,#c,error.c_str());return 1;}}while(0)
using namespace sc2k::sim;
void Word(CityModel& city,unsigned index,std::uint32_t value){for(int b=3;b>=0;--b){city.misc[index*4+b]=static_cast<std::uint8_t>(value);value>>=8;}}
void Fixture(CityModel& city)
{
    Word(city,0,0x122);Word(city,3,1950);Word(city,4,74);Word(city,1019,4);Word(city,25,6);Word(city,26,15);Word(city,1025,1);
    city.xtrf.emplace();city.xplt.emplace();city.xval.emplace();city.xcrm.emplace();city.xplc.emplace();city.xfir.emplace();
    city.xpop.emplace();city.xrog.emplace();city.xmic.emplace();city.xthg.emplace();city.xtxt.emplace();
}
struct Host:Phase0CallbackHost
{
    std::function<bool(SimulationSession&,const PendingPhase0Call&,std::string&)> action;
    std::function<void()> releaseAction;
    unsigned calls=0;std::vector<std::uint64_t> released;bool newspaper=false;
    SimulationEnvironment Environment(const SimulationSession&)override{return {0,AdvisoryInputs{NoticeInsertionInputs{OriginalNoticePriorities(),1,0},OriginalNoticeDecayRates()}};}
    bool Handle(SimulationSession& s,const PendingPhase0Call& c,std::string& e)override{++calls;if(!action){e="No handler";return false;}return action(s,c,e);}
    void ReleaseOperation(std::uint64_t id)noexcept override{released.push_back(id);newspaper=false;if(releaseAction)releaseAction();}
};
int GrowthCallbackDriverTests();
int main()
{
    if(GrowthCallbackDriverTests())return 1;
    std::string error;SimulationSession session;Host host;
    auto driver=std::make_unique<Phase0CallbackDriver>(session,host);
    CHECK(driver->Advance()->status==AdvanceStatus::NotLoaded&&driver->DispatchPending(error)==Phase0DispatchStatus::Idle);
    bool denied=false;try{Phase0CallbackDriver duplicate(session,host);}catch(const std::logic_error&){denied=true;}CHECK(denied);
    if(!OriginalGraphMinima())return 0;
    auto city=std::make_unique<CityModel>();Fixture(*city);SimulationInputs inputs({7,11,9},StatisticsScratch::Storage{});
    inputs.phase0.emplace();inputs.phase0->annual={123,"USA"};CHECK(session.Load(*city,inputs,error));session.Heartbeat();
    auto result=driver->Advance();CHECK(result&&result->callback);const auto operation=result->callback->operationId;
    bool nestedSafe=false,releaseSafe=false;
    host.action=[&](SimulationSession& s,const PendingPhase0Call& c,std::string& e){
        nestedSafe=c.claimed&&!driver->Advance()&&driver->DispatchPending(e)==Phase0DispatchStatus::Busy&&s.PendingPhase0Callback()->claimed;
        if(c.outer==Phase0Stage::NeedsNewspaperConstruct)host.newspaper=true;
        if(c.outer==Phase0Stage::NeedsNewspaperDestroy)host.newspaper=false;
        return true;
    };
    host.releaseAction=[&](){const auto n=host.released.size();driver->Synchronize();releaseSafe=!driver->Advance()&&driver->DispatchPending(error)==Phase0DispatchStatus::Busy&&host.released.size()==n;};
    CHECK(driver->DispatchPending(error)==Phase0DispatchStatus::Handled&&nestedSafe&&host.calls==1&&host.released.empty());
    result=driver->Advance();CHECK(result->callback->operationId==operation);
    CHECK(driver->DispatchPending(error)==Phase0DispatchStatus::Handled&&host.newspaper&&host.released.empty());
    // Driver destruction between Construct and Show aborts that exact operation.
    host.releaseAction={};driver.reset();CHECK(!host.newspaper&&host.released.size()==1&&!session.PendingPhase0Callback());
    driver=std::make_unique<Phase0CallbackDriver>(session,host);CHECK(driver->Advance()->status==AdvanceStatus::Failed);
    CHECK(session.Load(*city,inputs,error));session.Heartbeat();result=driver->Advance();CHECK(result->callback->operationId!=operation);
    const auto cancelled=result->callback->operationId;bool deferred=false,stale=false;
    host.action=[&](SimulationSession& s,const PendingPhase0Call& c,std::string&){
        const auto n=host.released.size();s.Reset();driver->Synchronize();deferred=host.released.size()==n;
        try{s.CallbackState(c.id).treasury=999;}catch(const std::logic_error&){stale=true;}return false;
    };
    CHECK(driver->DispatchPending(error)==Phase0DispatchStatus::Cancelled&&deferred&&stale);
    CHECK(host.released.back()==cancelled&&session.TryAdvance().status==AdvanceStatus::NotLoaded);
    CHECK(session.Load(*city,inputs,error));session.Heartbeat();result=driver->Advance();const auto crt=session.RandomStreams().crt;
    host.action=[&](SimulationSession& s,const PendingPhase0Call& c,std::string&)->bool{s.CallbackStreams(c.id).Crt();s.SetSpeed(Speed::Pause);throw std::runtime_error("injected host exception");};
    CHECK(driver->DispatchPending(error)==Phase0DispatchStatus::Failed);
    CHECK(error=="injected host exception"&&session.RandomStreams().crt==crt&&session.Calendar().steps==74&&session.CurrentSpeed()==Speed::Pause);
    CHECK(session.Load(*city,inputs,error));session.Heartbeat();result=driver->Advance();const auto before=host.released.size();
    host.action=[&](SimulationSession& s,const PendingPhase0Call&,std::string& e){auto invalid=std::make_unique<CityModel>(*city);Word(*invalid,6,51);
        if(s.Load(*invalid,inputs,e))return false;e.clear();return true;};
    CHECK(driver->DispatchPending(error)==Phase0DispatchStatus::Handled&&host.released.size()==before);
    stale=false;std::uint64_t replacement=0;
    host.action=[&](SimulationSession& s,const PendingPhase0Call& c,std::string& e){const auto n=host.released.size();if(!s.Load(*city,inputs,e))return false;
        driver->Synchronize();deferred=host.released.size()==n;s.Heartbeat();if(driver->Advance())return false;
        const auto environment=host.Environment(s);const auto pending=s.TryAdvance(environment);if(!pending.callback)return false;replacement=pending.callback->id;
        try{s.CallbackState(c.id).treasury=888;}catch(const std::logic_error&){stale=true;}return true;};
    result=driver->Advance();CHECK(result->callback);const auto replaced=result->callback->id;
    CHECK(driver->DispatchPending(error)==Phase0DispatchStatus::Cancelled&&deferred&&stale);
    CHECK(session.PendingPhase0Callback()->id==replacement&&replacement!=replaced&&!session.PendingPhase0Callback()->claimed&&session.Calendar().steps==74);
    bool staleClaimed=false,newAccessible=false;
    host.action=[&](SimulationSession& s,const PendingPhase0Call& c,std::string&){
        if(c.id==replacement){try{s.CallbackState(replaced).treasury=888;}catch(const std::logic_error&){staleClaimed=true;}
            newAccessible=s.CallbackState(c.id).treasury==0;}return true;};
    result=driver->Advance();CHECK(result->callback);host.releaseAction=[&](){driver->Synchronize();releaseSafe=!driver->Advance()&&driver->DispatchPending(error)==Phase0DispatchStatus::Busy &&
        session.CommitEdit({EditTool::Trees,0,0}).status==EditStatus::Busy;};
    while(result->status==AdvanceStatus::NeedsCallback){CHECK(driver->DispatchPending(error)==Phase0DispatchStatus::Handled);result=driver->Advance();CHECK(result);}
    CHECK(result->completed&&releaseSafe&&!host.newspaper&&session.State().treasury==0&&staleClaimed&&newAccessible);const auto releases=host.released.size();driver->Synchronize();CHECK(host.released.size()==releases);
    // Failure cleanup can replace the city; it must not report the old failure
    // as a failure of that newly loaded state.
    host.releaseAction={};CHECK(session.Load(*city,inputs,error));session.Heartbeat();CHECK(driver->Advance()->callback);
    bool reloaded=false;host.action=[](SimulationSession&,const PendingPhase0Call&,std::string& e){e="old city failed";return false;};
    host.releaseAction=[&](){std::string ignored;reloaded=session.Load(*city,inputs,ignored);};
    CHECK(driver->DispatchPending(error)==Phase0DispatchStatus::Cancelled&&error.empty()&&reloaded&&session.Calendar().steps==74);
    CHECK(session.TryAdvance().status==AdvanceStatus::NotDue);
    // Completed-tick cleanup can also replace the root. Advance must withhold
    // the stale completed result rather than return it over the new city.
    host.action=[](SimulationSession&,const PendingPhase0Call&,std::string&){return true;};session.Heartbeat();result=driver->Advance();
    while(result&&result->status==AdvanceStatus::NeedsCallback){CHECK(driver->DispatchPending(error)==Phase0DispatchStatus::Handled);result=driver->Advance();}
    CHECK(!result&&session.Calendar().steps==74);
    host.releaseAction={};driver.reset();
    {Phase0CallbackDriver raw(session,host);CHECK(session.Load(*city,inputs,error));session.Heartbeat();
        CHECK(session.TryAdvance(host.Environment(session)).callback);}
    CHECK(!session.PendingPhase0Callback()&&session.TryAdvance().status==AdvanceStatus::Failed);
    {Phase0CallbackDriver rebound(session,host);CHECK(rebound.Advance()->status==AdvanceStatus::Failed);}
    bool teardownBusy=false;
    {Phase0CallbackDriver teardown(session,host);CHECK(session.Load(*city,inputs,error));session.Heartbeat();CHECK(teardown.Advance()->callback);
        host.releaseAction=[&](){std::string ignored;if(!session.Load(*city,inputs,ignored))return;session.Heartbeat();
            teardownBusy=session.TryAdvance(host.Environment(session)).status==AdvanceStatus::Busy;};}
    CHECK(teardownBusy&&!session.PendingPhase0Callback()&&session.Ready());host.releaseAction={};
    {Phase0CallbackDriver replacementDriver(session,host);CHECK(replacementDriver.Advance()->callback);}
    return 0;
}
