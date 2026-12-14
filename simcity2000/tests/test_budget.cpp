#include "sim/Budget.h"
#include "sim/Phase0CallbackDriver.h"
#include "ui/BudgetHost.h"
#include <cstdio>
#include <memory>
using namespace sc2k::sim;
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr,"Budget line %d: %s\n",__LINE__,#x); return 1; } } while(0)
int main(int argc,char**)
{
    auto city=std::make_unique<CityModel>();
    auto word=[&](int i,unsigned v){for(int b=3;b>=0;--b){city->misc[4*i+b]=std::uint8_t(v);v>>=8;}};
    word(0,0x122);word(3,1950);word(4,74);word(1019,4);word(25,6);word(26,15);
    word(1021,7);word(911,1);
    city->xtrf.emplace();city->xplt.emplace();city->xval.emplace();city->xcrm.emplace();
    city->xplc.emplace();city->xfir.emplace();city->xpop.emplace();city->xrog.emplace();
    city->xmic.emplace();city->xthg.emplace();city->xtxt.emplace();
    SimulationSession session;
    SimulationInputs inputs({7,11,9},StatisticsScratch::Storage{});
    inputs.phase0.emplace();inputs.phase0->annual={123,"USA"};
    std::string error;
    CHECK(OriginalGraphMinima());
    CHECK(session.Load(*city,inputs,error));
    if (argc>1) {
        CHECK(!session.ToggleOption(CityOption::AutoGoto));
        word(1,1);
        CHECK(session.Load(*city,inputs,error));
        CHECK(session.ToggleOption(CityOption::AutoGoto) && !session.State().settings.autoGoto);
        CHECK(session.ToggleOption(CityOption::AutoBudget) && session.State().settings.automaticBudget);
        CHECK(!session.State().settings.autoGoto);
        return 0;
    }
    SimulationEnvironment environment{0,AdvisoryInputs{NoticeInsertionInputs{OriginalNoticePriorities(),1,0},OriginalNoticeDecayRates()}};
    environment.phase0.emplace();
    environment.phase0->minimized=false;
    sc2k::ui::BudgetHost host(environment,0);
    bool playing=true;
    host.playing=[&] { return playing; };
    CHECK(host.Environment(session).playbackState==1);
    playing=false;
    CHECK(!host.Environment(session).playbackState);
    Random expected(session.RandomStreams());
    const unsigned manual=BudgetMusic(expected);
    CHECK(session.SelectBudgetMusic()==manual && session.RandomStreams().feedback==expected.State().feedback);
    CHECK(session.Load(*city,inputs,error));
    unsigned cues=0,track=0;
    host.budgetMusic=[&](unsigned id) { ++cues; track=id; };
    Phase0CallbackDriver driver(session,host);
    unsigned calls=0;
    bool guarded=false;
    host.show=[&](BudgetDraft& edit,unsigned) {
        ++calls;
        guarded=cues==1 && !session.SelectBudgetMusic() && !driver.Advance() && driver.DispatchPending(error)==Phase0DispatchStatus::Busy &&
            !session.CommitBudget(edit);
        return edit.SetRate(5,65);
    };
    session.Heartbeat();
    for (int n=0;n<40;++n) {
        const auto result=driver.Advance();
        CHECK(result);
        if (result->completed) break;
        CHECK(result->callback);
        CHECK(driver.DispatchPending(error)==Phase0DispatchStatus::Handled);
    }
    CHECK(cues==1 && track==manual);
    CHECK(calls==1 && guarded && session.State().accounts[5].rate==65);
    // Cancel a draft after changing both a rate and the debt schedule.
    host.show=[&](BudgetDraft& edit,unsigned) {
        ++calls;
        edit.SetRate(5,75);
        edit.Issue();
        return false;
    };
    for (int scenario=0;scenario<3;++scenario) {
        word(1020,scenario==1);
        host.minimized=[&]{ return scenario==2; };
        CHECK(session.Load(*city,inputs,error));
        session.Heartbeat();
        for (int n=0;n<40;++n) {
            const auto result=driver.Advance();
            CHECK(result);
            if (result->completed) break;
            CHECK(result->callback);
            CHECK(driver.DispatchPending(error)==Phase0DispatchStatus::Handled);
        }
        CHECK(cues==2);
        CHECK(calls==2 && !session.State().accounts[5].rate && !session.State().bondCount);
    }
    SimulationState state;
    state.accounts[0].amount=900;
    state.accounts[0].rate=10;
    state.accounts[0].accrual=9000;
    const auto forecast=BudgetDraft(state).Forecast(0);
    CHECK(forecast.accrued==10 && forecast.projected==120);
    state.accounts[0].rate=0;
    state.treasury=123;
    state.buildingTileCounts[29]=1000;
    state.regionalDemand.controlA=5;
    state.settings.policies=0x80000000;
    BudgetDraft draft(state);
    CHECK(!draft.SetRate(0,21) && !draft.SetRate(3,1) && !draft.SetRate(5,101));
    CHECK(draft.SetRate(0,20) && draft.SetRate(5,75) && draft.SetRate(15,0));
    CHECK(draft.SetRate(2,12) && draft.SetRate(1,7));
    CHECK(draft.Issue() && draft.Issue() && draft.Repay());
    CHECK(draft.SetPolicies(2|0x20000));
    CHECK(state.treasury==123 && !state.bondCount && !state.accounts[0].rate);
    CHECK(draft.Apply(state));
    CHECK(state.support.native004B30D0==10000);
    CHECK(state.treasury==10123 && state.bondCount==1 && state.bondInterestRateSum==6);
    CHECK(state.accounts[4].amount==1 && state.accounts[4].rate==60000);
    CHECK(state.accounts[3].amount==900 && state.settings.policies==0x80020002);
    CHECK(!(state.availability.additionalMask&16));
    CHECK(state.accounts[5].rate==75 && state.accounts[1].rate==7);
    for(auto& i:state.industries) CHECK(i.taxRatePercent==12);
    CHECK(!draft.SetIndustryTax(11,0,true) && !draft.SetIndustryTax(0,21,true));
    CHECK(draft.SetIndustryTax(1,0,false) && draft.State().accounts[2].rate==11);
    CHECK(draft.SetIndustryTax(2,18,true) && draft.State().accounts[2].rate==18);
    state.regionalDemand.controlA=7;
    BudgetDraft next(state);
    CHECK(next.Issue() && next.Repay() && next.Apply(state));
    CHECK(state.bondInterestRates[0]==8 && state.bondInterestRateSum==8);
    state.treasury=9999;state.buildingTileCounts.fill(0);
    BudgetDraft poor(state);
    CHECK(!poor.Issue() && !poor.Repay());
    state.bondCount=50;state.buildingTileCounts[251]=16;
    CHECK(!BudgetDraft(state).Issue());
    return 0;
}
