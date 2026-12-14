#include "sim/Phase0CallbackDriver.h"
#include "sim/OriginalTables.h"
#include "bridge_chain_fixture.h"
#include <cstdio>
#include <functional>
#include <memory>
#include <stdexcept>
using namespace sc2k::sim;
#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"FAIL growth driver:%d: %s (%s)\n",__LINE__,#c,error.c_str());return 1;}}while(0)
namespace {
void Word(CityModel& c,unsigned index,unsigned value){for(int b=3;b>=0;--b){c.misc[index*4+b]=static_cast<std::uint8_t>(value);value>>=8;}}
void Bootstrap(CityModel& c){Word(c,0,0x122);Word(c,3,1950);Word(c,4,2);Word(c,1019,4);Word(c,25,6);Word(c,26,15);c.xtrf.emplace();c.xplt.emplace();c.xval.emplace();c.xcrm.emplace();c.xplc.emplace();c.xfir.emplace();c.xpop.emplace();c.xrog.emplace();c.xmic.emplace();c.xthg.emplace();c.xtxt.emplace();c.xund.emplace();c.xbld[4*128+4]=0x51;}
using Key=std::array<std::uint64_t,3>;
struct Host:Phase0CallbackHost {
    std::function<bool(SimulationSession&,const PendingGrowthCall&,std::string&)> action;
    std::function<SimulationEnvironment(const SimulationSession&)> environment;
    ChainTrace trace;std::vector<unsigned> frames;
    std::function<void()> cleanup;unsigned growthCalls=0,phase0Calls=0;std::vector<std::uint64_t> released;std::vector<Key> bindings,entered,retired,outstanding;
    SimulationEnvironment Environment(const SimulationSession& s)override{if(environment)return environment(s);SimulationEnvironment e{0,AdvisoryInputs{NoticeInsertionInputs{std::nullopt,1,0},std::nullopt}};e.growth.emplace();e.growth->receiver=RemovalReceiver{123,false};e.growth->removalReceivers.push_back({123,0,{},false});return e;}
    bool Handle(SimulationSession&,const PendingPhase0Call&,std::string&)override{++phase0Calls;return true;}
    bool Consume(const PendingGrowthCall& c,std::string& error){
        if(c.kind==GrowthCallbackKind::Entry){trace.Entry(c.entry->acquireBitmapBuffer,c.entry->entity);return true;}
        if(c.kind==GrowthCallbackKind::Center||c.kind==GrowthCallbackKind::Repair)return true;
        if(c.kind==GrowthCallbackKind::TileEffects){if(!c.tile.port&&!c.tile.military){error="empty tile effect";return false;}if(c.tile.military)for(unsigned i=0;i<c.tile.military->activeInvalidations;++i)trace.EventAt(5);if(c.tile.port){for(unsigned i=0;i<c.tile.port->activeInvalidations;++i)trace.EventAt(5);if(c.tile.port->shipSound)trace.EventAt(6,0,0,0x205);}return true;}
        if(!c.removal){error="missing removal payload";return false;}if(bindings.empty()||bindings.back()!=Key{c.operationId,c.invocation,c.removalCallId}){error="payload has no active bitmap key";return false;}
        if(const auto* bridge=std::get_if<BridgeRemovalStepEffects>(&*c.removal)){
            for(const auto& event:bridge->events){if(event.kind==BridgeRemovalEventKind::Span&&event.value>=bridge->spans.size()){error="bad span index";return false;}if(event.kind==BridgeRemovalEventKind::Redraw&&!bridge->redraw){error="missing bridge redraw";return false;}}
            for(const auto& span:bridge->spans)for(const auto& event:span.events)if(event.kind==BridgeRemovalSpanEventKind::Sprite&&event.value>=span.requests.size()){error="bad bridge sprite";return false;}
            trace.Bridge(*bridge);return true;
        }
        if(const auto* ordinary=std::get_if<OrdinaryRemovalStepEffects>(&*c.removal)){
            if(ordinary->frame){const auto& frame=*ordinary->frame;if(frame.events.empty()||frame.events.front().kind!=RemovalExplosionEventKind::PrepareRaster||frame.events.back().kind!=RemovalExplosionEventKind::Present){error="bad frame boundaries";return false;}unsigned sprite=0;for(const auto& event:frame.events)if(event.kind==RemovalExplosionEventKind::Sprite&&event.value!=sprite++){error="bad sprite order";return false;}if(sprite!=frame.requests.size()){error="missing sprite intents";return false;}frames.push_back(sprite);PlantRemovalStepEffects effects;effects.frame=frame;trace.Plant(effects);}
            for(const auto& event:ordinary->events)switch(event.kind){case OrdinaryRemovalEventKind::Sound:trace.EventAt(6,0,0,event.value);break;case OrdinaryRemovalEventKind::Wait:trace.EventAt(11,0,0,event.value);break;case OrdinaryRemovalEventKind::Terrain:trace.EventAt(2,event.x,event.y);break;case OrdinaryRemovalEventKind::Redraw:if(!ordinary->redraw){error="missing ordinary redraw";return false;}trace.Redraw(*ordinary->redraw);break;}return true;
        }
        if(c.kind==GrowthCallbackKind::Tail&&std::holds_alternative<std::monostate>(*c.removal))return true;
        error="unsupported test-host removal route";return false;
    }
    bool HandleGrowth(SimulationSession& s,const PendingGrowthCall& c,std::string& error)override{
        ++growthCalls;if(c.kind==GrowthCallbackKind::Center){const auto p=*c.location;s.GrowthCallbackCity(c.id).xbld[p[0]*128+p[1]]=0;}
        if(c.kind==GrowthCallbackKind::Entry){if(!c.entry||!c.entry->acquireBitmapBuffer){error="entry missing acquisition";return false;}Key key{c.operationId,c.invocation,c.removalCallId};bindings.push_back(key);entered.push_back(key);}
        if(c.kind==GrowthCallbackKind::Tail){const Key key{c.operationId,c.invocation,c.removalCallId};if(bindings.empty()||bindings.back()!=key){error="tail key mismatch";return false;}}
        if(!Consume(c,error))return false;if(c.kind==GrowthCallbackKind::Tail){retired.push_back(bindings.back());bindings.pop_back();}return action?action(s,c,error):true;
    }
    void ReleaseOperation(std::uint64_t id)noexcept override{released.push_back(id);outstanding=bindings;bindings.clear();if(cleanup)cleanup();}
};
}
int GrowthDriverNested(bool invalidReceiver);
int GrowthCallbackDriverTests(){
    if(!OriginalGraphMinima())return 0;if(GrowthDriverNested(false)||GrowthDriverNested(true))return 1;std::string error;auto city=std::make_unique<CityModel>();Bootstrap(*city);SimulationInputs inputs({7,0,0},StatisticsScratch::Storage{});inputs.growth.emplace();SimulationSession session;Host host;CHECK(session.Load(*city,inputs,error));auto driver=std::make_unique<Phase0CallbackDriver>(session,host);
    bool reentrant=false,cleanupSafe=false;host.action=[&](SimulationSession& s,const PendingGrowthCall& c,std::string& e){reentrant=c.claimed&&!driver->Advance()&&driver->DispatchPending(e)==Phase0DispatchStatus::Busy&&s.PendingGrowthCallback()->claimed&&!s.PendingChoice()&&!s.PendingPhase0Callback();return reentrant;};
    host.cleanup=[&](){const auto count=host.released.size();driver->Synchronize();cleanupSafe=!driver->Advance()&&driver->DispatchPending(error)==Phase0DispatchStatus::Busy&&host.released.size()==count;};
    session.Heartbeat();auto result=driver->Advance();CHECK(result&&result->growthCallback&&!result->callback);const auto operation=result->growthCallback->operationId;
    while(result->status==AdvanceStatus::NeedsCallback){CHECK(driver->DispatchPending(error)==Phase0DispatchStatus::Handled);result=driver->Advance();CHECK(result);}
    CHECK(result->completed&&result->phase==3&&session.Calendar().steps==3&&reentrant&&cleanupSafe&&host.growthCalls==3&&host.phase0Calls==0&&host.released==std::vector<std::uint64_t>{operation}&&host.bindings.empty()&&host.outstanding.empty());
    CHECK((host.entered==std::vector<Key>{{operation,1,1}})&&(host.retired==host.entered));driver->Synchronize();CHECK(host.released.size()==1);host.cleanup={};driver.reset();
    // A pre-existing manual growth continuation cannot be silently adopted.
    CHECK(session.Load(*city,inputs,error));session.Heartbeat();CHECK(session.TryAdvance(host.Environment(session)).growthCallback);bool refused=false;try{Phase0CallbackDriver invalid(session,host);}catch(const std::logic_error&){refused=true;}CHECK(refused);session.Reset();
    // Decline, standard exception and unknown exception after bitmap acquisition
    // roll back candidate owners and release the still-active key exactly once.
    for(unsigned fault=0;fault<3;++fault){Host failing;CHECK(session.Load(*city,inputs,error));auto active=std::make_unique<Phase0CallbackDriver>(session,failing);failing.action=[&](SimulationSession& s,const PendingGrowthCall& c,std::string& e){if(c.kind==GrowthCallbackKind::Center){s.GrowthCallbackStreams(c.id).Crt();s.GrowthCallbackVehicles(c.id).airplanes=9;}if(c.kind!=GrowthCallbackKind::Entry)return true;s.SetSpeed(Speed::Pause);if(fault==0){e="growth decline";return false;}if(fault==1)throw std::runtime_error("growth exception");throw 17;};
        session.Heartbeat();auto r=active->Advance();CHECK(r&&r->growthCallback);CHECK(active->DispatchPending(error)==Phase0DispatchStatus::Handled);r=active->Advance();CHECK(r&&r->growthCallback->kind==GrowthCallbackKind::Entry);const auto id=r->growthCallback->operationId;const auto crt=session.RandomStreams().crt;
        CHECK(active->DispatchPending(error)==Phase0DispatchStatus::Failed&&error==(fault==0?"growth decline":fault==1?"growth exception":"Growth host threw an unknown exception"));CHECK(session.Calendar().steps==2&&session.City().xbld[4*128+4]==0x51&&session.RandomStreams().crt==crt&&session.CurrentSpeed()==Speed::Pause&&session.GrowthState()->vehicles.airplanes==0&&!session.PendingGrowthCallback());CHECK(failing.released==std::vector<std::uint64_t>{id}&&failing.outstanding.size()==1&&failing.bindings.empty());active->Synchronize();CHECK(failing.released.size()==1);
    }
    // Reset inside the host defers cleanup until the host returns and invalidates
    // borrowed candidate identities. Destruction then cannot release it twice.
    {Host reset;CHECK(session.Load(*city,inputs,error));auto active=std::make_unique<Phase0CallbackDriver>(session,reset);bool deferred=false,stale=false;reset.action=[&](SimulationSession& s,const PendingGrowthCall& c,std::string&){if(c.kind==GrowthCallbackKind::Entry){s.Reset();active->Synchronize();deferred=reset.released.empty()&&reset.bindings.size()==1;try{s.GrowthCallbackCity(c.id);}catch(const std::logic_error&){stale=true;}}return true;};session.Heartbeat();auto r=active->Advance();CHECK(active->DispatchPending(error)==Phase0DispatchStatus::Handled);r=active->Advance();const auto id=r->growthCallback->operationId;CHECK(active->DispatchPending(error)==Phase0DispatchStatus::Cancelled&&deferred&&stale&&reset.released==std::vector<std::uint64_t>{id}&&reset.outstanding.size()==1);active.reset();CHECK(reset.released.size()==1);}
    // Destructor cancellation targets growth too, including a resolved Entry
    // whose numeric child has not yet advanced.
    {Host ended;CHECK(session.Load(*city,inputs,error));auto active=std::make_unique<Phase0CallbackDriver>(session,ended);session.Heartbeat();auto r=active->Advance();CHECK(active->DispatchPending(error)==Phase0DispatchStatus::Handled);r=active->Advance();const auto id=r->growthCallback->operationId;CHECK(active->DispatchPending(error)==Phase0DispatchStatus::Handled&&ended.bindings.size()==1);active.reset();CHECK(ended.released==std::vector<std::uint64_t>{id}&&ended.outstanding.size()==1&&session.Calendar().steps==2&&session.TryAdvance().status==AdvanceStatus::Failed);}
    // A failed reload preserves the current claim; a successful reload can
    // replace growth with phase0 during that same host call without stale ack.
    {Host replacing;CHECK(session.Load(*city,inputs,error));Phase0CallbackDriver active(session,replacing);bool failedPreserved=false,stale=false;std::uint64_t replacement=0;
        replacing.environment=[](const SimulationSession&){SimulationEnvironment e{0,AdvisoryInputs{NoticeInsertionInputs{std::nullopt,1,0},std::nullopt}};e.growth.emplace();e.growth->receiver=RemovalReceiver{123,false};e.growth->removalReceivers.push_back({123,0,{},false});e.phase0.emplace();e.phase0->minimized=false;e.phase0->annualView=AnnualMicroView{123,false};return e;};
        replacing.action=[&](SimulationSession& s,const PendingGrowthCall& c,std::string& e){if(c.kind==GrowthCallbackKind::Center){auto invalid=std::make_unique<CityModel>(*city);Word(*invalid,6,51);failedPreserved=!s.Load(*invalid,inputs,e)&&s.PendingGrowthCallback()->id==c.id&&replacing.released.empty();e.clear();}if(c.kind==GrowthCallbackKind::Entry){auto next=std::make_unique<CityModel>(*city);Word(*next,4,74);auto seed=inputs;seed.phase0.emplace();seed.phase0->annual={123,"USA"};if(!s.Load(*next,seed,e))return false;s.Heartbeat();const auto newer=s.TryAdvance(replacing.Environment(s));if(!newer.callback)return false;replacement=newer.callback->id;try{s.GrowthCallbackCity(c.id);}catch(const std::logic_error&){stale=true;}}return true;};
        session.Heartbeat();auto r=active.Advance();CHECK(active.DispatchPending(error)==Phase0DispatchStatus::Handled&&failedPreserved);r=active.Advance();const auto old=r->growthCallback->operationId;CHECK(active.DispatchPending(error)==Phase0DispatchStatus::Cancelled&&stale&&session.PendingPhase0Callback()&&session.PendingPhase0Callback()->id==replacement&&!session.PendingPhase0Callback()->claimed&&replacing.released==std::vector<std::uint64_t>{old});
        r=active.Advance();while(r&&r->status==AdvanceStatus::NeedsCallback){CHECK(r->callback&&!r->growthCallback&&active.DispatchPending(error)==Phase0DispatchStatus::Handled);r=active.Advance();}CHECK(r&&r->completed&&replacing.released.size()==2&&replacing.phase0Calls>0&&replacing.bindings.empty());
    }
    // Environment snapshots can unload the root too; the numeric continuation
    // must not run against that replacement and cleanup remains deferred.
    {Host unloading;CHECK(session.Load(*city,inputs,error));Phase0CallbackDriver active(session,unloading);session.Heartbeat();auto r=active.Advance();CHECK(active.DispatchPending(error)==Phase0DispatchStatus::Handled);r=active.Advance();CHECK(active.DispatchPending(error)==Phase0DispatchStatus::Handled);const auto snapshot=unloading.Environment(session);bool deferred=false;unloading.environment=[&](const SimulationSession&){session.Reset();deferred=unloading.released.empty();return snapshot;};CHECK(!active.Advance()&&deferred&&unloading.released.size()==1&&unloading.outstanding.size()==1&&!session.Ready());}
    // Cleanup that reloads after failure or success must suppress a stale result
    // and must not dispatch or release again while the cleanup is active.
    for(bool fail:{false,true}){Host reloaded;CHECK(session.Load(*city,inputs,error));Phase0CallbackDriver active(session,reloaded);bool cleanupGuard=false;reloaded.cleanup=[&](){std::string ignored;const auto n=reloaded.released.size();active.Synchronize();cleanupGuard=!active.Advance()&&active.DispatchPending(ignored)==Phase0DispatchStatus::Busy&&reloaded.released.size()==n;session.Load(*city,inputs,ignored);};
        if(fail)reloaded.action=[](SimulationSession&,const PendingGrowthCall& c,std::string& e){if(c.kind==GrowthCallbackKind::Entry){e="old growth failed";return false;}return true;};
        session.Heartbeat();auto r=active.Advance();bool cancelled=false;while(r&&r->status==AdvanceStatus::NeedsCallback){const auto dispatch=active.DispatchPending(error);if(dispatch==Phase0DispatchStatus::Cancelled){cancelled=true;break;}CHECK(dispatch==Phase0DispatchStatus::Handled);r=active.Advance();}
        CHECK(cleanupGuard&&reloaded.released.size()==1&&session.Calendar().steps==2&&session.City().xbld[4*128+4]==0x51&&!session.PendingGrowthCallback());CHECK(fail?(cancelled&&error.empty()):!r);reloaded.cleanup={};
    }
    // During destructor cleanup even a newly loaded root cannot advance until
    // the old exclusive driver has detached.
    {Host teardown;CHECK(session.Load(*city,inputs,error));auto active=std::make_unique<Phase0CallbackDriver>(session,teardown);session.Heartbeat();auto r=active->Advance();CHECK(active->DispatchPending(error)==Phase0DispatchStatus::Handled);r=active->Advance();CHECK(active->DispatchPending(error)==Phase0DispatchStatus::Handled);bool busy=false;teardown.cleanup=[&](){std::string ignored;session.Load(*city,inputs,ignored);session.Heartbeat();busy=session.TryAdvance(teardown.Environment(session)).status==AdvanceStatus::Busy;};active.reset();CHECK(busy&&teardown.released.size()==1&&teardown.outstanding.size()==1&&!session.PendingGrowthCallback());teardown.cleanup={};Phase0CallbackDriver next(session,teardown);CHECK(next.Advance()->growthCallback);}
    // Old phase0-only hosts decline growth explicitly, rather than silently
    // consuming a callback or routing it through the phase0 handler.
    {struct Legacy:Phase0CallbackHost{explicit Legacy(const SimulationEnvironment& e):environment(e){}SimulationEnvironment environment;unsigned phase0=0,releases=0;SimulationEnvironment Environment(const SimulationSession&)override{return environment;}bool Handle(SimulationSession&,const PendingPhase0Call&,std::string&)override{++phase0;return true;}void ReleaseOperation(std::uint64_t)noexcept override{++releases;}};
        Host standard;Legacy legacy(standard.Environment(session));CHECK(session.Load(*city,inputs,error));Phase0CallbackDriver active(session,legacy);session.Heartbeat();CHECK(active.Advance()->growthCallback);CHECK(active.DispatchPending(error)==Phase0DispatchStatus::Failed&&error=="Growth callback host unavailable"&&legacy.phase0==0&&legacy.releases==1&&session.Calendar().steps==2);
    }
    return 0;
}

