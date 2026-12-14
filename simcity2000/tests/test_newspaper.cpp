#include "sim/Budget.h"
#include "sim/Phase0CallbackDriver.h"
#include "ui/BudgetHost.h"
#include <cstdio>
#include <memory>
using namespace sc2k::sim;
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr,"Newspaper line %d: %s\n",__LINE__,#x); return 1; } } while(0)
int main()
{
    auto city=std::make_unique<CityModel>();
    auto word=[&](int i,unsigned v){for(int b=3;b>=0;--b){city->misc[4*i+b]=std::uint8_t(v);v>>=8;}};
    word(0,0x122);word(3,1950);word(4,74);word(1019,4);word(25,6);word(26,15);
    word(1021,7);word(911,0);word(1025,1);word(1027,1);
    city->xtrf.emplace();city->xplt.emplace();city->xval.emplace();city->xcrm.emplace();
    city->xplc.emplace();city->xfir.emplace();city->xpop.emplace();city->xrog.emplace();
    city->xmic.emplace();city->xthg.emplace();city->xtxt.emplace();
    SimulationSession session;
    SimulationInputs inputs({7,11,9},StatisticsScratch::Storage{});
    inputs.phase0.emplace();inputs.phase0->annual={123,"USA"};
    std::string error;
    CHECK(OriginalGraphMinima());
    CHECK(session.Load(*city,inputs,error));
    SimulationEnvironment environment{0,AdvisoryInputs{NoticeInsertionInputs{OriginalNoticePriorities(),0,0},OriginalNoticeDecayRates()}};
    environment.phase0.emplace();
    environment.phase0->minimized=false;
    environment.phase0->annualView=AnnualMicroView{1,false};
    sc2k::ui::BudgetHost host(environment,0);
    Phase0CallbackDriver driver(session,host);
    const std::filesystem::path root=SC2K_DEMO_DIR;
    auto data=sc2k::data::TextBank::Load(root/"DATA_USA.IDX",root/"DATA_USA.DAT");
    sc2k::ui::NewspaperBank bank;
    CHECK(bank.Load(data));
    host.bank=&bank;
    auto state=session.State();
    state.messages.notices[0]={{51,0},{1,255,255,255}};
    state.messages.articles[1]={3,0,0,1,2};
    auto issue=bank.Issue(state,"Demo",75,1);
    CHECK(issue.title==3 && issue.stories.size()==7 && issue.stories[6].notice==43);
    CHECK(issue.illustration==403);
    const auto& lead=issue.stories.front();
    Random rng({1,532,1});
    CHECK(lead.entry==303+rng.Crt()%3);
    CHECK(lead.draws==9 && lead.headline.find("Call For Hospitals")==0);
    CHECK(lead.body.find("Yesterday on KSIM, local residents")!=std::string::npos);
    CHECK(issue.stories[6].draws==19 && issue.stories[6].headline.find("Traffic Foul!")==0);
    for (const auto& story:issue.stories) {
        CHECK(!story.headline.empty() && !story.body.empty());
    }
    state.messages.articles[1][1]=2;
    auto extra=bank.Issue(state,"Demo",75,1,AnnualMicroNotice{36,1});
    CHECK(extra.illustration==410);
    CHECK(extra.extra && extra.stories.size()==5 && extra.stories[0].notice==36);
    CHECK(!extra.stories[0].body.empty() && bank.Issue(state,"Demo",75,6).stories.empty());
    state.controls.milestoneIndex=0xffff;
    CHECK(PublicationCount(state)==0);
    state.controls.milestoneIndex=10;
    CHECK(PublicationCount(state)==6);
    CHECK(!session.SelectPublication(1) && session.SelectPublication(0));
    CHECK(!session.ToggleOption(CityOption::Subscription) && session.ToggleOption(CityOption::Extra));
    city->name="Demo";
    word(946,51);word(948,1);word(949,255);word(950,255);word(951,255);
    unsigned calls=0;
    bool guarded=true;
    for (int scenario=0;scenario<6;++scenario) {
        const bool annual=scenario==3 || scenario==4;
        word(911,annual);word(1020,1);
        word(4,annual ? 299 : scenario==2 ? 174 : 74);
        word(1025,scenario<3);word(1026,scenario==3);
        if (annual) { (*city->xmic)[8]=0xc9; (*city->xmic)[9]=48; }
        CHECK(session.Load(*city,inputs,error));
        host.newspaper=[&](const sc2k::ui::Newspaper& paper) {
            ++calls;
            guarded=guarded && !driver.Advance() && driver.DispatchPending(error)==Phase0DispatchStatus::Busy &&
                paper.publication==1 && paper.extra==annual && !paper.stories.empty() &&
                paper.steps==(annual ? 300u : scenario==2 ? 175u : 75u) &&
                (annual ? paper.stories.front().notice==36 : paper.stories.front().notice==51) &&
                (scenario!=2 || paper.stories.front().draws==18) &&
                (!annual || paper.stories.front().draws==11) &&
                (scenario!=0 || (paper.stories.front().draws==lead.draws &&
                    paper.stories.front().headline==lead.headline && paper.stories.front().body==lead.body));
            if (scenario==1) session.Reset();
        };
        session.Heartbeat();
        bool done=false;
        for (int n=0;n<100;++n) {
            auto result=driver.Advance();
            CHECK(result);
            if (result->completed) { done=scenario!=1; break; }
            if (!result->callback) std::fprintf(stderr,"%s\n",result->error.c_str());
            CHECK(result->callback);
            auto status=driver.DispatchPending(error);
            if (status==Phase0DispatchStatus::Cancelled) { done=scenario==1; break; }
            CHECK(status==Phase0DispatchStatus::Handled);
        }
        CHECK(done && guarded && calls==(scenario<4 ? unsigned(scenario+1) : 4u) && !session.PendingPhase0Callback());
    }
    // Replace the only weather template with a self-reference. The decoder
    // must abandon that story without losing unrelated headlines.
    for (auto& entry:data.entries) if (entry.id==1003) {
        const auto pos=entry.text.find("&e+");
        CHECK(pos!=std::string::npos);
        entry.text[pos+1]=char(51);
    }
    for (auto& entry:data.entries) if (entry.id==1000) {
        entry.text[102]=0;
        entry.text[103]=92;
    }
    for (auto& entry:data.entries) if (entry.id==1001) entry.text[103]=1;
    CHECK(bank.Load(data));
    auto damaged=bank.Issue(state,"Demo",75,0);
    CHECK(damaged.stories.front().headline.empty() && !damaged.stories.back().headline.empty());
    for (auto& entry:data.entries) if (entry.id==1002) entry.text[4]=char(255);
    CHECK(!bank.Load(data) && bank.Issue(state,"Demo",75,0).stories.empty());
    return 0;
}
