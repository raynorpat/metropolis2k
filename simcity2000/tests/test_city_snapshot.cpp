#include "data/CityFile.h"
#include "data/SpriteBank.h"
#include "sim/Budget.h"
#include "sim/SpriteMetrics.h"
#include "tools/GameplayEncoding.h"
#include "tools/HeadlessNumericProfile.h"
#include "tools/HeadlessSimulationHost.h"
#include <cstdio>

using namespace sc2k::sim;
using namespace sc2k::tools;
using sc2k::data::CityFile;

#define CHECK(c) do { if (!(c)) { std::fprintf(stderr, "CitySnapshot %d: %s (%s)\n", __LINE__, #c, error.c_str()); return 1; } } while (0)

static int AdvanceMonth(SimulationSession& session, const HeadlessNumericProfile& profile)
{
    std::string error;
    session.SetSpeed(Speed::Swallow);
    HeadlessSimulationHost host(profile.Environment(), 0);
    Phase0CallbackDriver driver(session,host);
    const auto start=session.Calendar().steps;
    for (int i=0; i<25; ++i) {
        auto next=driver.Advance();
        for (int beat=0; next && next->status==AdvanceStatus::NotDue && beat<8; ++beat) {
            session.Heartbeat();
            next=driver.Advance();
        }
        while (next && next->status==AdvanceStatus::NeedsCallback) {
            CHECK(!session.CaptureCity(error) && !error.empty());
            CHECK(driver.DispatchPending(error)==Phase0DispatchStatus::Handled);
            next=driver.Advance();
        }
        if (next && !next->completed) error="Step "+std::to_string(next->step)+
            " status "+std::to_string(int(next->status))+": "+next->error;
        CHECK(next && next->completed && next->status==AdvanceStatus::Advanced);
        CHECK(host.ConsumeCommitted(*next,error));
    }
    CHECK(session.Calendar().steps==start+25);
    return 0;
}

static int RoundTrip(CityModel& source, const HeadlessNumericProfile& profile)
{
    std::string error;
    source.misc.back()=0xad;
    SimulationSession session;
    CHECK(!session.CaptureCity(error) && !error.empty());
    CHECK(session.Load(source,profile.Inputs(),error));
    CHECK(session.CommitTransport({TransportTool::Road,30,47,35,47}).status==EditStatus::Committed);
    CHECK(session.CommitTransport({TransportTool::Pipe,30,47,35,47}).status==EditStatus::Committed);
    CHECK(AdvanceMonth(session,profile)==0);
    session.SetSpeed(Speed::Pause);
    BudgetDraft budget(session.State());
    CHECK(budget.SetRate(0,14) && budget.SetIndustryTax(2,17,false));
    CHECK(budget.SetPolicies(1) && budget.Issue() && session.CommitBudget(budget));
    CHECK(session.CommitLabel(30,47,0,"Snapshot Park"));
    const auto slot=(*session.City().xtxt)[30*128+47];
    CHECK(slot && slot<=50);
    const auto before=EncodeSessionGameplay(session,error);
    const auto rng=session.RandomStreams();
    auto snapshot=session.CaptureCity(error);
    CHECK(snapshot && error.empty());
    CHECK(before && before==EncodeSessionGameplay(session,error));
    CHECK(rng.game==session.RandomStreams().game && rng.crt==session.RandomStreams().crt &&
          rng.feedback==session.RandomStreams().feedback);
    CHECK(snapshot->misc.back()==0xad && snapshot->misc!=source.misc);
    const auto bytes=CityFile::EncodeCity(*snapshot);
    CHECK(session.CommitLabel(30,47,slot,"Replaced"));
    CHECK(bytes==CityFile::EncodeCity(*snapshot));

    const auto loaded=CityFile::LoadBytes(bytes);
    CHECK(loaded && loaded.city.name==source.name);
    SimulationSession restored;
    CHECK(restored.Load(loaded.city,profile.Inputs(),error));
    CHECK(restored.CurrentSpeed()==Speed::Pause && restored.Calendar().steps==9635);
    CHECK(restored.Calendar().month==session.Calendar().month);
    const auto& actual=restored.State();
    const auto& expected=session.State();
    CHECK(actual.treasury==expected.treasury && actual.accounts[0].rate==14);
    CHECK(actual.industries[2].taxRatePercent==17 && actual.settings.policies==expected.settings.policies);
    CHECK(actual.bondCount==expected.bondCount && actual.bondInterestRates==expected.bondInterestRates);
    CHECK(actual.bondInterestRateSum==expected.bondInterestRateSum);
    CHECK(actual.availability.years==expected.availability.years);
    CHECK(actual.availability.masks==expected.availability.masks);
    CHECK(actual.controls.rotation==expected.controls.rotation);
    CHECK(actual.graphHistory==expected.graphHistory && actual.census.population==expected.census.population);
    CHECK(actual.regionalDemand.neighbours[2].quantityA==expected.regionalDemand.neighbours[2].quantityA);
    CHECK(actual.accounts[5].amountHistory==expected.accounts[5].amountHistory);
    CHECK(std::string(actual.labels[slot].begin(),actual.labels[slot].begin()+13)=="Snapshot Park");
    const auto& city=restored.City();
    CHECK(city.xbld==session.City().xbld && city.xund==session.City().xund && city.xtxt==session.City().xtxt);
    CHECK(city.xtrf==session.City().xtrf && city.xpop==session.City().xpop && city.xplt==session.City().xplt);
    CHECK(AdvanceMonth(restored,profile)==0);
    return 0;
}

int main()
{
    std::string error;
    const std::filesystem::path root(SC2K_DEMO_DIR);
    auto loaded=CityFile::Load(root/"DEMOCITY.SC2");
    CHECK(loaded);
    std::vector<MarkerSpriteMetrics> metrics;
    using sc2k::data::SpriteBank;
    CHECK(BuildSpriteMetrics(SpriteBank::Load(root/"SPECIAL.DAT"),SpriteBank::Load(root/"LARGE.DAT"),
                             SpriteBank::Load(root/"SMALLMED.DAT"),metrics,error));
    HeadlessNumericProfile profile({1,1,1},std::move(metrics),std::uint8_t{0});
    CHECK(RoundTrip(loaded.city,profile)==0);
    auto inputs=profile.Inputs();
    SimulationSession session;
    inputs.phase22->terminal.scenarioActive=1;
    CHECK(session.Load(loaded.city,inputs,error));
    CHECK(!session.CaptureCity(error) && !error.empty());
    ++loaded.city.chunkCount;
    CHECK(session.Load(loaded.city,profile.Inputs(),error));
    CHECK(!session.CaptureCity(error) && !error.empty());
    loaded.city.chunkCount=0;
    loaded.city.cnam.reset();
    loaded.city.name="New City";
    CHECK(session.Load(loaded.city,profile.Inputs(),error));
    const auto fresh=session.CaptureCity(error);
    CHECK(fresh && fresh->cnam && (*fresh->cnam)[0]==31 && (*fresh->cnam)[1]=='N');
    CHECK(session.CommitLabel(30,47,0,"123456789012345678901234"));
    CHECK(!session.CaptureCity(error) && error.find("23 bytes")!=std::string::npos);
    const auto tag=(*session.City().xtxt)[30*128+47];
    CHECK(session.CommitLabel(30,47,tag,"12345678901234567890123"));
    CHECK(session.CaptureCity(error));
    CHECK(session.RequestDisaster(Disaster::Earthquake,{32,32}));
    CHECK(!session.CaptureCity(error) && !error.empty());
    return 0;
}
