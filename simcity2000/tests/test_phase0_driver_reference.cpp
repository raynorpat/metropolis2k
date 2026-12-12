#include "sim/Phase0CallbackDriver.h"
#include "phase0_driver_expected.h"
#include <cstdio>
#include <memory>
#include <utility>
using namespace sc2k::sim;
struct Hash
{
    unsigned value=2166136261u;
    void Add(unsigned v,unsigned n=4){for(unsigned i=0;i<n;++i)value=(value^((v>>(i*8))&255))*16777619u;}
};
unsigned Snapshot(const CityModel& c,const SimulationState& s,RandomState random,std::int16_t month,std::int32_t steps)
{
    Hash h;
    for(unsigned row=0;row<150;++row){const auto* p=c.xmic->data()+row*8;h.Add(p[0],1);h.Add(p[1],1);for(unsigned j=2;j<8;j+=2){h.Add(p[j+1],1);h.Add(p[j],1);}}
    for(auto v:c.xbld)h.Add(v,1);for(auto v:*c.xtxt)h.Add(v,1);for(auto v:s.buildingTileCounts)h.Add(v,2);
    for(auto v:{random.crt,s.census.population,static_cast<unsigned>(s.treasury),s.feedback.native004B20C4,s.utilities->native004B1200})h.Add(v);
    h.Add(s.policeStrengthModifier,2);h.Add(s.feedback.native004B3030,2);
    for(const auto& a:s.accounts){for(auto v:a.amountHistory)h.Add(v);for(auto v:a.rateHistory)h.Add(v);h.Add(a.amount);h.Add(a.rate);h.Add(a.accrual);}
    h.Add(month,2);for(auto v:{s.settlementLatch,s.settings.automaticBudget,s.settings.policies,unsigned(random.feedback),random.game})h.Add(v);
    for(const auto& n:s.messages.notices){for(auto v:n.words)h.Add(v,2);for(auto v:n.bytes)h.Add(v,1);}
    for(auto v:s.census.scanTotals)h.Add(v);h.Add(steps);h.Add(s.settings.newspaperSubscription);h.Add(s.settings.newspaperSelection,2);h.Add(s.settings.eventSuppression);return h.value;
}
void Word(CityModel& c,unsigned index,unsigned value){for(int b=3;b>=0;--b){c.misc[index*4+b]=static_cast<std::uint8_t>(value);value>>=8;}}
void Bootstrap(CityModel& c,unsigned steps)
{
    Word(c,0,0x122);Word(c,3,1950);Word(c,4,steps);Word(c,1019,4);Word(c,25,6);Word(c,26,15);
    c.xtrf.emplace();c.xplt.emplace();c.xval.emplace();c.xcrm.emplace();c.xplc.emplace();c.xfir.emplace();c.xpop.emplace();c.xrog.emplace();
    c.xmic.emplace();c.xthg.emplace();c.xtxt.emplace();
}
struct ReferenceHost:Phase0CallbackHost
{
    unsigned profile,index=0,waits=0,releases=0;std::optional<unsigned> presentedFrame;bool normalized=false,newspaper=false,leaked=false;
    explicit ReferenceHost(unsigned p):profile(p){}
    unsigned Target()const{return profile==0?25:profile==4?75:300;}
    SimulationEnvironment Environment(const SimulationSession&)override
    {
        SimulationEnvironment e{0,AdvisoryInputs{NoticeInsertionInputs{std::nullopt,1,0},std::nullopt}};
        e.phase0.emplace();e.phase0->minimized=profile==2;e.phase0->annualView=AnnualMicroView{123,false};
        e.phase0->removal.emplace();e.phase0->removal->receiverToken=123;e.phase0->removal->environment.tile.view.clip={-10000,-10000,10000,10000};return e;
    }
    void Normalize(SimulationSession& session,std::uint64_t id)
    {
        auto city=std::make_unique<CityModel>();Bootstrap(*city,Target()-1);
        unsigned slot=1;for(unsigned kind:{0xc9u,0xe9u,0xf4u,0xd7u,0xd2u,0xd8u})(*city->xmic)[slot++*8]=static_cast<std::uint8_t>(kind);
        (*city->xmic)[9]=50;(*city->xtxt)[17*128+29]=52;
        for(int dx=0;dx<4;++dx)for(int dy=0;dy<4;++dy)city->xbld[(17+dx)*128+29-dy]=0xc9;
        auto state=std::make_unique<SimulationState>();state->utilities.emplace();state->utilities->native004B1200=0x12345;
        state->buildingTileCounts[0xc9]=state->buildingTileCounts[0xd8]=16;state->buildingTileCounts[0xd2]=state->buildingTileCounts[0xd7]=1;
        state->census.population=3000;state->statistics.crime=1000;state->policeStrengthModifier=1;state->treasury=1000;state->census.scanTotals.fill(37);
        for(unsigned i=0;i<16;++i){auto& a=state->accounts[i];a.amount=(i+1)*3;a.rate=i+2;
            const auto bits=i*123456789u+25;a.accrual=bits<=0x7fffffffu?static_cast<int>(bits):-1-static_cast<int>(0xffffffffu-bits);}
        state->settlementLatch=profile==0?0:0x80000000u;state->settings.automaticBudget=profile==1||profile==8?1:0;
        state->settings.newspaperSubscription=profile==4?1:0;state->settings.newspaperSelection=2;
        session.CallbackCity(id)=std::move(*city);session.CallbackState(id)=std::move(*state);session.CallbackStreams(id)=Random({7,11,9});session.CallbackAnnualRuntime(id)={0,""};
        auto& redraw=session.CallbackRedraw(id);redraw={};redraw.dirty={0,-1000,0,0};redraw.diagonalBounds={1000,1000,0,0};normalized=true;
    }
    bool Record(unsigned stage,unsigned hash,unsigned frame,std::string& error,unsigned value=0)
    {
        if(index>=phase0DriverCounts[profile]){error="unexpected extra callback";return false;}
        const auto expected=phase0DriverReferences[profile][index++];
        if(expected.stage!=stage||expected.state!=hash||expected.frame!=frame||expected.value!=value){
            char message[220];std::snprintf(message,sizeof(message),"profile%u boundary%u stage%u: state%08X expected%08X, frame%08X expected%08X, arg%u expected%u",profile,index-1,stage,hash,expected.state,frame,expected.frame,value,expected.value);error=message;return false;
        }return true;
    }
    bool Handle(SimulationSession& session,const PendingPhase0Call& c,std::string& error)override
    {
        if(!normalized){if(c.kind!=Phase0CallbackKind::Outer||c.outer!=Phase0Stage::NeedsTitle){error="missing fixture title";return false;}Normalize(session,c.id);}
        unsigned stage=0,frame=0,value=0;
        if(c.kind==Phase0CallbackKind::Outer){switch(c.outer){
            case Phase0Stage::NeedsTitle:stage=10;break;case Phase0Stage::NeedsBudgetPrepare:stage=20;break;
            case Phase0Stage::NeedsBudgetStop:stage=21;break;case Phase0Stage::NeedsBudgetMusic:stage=22;break;
            case Phase0Stage::NeedsBudgetDialog:stage=23;break;case Phase0Stage::NeedsBudgetFinish:stage=24;break;
            case Phase0Stage::NeedsNewspaperConstruct:stage=30;break;case Phase0Stage::NeedsNewspaperShow:stage=31;break;case Phase0Stage::NeedsNewspaperDestroy:stage=32;break;
            default:break;}}
        else if(c.kind==Phase0CallbackKind::Finance&&c.finance==MonthlyFinanceStage::NeedsTitle)stage=1;
        else if(c.kind==Phase0CallbackKind::PlantEntry){stage=40;if(!c.entry){error="missing actual entry";return false;}}
        else if(c.kind==Phase0CallbackKind::PlantTail){stage=42;const auto* ordinary=c.removal?std::get_if<OrdinaryRemovalStepEffects>(&*c.removal):nullptr;if(!ordinary||!ordinary->footprint||!ordinary->redraw){error="missing actual tail";return false;}}
        else if(c.kind==Phase0CallbackKind::PlantPresent){
            const auto* ordinary=c.removal?std::get_if<OrdinaryRemovalStepEffects>(&*c.removal):nullptr;
            if(presentedFrame||!ordinary||!ordinary->frame||ordinary->frame->events.empty()||ordinary->frame->events.back().kind!=RemovalExplosionEventKind::Present){error="missing actual Present";return false;}
            Hash h;for(const auto& r:ordinary->frame->requests){h.Add(r.sprite,2);h.Add(r.x,2);h.Add(r.y,2);h.Add(r.flip,2);}presentedFrame=h.value;
            // The original capture's Present adapter returns without numeric edits;
            // its next recorded boundary is the actual wait, checked below.
            return true;
        }
        else if(c.kind==Phase0CallbackKind::PlantWait){
            stage=41;const auto* ordinary=c.removal?std::get_if<OrdinaryRemovalStepEffects>(&*c.removal):nullptr;
            if(!presentedFrame||!ordinary||ordinary->frame||ordinary->events.empty()||ordinary->events.back().kind!=OrdinaryRemovalEventKind::Wait){error="missing actual wait intent";return false;}
            frame=*presentedFrame;presentedFrame.reset();value=ordinary->events.back().value;
        }
        if(stage==22)value=c.music.value_or(0);
        if(stage==31)value=static_cast<unsigned>(c.newspaperSelection.value_or(0));
        if(!stage){error="unsupported reference callback";return false;}
        const auto& read=std::as_const(session);
        if(!Record(stage,Snapshot(read.CallbackCity(c.id),read.CallbackState(c.id),read.CallbackStreams(c.id).State(),read.CallbackMonth(c.id),read.CallbackSteps(c.id)),frame,error,value))return false;
        if(stage==1)session.CallbackState(c.id).treasury=1000;
        if(stage==21&&profile>=5&&profile<=7){const std::uint16_t seeds[]={2,0x8000,0x8001};auto random=session.CallbackStreams(c.id).State();random.feedback=seeds[profile-5];session.CallbackStreams(c.id)=Random(random);}
        if(stage==22&&!c.music){error="missing music selection";return false;}
        if(stage==23&&profile==4){session.CallbackMonth(c.id)=3;session.CallbackSteps(c.id)=200;}
        if(stage==30){if(newspaper){error="duplicate newspaper construction";return false;}newspaper=true;session.CallbackState(c.id).settings.newspaperSelection=0xffff;}
        if(stage==31){if(!newspaper||c.newspaperSelection!=-1){error="newspaper lifetime/selection";return false;}session.CallbackMonth(c.id)=7;session.CallbackSteps(c.id)=225;}
        if(stage==32){if(!newspaper){error="missing newspaper owner";return false;}newspaper=false;session.CallbackSteps(c.id)=300;}
        if(stage==41){++waits;if(profile==8&&waits==1){session.CallbackMonth(c.id)=7;session.CallbackState(c.id).settings.newspaperSubscription=1;session.CallbackState(c.id).census.scanTotals.fill(91);}}
        return true;
    }
    void ReleaseOperation(std::uint64_t)noexcept override{++releases;if(newspaper)leaked=true;newspaper=false;}
};
int main()
{
    if(!OriginalSettlementFactors())return 0;
    for(unsigned profile=0;profile<9;++profile){
        std::string error;auto city=std::make_unique<CityModel>();ReferenceHost host(profile);Bootstrap(*city,host.Target()-1);
        SimulationInputs inputs({7,11,9},StatisticsScratch::Storage{});inputs.phase0.emplace();inputs.phase0->annual={0,""};
        inputs.phase23.emplace();inputs.phase23->metrics.assign(1500,MarkerSpriteMetrics{8,8});
        SimulationSession session;if(!session.Load(*city,inputs,error)){std::fprintf(stderr,"load: %s\n",error.c_str());return 1;}
        Phase0CallbackDriver driver(session,host);session.Heartbeat();auto result=driver.Advance();unsigned callbacks=0;
        while(result&&result->status==AdvanceStatus::NeedsCallback){
            if(++callbacks>40||driver.DispatchPending(error)!=Phase0DispatchStatus::Handled){std::fprintf(stderr,"headless reference: %s\n",error.c_str());return 1;}
            result=driver.Advance();
        }
        if(!result||!result->completed){std::fprintf(stderr,"incomplete profile%u: %s\n",profile,result?result->error.c_str():"cancelled");return 1;}
        const auto final=Snapshot(session.City(),session.State(),session.RandomStreams(),static_cast<std::int16_t>(session.Calendar().month),static_cast<std::int32_t>(session.Calendar().steps));
        if(!host.Record(99,final,0,error)||host.index!=phase0DriverCounts[profile]||host.newspaper||host.leaked||host.presentedFrame||host.releases!=1){std::fprintf(stderr,"final reference: %s\n",error.c_str());return 1;}
    }
    std::puts("headless Session driver matches all98 original callback snapshots/sprite packets");return 0;
}
