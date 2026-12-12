#include "tools/HeadlessSimulationHost.h"
#include "sim/OriginalTables.h"
#include <cstdio>
#include <memory>
#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"FAIL headless host:%d: %s (%s)\n",__LINE__,#c,error.c_str());return 1;}}while(0)
using namespace sc2k::sim;
void Word(CityModel& city,unsigned index,std::uint32_t value){for(int b=3;b>=0;--b){city.misc[index*4+b]=static_cast<std::uint8_t>(value);value>>=8;}}
int main()
{
    std::string error;
    SimulationEnvironment env{1,AdvisoryInputs{NoticeInsertionInputs{OriginalNoticePriorities(),1,0},OriginalNoticeDecayRates()}};
    env.phase0.emplace();env.phase0->minimized=false;env.phase0->annualView=AnnualMicroView{1,false};
    sc2k::tools::HeadlessSimulationHost host(env);SimulationSession session;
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
    return 0;
}
