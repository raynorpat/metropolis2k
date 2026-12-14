#include "tools/HeadlessSimulationHost.h"
#include "sim/OriginalTables.h"
#include "bridge_chain_fixture.h"
#include <cstdio>
#include <memory>
#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"FAIL headless host:%d: %s (%s)\n",__LINE__,#c,error.c_str());return 1;}}while(0)
using namespace sc2k::sim;
void Word(CityModel& city,unsigned index,std::uint32_t value){for(int b=3;b>=0;--b){city.misc[index*4+b]=static_cast<std::uint8_t>(value);value>>=8;}}
int AnnualHostTests(CityModel& city,const SimulationInputs& inputs)
{
    std::string error;
    Word(city,4,299);Word(city,911,1);Word(city,1020,1);Word(city,1025,0);Word(city,1026,1);Word(city,1021,1);
    SimulationEnvironment env{1,AdvisoryInputs{NoticeInsertionInputs{OriginalNoticePriorities(),0,0},OriginalNoticeDecayRates()}};
    env.phase0.emplace();env.phase0->minimized=false;env.phase0->annualView=AnnualMicroView{1,false};
    for(unsigned profile=0;profile<4;++profile){
        city.xmic->fill(0);city.xtxt->fill(0);city.xbld.fill(0);
        if(profile!=2){(*city.xmic)[8]=0xc9;(*city.xmic)[9]=profile==0?49:51;(*city.xtxt)[17*128+29]=52;city.xbld[17*128+29]=0xc9;}
        else{
            for(unsigned i=0;i<4816;++i)city.xbld[i]=0xfe;
            for(unsigned slot=1;slot<150;++slot){auto* row=city.xmic->data()+slot*8;row[0]=0xfe;row[1]=10;row[2]=0xff;row[3]=0xff;row[4]=0xea;row[5]=0x60;}
        }
        auto runEnv=env;auto runInputs=inputs;
        if(profile==3){
            runEnv.phase0->removal=Phase0RemovalInput{1,0,{},false};
            runInputs.phase23.emplace();runInputs.phase23->metrics.assign(1500,{8,8});
            city.xund.emplace();
            for(int dx=0;dx<4;++dx)for(int dy=0;dy<4;++dy)city.xbld[(17+dx)*128+29-dy]=0xc9;
        }
        SimulationSession session;sc2k::tools::HeadlessSimulationHost host(runEnv);Phase0CallbackDriver driver(session,host);
        CHECK(session.Load(city,runInputs,error));const auto originalMic=*session.City().xmic;const auto originalRandom=session.RandomStreams();
        session.Heartbeat();auto result=driver.Advance();unsigned warning=0,center=0,message=0;
        for(unsigned guard=0;result&&result->status==AdvanceStatus::NeedsCallback&&guard<200;++guard){
            const auto c=*result->callback;
            if(c.kind==Phase0CallbackKind::Annual){
                CHECK(session.ClaimCallback(c.id,error));const auto claimed=*session.PendingPhase0Callback();
                const auto before=session.CallbackStreams(c.id).State();
                if(c.annual==AnnualMicroStage::NeedsNewspaper){CHECK(c.notice&&c.notice->id==36&&c.notice->parameter==0);++warning;}
                else if(c.annual==AnnualMicroStage::NeedsCenter){CHECK((c.location==std::array<std::int16_t,2>{17,29}));++center;}
                else if(c.annual==AnnualMicroStage::NeedsMessage){CHECK(c.message&&*c.message==0x211);++message;}
                else CHECK(false);
                const auto treasury=session.CallbackState(c.id).treasury;
                CHECK(host.Handle(session,claimed,error));
                const auto after=session.CallbackStreams(c.id).State();
                CHECK(before.game==after.game&&before.crt==after.crt&&before.feedback==after.feedback);
                CHECK(session.CallbackState(c.id).treasury==treasury);
                CHECK(session.ResolveCallback(c.id,error));
            }else CHECK(driver.DispatchPending(error)==Phase0DispatchStatus::Handled);
            result=driver.Advance();
        }
        CHECK(result);
        if(profile==0){CHECK(result->completed&&warning==1&&center==0&&message==0);CHECK((*session.City().xmic)[9]==50);}
        else if(profile==3){CHECK(result->completed&&warning==1&&center==1&&message==0);CHECK(session.City().xbld[17*128+29]!=0xc9);}
        else{
            CHECK(result->status==AdvanceStatus::Failed&&!result->completed&&session.Calendar().steps==299);
            CHECK(*session.City().xmic==originalMic);
            const auto random=session.RandomStreams();CHECK(random.game==originalRandom.game&&random.crt==originalRandom.crt&&random.feedback==originalRandom.feedback);
            CHECK(profile==1?(warning==1&&center==1&&message==0):(warning==0&&center==0&&message==1));
        }
    }
    return 0;
}
int GrowthHostTests(CityModel& city)
{
    std::string error;Word(city,4,2);Word(city,911,0);Word(city,1025,0);
    city.xbld.fill(0);city.xzon.fill(0);city.xbit.fill(0);city.xtxt->fill(0);city.xmic->fill(0);city.xund.emplace();city.xbld[4*128+4]=0x51;
    SimulationInputs inputs({7,0,0},StatisticsScratch::Storage{});inputs.growth.emplace();inputs.phase23.emplace();inputs.phase23->metrics.assign(1500,{8,8});
    SimulationEnvironment env{1,AdvisoryInputs{NoticeInsertionInputs{OriginalNoticePriorities(),0,0},OriginalNoticeDecayRates()}};
    env.growth.emplace();env.growth->receiver=RemovalReceiver{1,false};env.growth->removalReceivers.push_back({1,0,{},false});
    SimulationSession session;sc2k::tools::HeadlessSimulationHost host(env);Phase0CallbackDriver driver(session,host);
    CHECK(session.Load(city,inputs,error));session.Heartbeat();auto result=driver.Advance();unsigned centers=0,entries=0,tails=0;
    for(unsigned guard=0;result&&result->status==AdvanceStatus::NeedsCallback&&guard<100;++guard){
        CHECK(result->growthCallback);const auto c=*result->growthCallback;
        centers+=c.kind==GrowthCallbackKind::Center;entries+=c.kind==GrowthCallbackKind::Entry;tails+=c.kind==GrowthCallbackKind::Tail;
        if(c.kind==GrowthCallbackKind::Center){
            CHECK(session.ClaimGrowthCallback(c.id,error));const auto claimed=*session.PendingGrowthCallback();
            CHECK(session.GrowthCallbackCity(c.id).xbld[4*128+4]==0x51);
            CHECK(host.HandleGrowth(session,claimed,error));
            CHECK(session.GrowthCallbackCity(c.id).xbld[4*128+4]==0x51);
            CHECK(session.ResolveGrowthCallback(c.id,error));
        }else CHECK(driver.DispatchPending(error)==Phase0DispatchStatus::Handled);
        auto stale=c;stale.claimed=true;CHECK(!host.HandleGrowth(session,stale,error));
        result=driver.Advance();
    }
    CHECK(result&&result->completed&&session.Calendar().steps==3&&centers==1&&entries==1&&tails==1);
    CHECK(session.City().xbld[4*128+4]!=0x51&&host.RemovalEffects().OutstandingBindings()==0);
    CHECK(host.RemovalEffects().TraceTotal()>0);
    return 0;
}
int NestedGrowthHostTests(CityModel& city,bool cancel)
{
    std::string error;Word(city,4,2);city.xbld.fill(0);city.xzon.fill(0);city.xbit.fill(0);city.xbld[20*128+28]=0x51;city.xund.emplace();
    SimulationInputs inputs({7,0,0},StatisticsScratch::Storage{});inputs.growth.emplace();inputs.phase23.emplace();inputs.phase23->metrics.assign(1500,{8,8});
    SimulationEnvironment env{1,AdvisoryInputs{NoticeInsertionInputs{OriginalNoticePriorities(),0,0},OriginalNoticeDecayRates()}};
    env.growth.emplace();env.growth->receiver=RemovalReceiver{123,false};
    for(auto token:{123u,456u}){Phase0RemovalInput r;r.receiverToken=token;r.receiverZoom=token==123?0:2;r.environment.activeViewToken=456;
        r.environment.tile.view.zoom=1;r.environment.tile.view.originX=100;r.environment.tile.view.originY=200;
        r.environment.tile.view.clip={-10000,-10000,10000,10000};r.environment.tile.view.automaticInvalidate=1;
        r.environment.redraw.view.zoom=r.receiverZoom;r.environment.redraw.viewClip=r.environment.redraw.client={-10000,-10000,10000,10000};
        r.environment.redraw.activeView.view={1,100,200};env.growth->removalReceivers.push_back(r);}
    SimulationSession session;sc2k::tools::HeadlessSimulationHost host(env);Phase0CallbackDriver driver(session,host);
    CHECK(session.Load(city,inputs,error));session.Heartbeat();auto result=driver.Advance();unsigned childWaits=0,nested=0;
    for(unsigned guard=0;result&&result->status==AdvanceStatus::NeedsCallback&&guard<100;++guard){
        CHECK(result->growthCallback);const auto c=*result->growthCallback;
        if(c.kind==GrowthCallbackKind::Center){
            CHECK(session.ClaimGrowthCallback(c.id,error));const auto claimed=*session.PendingGrowthCallback();
            // Install the existing mixed bridge/plant fixture at an actual
            // writable callback boundary, as in the independent driver suite.
            ChainFixture fixture(168);session.GrowthCallbackCity(c.id)=*fixture.city;
            auto& state=session.GrowthCallbackState(c.id);state.buildingTileCounts[0xc9]=16;state.buildingTileCounts[0x61]=3;state.controls.mode=0;state.waterLevel=0;
            session.GrowthCallbackStreams(c.id)=Random({7,11,9});
            CHECK(host.HandleGrowth(session,claimed,error));CHECK(session.ResolveGrowthCallback(c.id,error));
        }else if(c.kind==GrowthCallbackKind::Wait&&c.removalDepth==2&&++childWaits==4){
            CHECK(session.ClaimGrowthCallback(c.id,error));const auto claimed=*session.PendingGrowthCallback();
            session.GrowthCallbackCity(c.id).xund.reset();
            CHECK(host.HandleGrowth(session,claimed,error));CHECK(session.ResolveGrowthCallback(c.id,error));
        }else if(c.kind==GrowthCallbackKind::Repair){
            CHECK(!cancel&&nested==1&&childWaits==4&&host.RemovalEffects().OutstandingBindings()==1);
            CHECK(host.RemovalEffects().RetiredBindings()==1&&(host.RemovalEffects().LastRetiredBinding()==sc2k::tools::RemovalBindingKey{c.operationId,c.invocation,2}));
            CHECK(driver.DispatchPending(error)==Phase0DispatchStatus::Failed&&error.find("fabricate")!=std::string::npos);
            CHECK(host.RemovalEffects().OutstandingBindings()==0&&host.RemovalEffects().RetiredBindings()==2&&(host.RemovalEffects().LastRetiredBinding()==sc2k::tools::RemovalBindingKey{c.operationId,c.invocation,1}));
            result=driver.Advance();CHECK(result&&result->status==AdvanceStatus::Failed&&session.Calendar().steps==2&&session.City().xbld[20*128+28]==0x51);
            return 0;
        }else{
            if(c.kind==GrowthCallbackKind::Nested){CHECK(c.nestedReceiverToken==456);++nested;}
            CHECK(driver.DispatchPending(error)==Phase0DispatchStatus::Handled);
            if(cancel&&c.kind==GrowthCallbackKind::Entry&&c.removalDepth==2){
                CHECK(host.RemovalEffects().OutstandingBindings()==2);session.Reset();driver.Synchronize();
                CHECK(host.RemovalEffects().OutstandingBindings()==0&&host.RemovalEffects().RetiredBindings()==2&&(host.RemovalEffects().LastRetiredBinding()==sc2k::tools::RemovalBindingKey{c.operationId,c.invocation,1}));return 0;
            }
        }
        result=driver.Advance();
    }
    CHECK(false); // Must reach actual Repair or cancellation with two live bindings.
}
int GrowthTileHostTests(CityModel& city)
{
    std::string error;Word(city,4,2);Word(city,915,0);Word(city,1002,0);
    city.xbld.fill(0);city.xzon.fill(0);city.xbit.fill(0x80);city.xbld[1]=0xc6;city.xund.emplace();city.xtxt.emplace();city.xmic->fill(0);(*city.xmic)[0]=0xfb;(*city.xmic)[1]=0xa5;
    for(int y=1;y<6;++y)city.xbld[128+y]=0xdd;for(int y:{8,12})city.xzon[4*128+y]=8;
    std::array<unsigned,256> counts{};for(unsigned i=0;i<city.xbld.size();++i)++counts[city.xbld[i]];for(unsigned id=0;id<256;++id)Word(city,124+id,counts[id]);
    SimulationInputs inputs({7,3,0},StatisticsScratch::Storage{});inputs.growth.emplace();inputs.phase23.emplace();inputs.phase23->metrics.assign(1500,{8,8});
    SimulationEnvironment env{1,AdvisoryInputs{NoticeInsertionInputs{OriginalNoticePriorities(),0,0},OriginalNoticeDecayRates()}};
    env.growth.emplace();env.growth->receiver=RemovalReceiver{1,false};env.growth->tile.view.clip={-100000,-100000,100000,100000};env.growth->tile.view.automaticInvalidate=1;
    SimulationSession session;sc2k::tools::HeadlessSimulationHost host(env);Phase0CallbackDriver driver(session,host);
    CHECK(session.Load(city,inputs,error));session.Heartbeat();auto result=driver.Advance();unsigned callbacks=0;
    for(unsigned guard=0;result&&result->status==AdvanceStatus::NeedsCallback&&guard<10;++guard){
        CHECK(result->growthCallback&&result->growthCallback->kind==GrowthCallbackKind::TileEffects);
        const auto c=*result->growthCallback;CHECK(c.tile.port&&c.tile.port->activeInvalidations==1&&!c.tile.port->shipSound);
        CHECK(driver.DispatchPending(error)==Phase0DispatchStatus::Handled);++callbacks;result=driver.Advance();
    }
    CHECK(result&&result->completed&&callbacks==2&&session.City().xbld[4*128+8]==0xe1&&session.City().xbld[4*128+12]==0xea);
    CHECK((host.RemovalEffects().Trace()==std::vector<std::string>{"invalidate.active","invalidate.active"}));return 0;
}
int CommittedHostEffects(sc2k::tools::HeadlessSimulationHost& host)
{
    std::string error;AdvanceResult result;CHECK(!host.ConsumeCommitted(result,error));result.completed=true;
    result.unlockEffects.presentation={2,true};
    auto& milestone=result.phase22Effects.milestone;milestone.count=2;
    milestone.events[0].kind=MilestoneEffectKind::Cursor;milestone.events[0].first=24;
    milestone.events[1].kind=MilestoneEffectKind::Message;milestone.events[1].first=0x211;
    auto& tail=result.phase22Effects.terminal;tail.count=1;tail.invocations[0].effects.count=3;
    tail.invocations[0].effects.events[0]={TerminalEffectKind::Sound,504};
    tail.invocations[0].effects.events[1]={TerminalEffectKind::Text,42,123};
    tail.invocations[0].effects.events[2]={TerminalEffectKind::Dialog,43,124};
    result.phase23Effects.events={{Phase23EventKind::RefreshPanel,0x80}};
    result.phase24Effects.events={{Phase24EventKind::RefreshToolbar},{Phase24EventKind::RefreshPanel,0xf6},{Phase24EventKind::SetAdvice},{Phase24EventKind::RefreshStatus}};
    result.phase24Effects.advice.code=3;result.phase24Effects.advice.statusResource=77;result.phase24Effects.status={99,2,3,4};
    CHECK(host.ConsumeCommitted(result,error));
    CHECK((host.RemovalEffects().Trace()==std::vector<std::string>{"unlock.mark5","unlock.menu","unlock.menu","milestone.cursor:24","milestone.message:529:0","terminal.sound:504","terminal.text:42:123","terminal.dialog:43:124","phase23.panel:128","phase24.toolbar","phase24.panel:246","phase24.advice:3:77","phase24.status:99:2:3:4"}));
    result={};result.completed=true;result.phase23Effects.events={{Phase23EventKind::DrawView,0}};CHECK(!host.ConsumeCommitted(result,error));
    result.phase23Effects.events={{static_cast<Phase23EventKind>(255),0}};CHECK(!host.ConsumeCommitted(result,error));
    return 0;
}
int main()
{
    std::string error;
    SimulationEnvironment env{1,AdvisoryInputs{NoticeInsertionInputs{OriginalNoticePriorities(),1,0},OriginalNoticeDecayRates()}};
    env.phase0.emplace();env.phase0->minimized=false;env.phase0->annualView=AnnualMicroView{1,false};
    sc2k::tools::HeadlessSimulationHost host(env);SimulationSession session;
    CHECK(CommittedHostEffects(host)==0);
    PendingPhase0Call forged;forged.claimed=true;forged.kind=Phase0CallbackKind::Outer;forged.outer=Phase0Stage::NeedsTitle;
    CHECK(!host.Handle(session,forged,error));
    PendingGrowthCall growth;growth.claimed=true;growth.kind=GrowthCallbackKind::Repair;
    CHECK(!host.HandleGrowth(session,growth,error));
    if(!OriginalGraphMinima()){std::puts("SKIP asset-backed callback trajectory: original tables unavailable");return 0;}
    auto city=std::make_unique<CityModel>();
    Word(*city,0,0x122);Word(*city,3,1950);Word(*city,4,74);Word(*city,1019,4);Word(*city,25,6);Word(*city,26,15);Word(*city,1025,1);
    city->xtrf.emplace();city->xplt.emplace();city->xval.emplace();city->xcrm.emplace();city->xplc.emplace();city->xfir.emplace();
    city->xpop.emplace();city->xrog.emplace();city->xmic.emplace();city->xthg.emplace();city->xtxt.emplace();
    // Budget open while playback=1 still consumes the original feedback draw.
    Word(*city,911,1);Word(*city,1020,0);
    SimulationInputs inputs({7,11,9},StatisticsScratch::Storage{});inputs.phase0.emplace();inputs.phase0->annual={0,"USA"};
    Phase0CallbackDriver driver(session,host);
    CHECK(session.Load(*city,inputs,error));session.Heartbeat();auto result=driver.Advance();
    unsigned music=0,construct=0,show=0,destroy=0;
    for(unsigned guard=0;result&&result->status==AdvanceStatus::NeedsCallback&&guard<100;++guard){
        const auto c=*result->callback;
        music+=c.outer==Phase0Stage::NeedsBudgetMusic;construct+=c.outer==Phase0Stage::NeedsNewspaperConstruct;
        show+=c.outer==Phase0Stage::NeedsNewspaperShow;destroy+=c.outer==Phase0Stage::NeedsNewspaperDestroy;
        if(c.outer==Phase0Stage::NeedsBudgetMusic){
            CHECK(session.ClaimCallback(c.id,error));auto claimed=*session.PendingPhase0Callback();
            const auto before=session.CallbackStreams(c.id).State();
            auto foreign=claimed;++foreign.operationId;CHECK(!host.Handle(session,foreign,error));
            claimed.outer=Phase0Stage::NeedsNewspaperConstruct; // host uses canonical current payload
            CHECK(host.Handle(session,claimed,error));
            const auto after=session.CallbackStreams(c.id).State();
            CHECK(before.game==after.game&&before.crt==after.crt&&before.feedback==after.feedback);
            CHECK(session.ResolveCallback(c.id,error));
        }else CHECK(driver.DispatchPending(error)==Phase0DispatchStatus::Handled);
        auto stale=c;stale.claimed=true;CHECK(!host.Handle(session,stale,error)); // resolved identity is never replayable
        result=driver.Advance();
    }
    CHECK(result&&result->completed&&result->phase0Effects.budgetFeedbackDraws==1);
    CHECK(music==1&&construct==1&&show==1&&destroy==1&&session.Calendar().steps==75);
    // Cancel after construction, then reuse the same host for a new operation.
    CHECK(session.Load(*city,inputs,error));session.Heartbeat();result=driver.Advance();
    for(unsigned guard=0;result->callback&&result->callback->outer!=Phase0Stage::NeedsNewspaperConstruct&&guard<100;++guard){CHECK(driver.DispatchPending(error)==Phase0DispatchStatus::Handled);result=driver.Advance();}
    CHECK(result->callback&&result->callback->outer==Phase0Stage::NeedsNewspaperConstruct);CHECK(driver.DispatchPending(error)==Phase0DispatchStatus::Handled);
    session.Reset();driver.Synchronize();
    CHECK(session.Load(*city,inputs,error));session.Heartbeat();result=driver.Advance();
    for(unsigned guard=0;result&&result->status==AdvanceStatus::NeedsCallback&&guard<100;++guard){CHECK(driver.DispatchPending(error)==Phase0DispatchStatus::Handled);result=driver.Advance();}
    CHECK(result&&result->completed);
    // Annual low-funds callbacks leave the numeric auto-budget transition to core.
    Word(*city,4,299);Word(*city,911,1);Word(*city,1020,1);Word(*city,1025,0);Word(*city,5,0xffffffffu);
    CHECK(session.Load(*city,inputs,error));session.Heartbeat();result=driver.Advance();
    unsigned disable=0,refresh=0,lowFunds=0;
    std::vector<MonthlyFinanceStage> finance;
    for(unsigned guard=0;result&&result->status==AdvanceStatus::NeedsCallback&&guard<100;++guard){
        const auto c=*result->callback;
        if(c.kind==Phase0CallbackKind::Finance){
            finance.push_back(c.finance);
            disable+=c.finance==MonthlyFinanceStage::NeedsDisableAutoBudget;
            refresh+=c.finance==MonthlyFinanceStage::NeedsRefreshViews;
            lowFunds+=c.finance==MonthlyFinanceStage::NeedsLowFundsMessage;
        }
        if(c.kind==Phase0CallbackKind::Finance&&c.finance==MonthlyFinanceStage::NeedsDisableAutoBudget){
            CHECK(session.ClaimCallback(c.id,error));const auto claimed=*session.PendingPhase0Callback();
            CHECK(session.CallbackState(c.id).settings.automaticBudget==1);
            CHECK(host.Handle(session,claimed,error));
            CHECK(session.CallbackState(c.id).settings.automaticBudget==1);
            CHECK(session.ResolveCallback(c.id,error));
        }else if(c.kind==Phase0CallbackKind::Finance&&c.finance==MonthlyFinanceStage::NeedsRefreshViews){
            CHECK(session.ClaimCallback(c.id,error));const auto claimed=*session.PendingPhase0Callback();
            CHECK(session.CallbackState(c.id).settings.automaticBudget==0);
            CHECK(host.Handle(session,claimed,error));CHECK(session.ResolveCallback(c.id,error));
        }else CHECK(driver.DispatchPending(error)==Phase0DispatchStatus::Handled);
        result=driver.Advance();
    }
    CHECK(result&&result->completed&&session.State().settings.automaticBudget==0);
    CHECK(disable==1&&refresh==1&&lowFunds==1);
    CHECK((finance==std::vector<MonthlyFinanceStage>{MonthlyFinanceStage::NeedsTitle,MonthlyFinanceStage::NeedsDisableAutoBudget,MonthlyFinanceStage::NeedsRefreshViews,MonthlyFinanceStage::NeedsLowFundsMessage}));
    CHECK(AnnualHostTests(*city,inputs)==0);
    CHECK(GrowthHostTests(*city)==0);
    CHECK(NestedGrowthHostTests(*city,false)==0);
    CHECK(NestedGrowthHostTests(*city,true)==0);
    CHECK(GrowthTileHostTests(*city)==0);
    return 0;
}