int GrowthDriverNested(bool invalidReceiver)
{
    if(!OriginalGraphMinima())return 0;std::string error;auto city=std::make_unique<CityModel>();Bootstrap(*city);city->xbld[4*128+4]=0;city->xbld[20*128+28]=0x51;
    SimulationInputs inputs({7,0,0},StatisticsScratch::Storage{});inputs.growth.emplace();inputs.phase23.emplace();inputs.phase23->metrics.assign(1500,MarkerSpriteMetrics{8,8});SimulationSession session;Host host;bool nested=false,second=false;unsigned repairs=0,childWaits=0;std::optional<std::array<std::uint8_t,kTileCount>> underground;
    host.environment=[&](const SimulationSession&){SimulationEnvironment e{0,AdvisoryInputs{NoticeInsertionInputs{std::nullopt,1,0},std::nullopt}};e.growth.emplace();e.growth->receiver=RemovalReceiver{123,false};for(auto token:{123u,456u}){if(invalidReceiver&&repairs&&token==123)continue;Phase0RemovalInput r;r.receiverToken=token;r.receiverZoom=token==123?0:2;r.environment.activeViewToken=nested?789:456;r.environment.tile.view.zoom=nested?0:1;r.environment.tile.view.originX=100;r.environment.tile.view.originY=200;r.environment.tile.view.clip={-10000,-10000,10000,10000};r.environment.tile.view.automaticInvalidate=1;r.environment.redraw.view.zoom=r.receiverZoom;r.environment.redraw.viewClip=r.environment.redraw.client={-10000,-10000,10000,10000};r.environment.redraw.activeView.view={static_cast<unsigned>(r.environment.tile.view.zoom),100,200};e.growth->removalReceivers.push_back(r);}return e;};
    host.action=[&](SimulationSession& s,const PendingGrowthCall& c,std::string& e){
        if(c.kind==GrowthCallbackKind::Center&&c.invocation==1){ChainFixture f(168);s.GrowthCallbackCity(c.id)=*f.city;auto& state=s.GrowthCallbackState(c.id);state.buildingTileCounts[0xc9]=16;state.buildingTileCounts[0x61]=3;state.controls.mode=0;state.waterLevel=0;s.GrowthCallbackStreams(c.id)=Random({7,11,9});}
        if(c.kind==GrowthCallbackKind::Nested){if(c.nestedReceiverToken!=456){e="wrong nested receiver";return false;}nested=true;}
        if(c.kind==GrowthCallbackKind::Wait&&c.removalDepth==2&&++childWaits==4){underground=s.GrowthCallbackCity(c.id).xund;s.GrowthCallbackCity(c.id).xund.reset();}
        if(c.kind==GrowthCallbackKind::Repair){++repairs;if(!underground||host.bindings!=std::vector<Key>{{c.operationId,1,1}}||host.retired!=std::vector<Key>{{c.operationId,1,2}}){e="repair did not retain parent/retire child";return false;}if(repairs==2&&!invalidReceiver&&!s.RepairGrowthUnderground(c.id,*underground,e))return false;if(repairs>2){e="repair loop";return false;}}
        if(c.kind==GrowthCallbackKind::Wait&&c.removalDepth==1&&repairs==2){auto& map=s.GrowthCallbackCity(c.id);map.xbld[28*128+28]=0x51;map.xzon[28*128+28]=0;map.xbit[28*128+28]=0;auto random=s.GrowthCallbackStreams(c.id).State();random.feedback=0;s.GrowthCallbackStreams(c.id)=Random(random);s.GrowthCallbackState(c.id).accounts[12].rate=0;second=true;}
        return true;
    };
    CHECK(session.Load(*city,inputs,error));Phase0CallbackDriver driver(session,host);session.Heartbeat();auto result=driver.Advance();CHECK(result&&result->growthCallback);const auto operation=result->growthCallback->operationId;unsigned calls=0;
    while(result&&result->status==AdvanceStatus::NeedsCallback){CHECK(++calls<80&&driver.DispatchPending(error)==Phase0DispatchStatus::Handled);result=driver.Advance();}
    if(invalidReceiver){CHECK(result&&result->status==AdvanceStatus::Failed&&result->error.find("does not describe")!=std::string::npos&&session.Calendar().steps==2&&session.City().xbld[20*128+28]==0x51&&repairs==1&&host.released==std::vector<std::uint64_t>{operation}&&host.bindings.empty()&&(host.outstanding==std::vector<Key>{{operation,1,1}})&&(host.retired==std::vector<Key>{{operation,1,2}}));return 0;}
    CHECK(result&&result->completed&&nested&&second&&repairs==2&&childWaits==4&&host.released==std::vector<std::uint64_t>{operation}&&host.bindings.empty()&&host.outstanding.empty());
    CHECK(host.frames==std::vector<unsigned>({16,16,16,16})&&host.trace.requests.size()>=64);unsigned presents=0,waits=0;for(const auto& event:host.trace.events){presents+=event.kind==10;waits+=event.kind==11;}CHECK(presents==5&&waits==5);
    CHECK((host.entered==std::vector<Key>{{operation,1,1},{operation,1,2},{operation,2,1}})&&(host.retired==std::vector<Key>{{operation,1,2},{operation,1,1},{operation,2,1}}));return 0;
}
