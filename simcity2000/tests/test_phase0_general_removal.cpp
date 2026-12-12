#include "sim/Phase0CallbackDriver.h"
#include "bridge_chain_fixture.h"
#include <cstdio>
#include <stdexcept>
#include <utility>
using namespace sc2k::sim;
namespace {
void Word(CityModel& c,unsigned index,unsigned value){for(int b=3;b>=0;--b){c.misc[index*4+b]=static_cast<std::uint8_t>(value);value>>=8;}}
void Bootstrap(CityModel& c){Word(c,0,0x122);Word(c,3,1950);Word(c,4,299);Word(c,1019,4);Word(c,25,6);Word(c,26,15);
    c.xtrf.emplace();c.xplt.emplace();c.xval.emplace();c.xcrm.emplace();c.xplc.emplace();c.xfir.emplace();c.xpop.emplace();c.xrog.emplace();c.xmic.emplace();c.xthg.emplace();c.xtxt.emplace();c.xund.emplace();}
#define HOST_CHECK(c) do{if(!(c)){error="general host line"+std::to_string(__LINE__)+": " #c;return false;}}while(0)
struct Host:Phase0CallbackHost {
    unsigned profile;bool normalized=false,nested=false,changedPresent=false,frontend=false;unsigned entries=0,presents=0,waits=0,tails=0,releases=0;std::vector<std::uint64_t> bindings,entered,returned,outstandingAtRelease;std::vector<std::uint32_t> receivers;
    explicit Host(unsigned p):profile(p){}
    SimulationEnvironment Environment(const SimulationSession&)override{
        SimulationEnvironment e{0,AdvisoryInputs{NoticeInsertionInputs{std::nullopt,1,0},std::nullopt}};e.phase0.emplace();e.phase0->minimized=false;e.phase0->annualView=AnnualMicroView{0x1111,false};
        const auto snapshot=[&](std::uint32_t token,unsigned receiverZoom){Phase0RemovalInput r;r.receiverToken=token;r.receiverZoom=static_cast<std::uint16_t>(receiverZoom);auto& env=r.environment;
            env.activeViewToken=nested?0x3333:0x2222;env.tile.view.zoom=nested?0:1;env.tile.view.originX=100;env.tile.view.originY=200;env.tile.view.clip={-10000,-10000,10000,10000};env.tile.view.automaticInvalidate=1;
            env.redraw.view.zoom=static_cast<std::int16_t>(receiverZoom);env.redraw.viewClip=env.redraw.client={-10000,-10000,10000,10000};env.redraw.activeView.view={static_cast<unsigned>(env.tile.view.zoom),100,200};return r;};
        e.phase0->removal=snapshot(0x1111,0);
        if(profile!=5||!nested)e.phase0->removalReceivers.push_back(snapshot(0x2222,2));
        if(profile==6&&nested)e.phase0->removalReceivers.push_back(snapshot(0x1111,0));
        return e;
    }
    bool Handle(SimulationSession& session,const PendingPhase0Call& c,std::string& error)override{
        if(!normalized){HOST_CHECK(c.kind==Phase0CallbackKind::Outer&&c.outer==Phase0Stage::NeedsTitle);auto& city=session.CallbackCity(c.id);city.xbld.fill(0);city.xzon.fill(0);city.xmic->fill(0);city.xtxt->fill(0);city.xthg->fill(0);
            (*city.xmic)[8]=0xc9;(*city.xmic)[9]=50;(*city.xtxt)[20*128+28]=52;for(int x=20;x<24;++x)for(int y=25;y<29;++y)city.xbld[x*128+y]=0xc9;
            auto state=std::make_unique<SimulationState>();state->utilities.emplace();state->buildingTileCounts[0xc9]=16;state->census.population=3000;state->statistics.crime=1000;state->policeStrengthModifier=1;state->treasury=1000;state->settlementLatch=1;state->settings.autoGoto=1;for(auto& a:state->accounts)a.rate=80;session.CallbackState(c.id)=std::move(*state);session.CallbackStreams(c.id)=Random({7,11,9});normalized=true;
        }
        if(c.kind==Phase0CallbackKind::Annual&&c.annual==AnnualMicroStage::NeedsCenter){
            auto& city=session.CallbackCity(c.id);auto& state=session.CallbackState(c.id);city.xbld.fill(0);city.xzon.fill(0);city.xbit.fill(0);city.altm.fill(3);city.xter.fill(0);state.buildingTileCounts.fill(0);
            const auto kind=profile==0?0:profile==1?0xf3:profile==2?0x3f:profile==3?0xdd:0x61;city.xbld[20*128+28]=static_cast<std::uint8_t>(kind);state.buildingTileCounts[kind]=1;
            if(profile==0)city.xthg.reset();
            if(profile==2)city.xbld[19*128+28]=0x42;
            if(profile>=4){ChainFixture f(168);city=*f.city;city.xmic.emplace();(*city.xmic)[8]=0xc9;(*city.xmic)[9]=51;state.buildingTileCounts[0xc9]=16;state.buildingTileCounts[0x61]=3;}
        }
        if(c.kind==Phase0CallbackKind::PlantEntry){HOST_CHECK(c.entry&&c.entry->acquireBitmapBuffer&&c.receiver&&c.removalCallId);++entries;HOST_CHECK(c.removalDepth==bindings.size()+1);bindings.push_back(c.removalCallId);entered.push_back(c.removalCallId);receivers.push_back(c.receiver->receiverToken);
            bool sealed=false;try{session.CallbackState(c.id);}catch(const std::logic_error&){sealed=true;}HOST_CHECK(sealed);
        }else if(c.kind==Phase0CallbackKind::PlantPresent||c.kind==Phase0CallbackKind::PlantWait||c.kind==Phase0CallbackKind::PlantFrontend||c.kind==Phase0CallbackKind::PlantNested||c.kind==Phase0CallbackKind::PlantTail){
            HOST_CHECK(c.removal&&c.receiver&&!bindings.empty()&&bindings.back()==c.removalCallId&&c.removalDepth==bindings.size());
            HOST_CHECK(c.receiver->receiverToken==(bindings.size()==1?0x1111:0x2222));
            if(c.kind==Phase0CallbackKind::PlantPresent){++presents;
                if(c.removalDepth==2){const auto* ordinary=std::get_if<OrdinaryRemovalStepEffects>(&*c.removal);HOST_CHECK(ordinary&&ordinary->frame&&!ordinary->frame->requests.empty());for(const auto& r:ordinary->frame->requests)HOST_CHECK(r.sprite>=1392&&r.sprite<=1395);}
                if(profile==2)HOST_CHECK(std::holds_alternative<TunnelRemovalStepEffects>(*c.removal));
                if(profile==3)HOST_CHECK(std::holds_alternative<PortClusterRemovalStepEffects>(*c.removal));
                if(!changedPresent){session.CallbackStreams(c.id).Crt();session.CallbackState(c.id).treasury=555;changedPresent=true;}
            }else if(c.kind==Phase0CallbackKind::PlantWait){++waits;}
            else if(c.kind==Phase0CallbackKind::PlantFrontend){frontend=true;const auto* ordinary=std::get_if<OrdinaryRemovalStepEffects>(&*c.removal);HOST_CHECK(ordinary&&ordinary->prefix&&ordinary->prefix->availability);HOST_CHECK(session.CallbackCity(c.id).xbld[20*128+28]==0xf3&&session.CallbackState(c.id).treasury==555);session.CallbackState(c.id).treasury=777;}
            else if(c.kind==Phase0CallbackKind::PlantNested){nested=true;HOST_CHECK(c.nestedReceiverToken==0x2222&&c.location&&c.removalCallId==1);bool denied=false;try{session.CallbackState(c.id);}catch(const std::logic_error&){denied=true;}HOST_CHECK(denied);}
            else {++tails;returned.push_back(c.removalCallId);bindings.pop_back();}
        }
        return true;
    }
    void ReleaseOperation(std::uint64_t)noexcept override{++releases;outstandingAtRelease=bindings;bindings.clear();}
};
}
int Phase0GeneralRemoval(){
    if(!OriginalSettlementFactors())return 0;
    for(unsigned profile=0;profile<7;++profile){std::string error;auto city=std::make_unique<CityModel>();Bootstrap(*city);SimulationInputs inputs({7,11,9},StatisticsScratch::Storage{});inputs.phase0.emplace();inputs.phase0->annual={0,""};inputs.phase23.emplace();inputs.phase23->metrics.assign(1500,{8,8});
        SimulationSession session;Host host(profile);if(!session.Load(*city,inputs,error)){std::fprintf(stderr,"general session load:%s\n",error.c_str());return 1;}const auto initial=session.RandomStreams();Phase0CallbackDriver driver(session,host);session.Heartbeat();auto result=driver.Advance();unsigned calls=0;
        while(result&&result->status==AdvanceStatus::NeedsCallback){if(++calls>100||driver.DispatchPending(error)!=Phase0DispatchStatus::Handled){std::fprintf(stderr,"general session%u host:%s\n",profile,error.c_str());return 1;}result=driver.Advance();}
        if(profile>=5){if(!result||result->status!=AdvanceStatus::Failed||session.Calendar().steps!=299||session.City().xbld!=city->xbld||session.RandomStreams().crt!=initial.crt||host.releases!=1||host.entered!=(profile==5?std::vector<std::uint64_t>({1}):std::vector<std::uint64_t>({1,2}))||host.returned!=(profile==5?std::vector<std::uint64_t>{}:std::vector<std::uint64_t>({2}))||host.outstandingAtRelease!=std::vector<std::uint64_t>({1})||result->error.find(profile==5?"does not describe":"ambiguous")==std::string::npos){std::fprintf(stderr,"general receiver failure%u failed rollback\n",profile);return 1;}continue;}
        if(!result||!result->completed||host.releases!=1||!host.bindings.empty()||!host.outstandingAtRelease.empty()||(profile==4?session.City().xbld[20*128+28]!=0x61:session.City().xbld[20*128+28]>4)||(*session.City().xmic)[8]!=0){std::fprintf(stderr,"general session%u incomplete: completed%d releases%u bindings%zu root%u xmic%u entries%u tails%u error%s\n",profile,result?result->completed:0,host.releases,host.bindings.size(),session.City().xbld[20*128+28],(*session.City().xmic)[8],host.entries,host.tails,result?result->error.c_str():"cancelled");return 1;}
        if(profile==0&&(host.entries!=1||host.presents||host.waits||host.tails!=1)){std::fprintf(stderr,"noop added host work\n");return 1;}
        if(profile==1&&(!host.frontend||session.State().treasury!=777)){std::fprintf(stderr,"frontend not composed\n");return 1;}
        if(profile>=2&&(!host.changedPresent||host.waits==0)){std::fprintf(stderr,"presentation callback not composed\n");return 1;}
        // Native chain168's ordinary child clears the first span before the
        // parent walks forward, leaving the later clicked bridge tile intact.
        if(profile==4&&(session.City().xbld[16*128+28]>4||host.entered!=std::vector<std::uint64_t>({1,2})||host.returned!=std::vector<std::uint64_t>({2,1})||host.receivers!=std::vector<std::uint32_t>({0x1111,0x2222})||!host.nested)){std::fprintf(stderr,"nested receiver/binding order incorrect\n");return 1;}
    }
    return 0;
}
