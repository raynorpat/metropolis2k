#include "sim/SimulationSession.h"
#include "sim/OriginalTables.h"
#include "data/CityFile.h"
#include "bridge_chain_fixture.h"
#include "port_growth_fixture.h"
#include "growth_scheduled_vehicles_expected.h"
#include "growth_scheduled_callback_expected.h"
#include "growth_scheduled_context_expected.h"
#include "growth_scheduled_f7_expected.h"
#include "growth_scheduled_transport_expected.h"
#include "growth_scheduled_special_expected.h"
#include "growth_scheduled_frontend_expected.h"
#include "growth_scheduled_nested_expected.h"

#include <climits>
#include <cstdio>
#include <filesystem>
#include <memory>
#include <stdexcept>
#include <type_traits>

#define CHECK(condition) do { if (!(condition)) { \
    std::fprintf(stderr,"FAIL session:%d: %s\n",__LINE__,#condition);return 1;} } while(0)

namespace {
using namespace sc2k::sim;
void Word(CityModel& city,unsigned index,std::uint32_t value)
{
    for(int byte=3;byte>=0;--byte) {city.misc[index*4+byte]=static_cast<std::uint8_t>(value);value>>=8;}
}
void SessionFixture(CityModel& city)
{
    Word(city,0,0x122);Word(city,3,1950);Word(city,4,9600);Word(city,1019,4);
    Word(city,25,6);Word(city,26,15);Word(city,912,4);Word(city,124+0xf4,4);
    city.xtrf.emplace();city.xplt.emplace();city.xval.emplace();city.xcrm.emplace();
    city.xplc.emplace();city.xfir.emplace();city.xpop.emplace();city.xrog.emplace();
    city.xmic.emplace();city.xthg.emplace();
    for(int y=50;y<80;++y) {city.xbld[64*128+y]=0x70;city.xbit[64*128+y]=0xb8;}
    city.xbld[64*128+50]=0xc6;city.xbld[64*128+64]=0xdc;
    city.xbld[64*128+65]=0xeb;city.xbld[64*128+66]=0xf4;
}

int LoadAndPacing()
{
    auto city=std::make_unique<CityModel>();SessionFixture(*city);
    SimulationInputs inputs({7,1,9},StatisticsScratch::Storage{});
    SimulationSession session;std::string error;
    CHECK(!session.Ready());CHECK(session.TryAdvance().status==AdvanceStatus::NotLoaded);
    if(!OriginalGraphMinima()) {
        CHECK(!session.Load(*city,inputs,error));CHECK(!error.empty() && !session.Ready());return 0;
    }
    const auto originalFlags=city->xbit;
    CHECK(session.Load(*city,inputs,error));CHECK(error.empty() && session.Ready());
    CHECK(session.Calendar().steps==9600 && session.Calendar().phase==0);
    CHECK(session.Calendar().year==1982 && session.Calendar().month==0);
    CHECK(session.CurrentSpeed()==Speed::Cheetah);
    CHECK(session.State().controls.rememberedSpeed==4);
    CHECK(session.State().utilities && session.State().buildingTileCounts[0xf4]==1);
    CHECK(session.State().feedback.waterCapacityPredicate==1); // Loaded4, before recount1.
    CHECK(city->xbit==originalFlags && !city->xtxt); // Caller-owned inputs unchanged.
    CHECK(session.RandomStreams().game==7 && session.RandomStreams().feedback==9);
    CHECK(session.TryAdvance().status==AdvanceStatus::NotDue);
    session.SetSpeed(Speed::Pause);session.Heartbeat();
    CHECK(session.TryAdvance().status==AdvanceStatus::Paused);
    session.SetSpeed(Speed::Cheetah);session.Heartbeat();
    const auto* snapshot=&session.City();
    Word(*city,6,51);
    CHECK(!session.Load(*city,inputs,error));CHECK(!error.empty());
    CHECK(&session.City()==snapshot && session.CurrentSpeed()==Speed::Cheetah);
    CHECK(session.Calendar().steps==9600);
    const auto advanced=session.TryAdvance(); // Failed reload preserves pending work.
    CHECK(advanced.status==AdvanceStatus::Advanced && advanced.step==9601 && advanced.phase==1);
    CHECK(session.Calendar().steps==9601 && session.State().controls.rememberedSpeed==4);
    CHECK(session.TryAdvance().status==AdvanceStatus::NotDue);
    session.Heartbeat();
    const auto streamsBefore=session.RandomStreams();
    const auto statistics=session.TryAdvance();
    CHECK(statistics.status==AdvanceStatus::Advanced && statistics.phase==2 && statistics.cityChanged);
    CHECK(session.State().statistics.pollution>0 && session.Calendar().steps==9602);
    CHECK(session.RandomStreams().crt==streamsBefore.crt && session.RandomStreams().game==streamsBefore.game &&
        session.RandomStreams().feedback==streamsBefore.feedback);
    session.Heartbeat();
    const auto flags=session.City().xbit;const auto random=session.RandomStreams();
    const auto failed=session.TryAdvance();
    CHECK(failed.status==AdvanceStatus::Failed && failed.step==9603 && failed.phase==3);
    CHECK(failed.call=="00429D26" && !failed.error.empty());
    CHECK(session.Calendar().steps==9602 && session.City().xbit==flags);
    CHECK(session.RandomStreams().crt==random.crt);
    session.SetSpeed(Speed::Swallow);session.Heartbeat();
    CHECK(session.TryAdvance().status==AdvanceStatus::Failed && session.Calendar().steps==9602);
    CHECK(!session.Load(*city,inputs,error));CHECK(session.TryAdvance().status==AdvanceStatus::Failed);
    Word(*city,6,0);CHECK(session.Load(*city,inputs,error));
    CHECK(session.TryAdvance().status==AdvanceStatus::NotDue);
    session.Reset();CHECK(!session.Ready());
    CHECK(session.TryAdvance().status==AdvanceStatus::NotLoaded);
    return 0;
}

int IndependentAndTransactional()
{
    if(!OriginalGraphMinima()) return 0;
    auto city=std::make_unique<CityModel>();SessionFixture(*city);
    Word(*city,4,9619); // Next genuine pass is water20.
    StatisticsScratch::Storage seed{};seed[0]=1234;
    SimulationInputs inputs({77,123,99},seed);
    SimulationSession a,b;std::string error;
    CHECK(a.Load(*city,inputs,error) && b.Load(*city,inputs,error));
    const auto flags=b.City().xbit;const auto random=b.RandomStreams();
    a.SetSpeed(Speed::Swallow);a.Heartbeat();
    CHECK(a.TryAdvance().status==AdvanceStatus::Advanced && a.Calendar().phase==20);
    CHECK(b.Calendar().steps==9619 && b.City().xbit==flags && b.RandomStreams().crt==random.crt);
    b.SetSpeed(Speed::Swallow);b.Heartbeat();CHECK(b.TryAdvance().status==AdvanceStatus::Advanced);
    CHECK(a.City().xbit==b.City().xbit && a.RandomStreams().crt==b.RandomStreams().crt);
    auto broken=std::make_unique<CityModel>(*city);broken->xtrf.reset();
    CHECK(!a.Load(*broken,inputs,error) && error.find("XTRF")!=std::string::npos);
    CHECK(a.Calendar().steps==9620);
    // Undefined solar initialization follows a wind draw but must preserve the session.
    *broken=*city;broken->xbld[64*128+50]=0xc8;broken->xbld[64*128+51]=0xcc;
    Word(*broken,26,100);
    const auto* snapshot=&a.City();
    AvailabilityRefreshEffects rejectedEffects{77,true};
    CHECK(!a.Load(*broken,inputs,rejectedEffects,error) && !error.empty());CHECK(&a.City()==snapshot);
    CHECK(rejectedEffects.menuRefreshCount==77&&rejectedEffects.markToolbarItem5);
    CHECK(a.Calendar().steps==9620 && a.RandomStreams().crt==b.RandomStreams().crt);
    // Explicit seeds/scratch are copied and owned independently.
    seed[0]=0;CHECK(*a.Scratch().Read(ScratchView::Full128,0,0)!=0);
    CHECK(inputs.scratch[0]==1234);
    // RNG consumed by one session cannot advance the other's stream.
    Word(*city,4,9600);city->xbld[64*128+50]=0xc8;city->xbld[64*128+51]=0xcc;
    CHECK(a.Load(*city,inputs,error) && b.Load(*city,inputs,error));
    const auto beforeDraw=b.RandomStreams().crt;
    CHECK(beforeDraw!=inputs.random.crt);
    a.SetSpeed(Speed::Swallow);a.Heartbeat();
    CHECK(a.TryAdvance().status==AdvanceStatus::Advanced);
    CHECK(a.RandomStreams().crt!=beforeDraw && b.RandomStreams().crt==beforeDraw);
    b.SetSpeed(Speed::Swallow);b.Heartbeat();CHECK(b.TryAdvance().status==AdvanceStatus::Advanced);
    CHECK(a.RandomStreams().crt==b.RandomStreams().crt && a.City().xbit==b.City().xbit);
    Word(*city,4,9610);CHECK(a.Load(*city,inputs,error));
    CHECK(a.Calendar().phase==10);a.Heartbeat();
    CHECK(a.TryAdvance().phase==11 && a.Calendar().steps==9610);
    Word(*city,4,INT_MAX);CHECK(a.Load(*city,inputs,error));
    a.Heartbeat();CHECK(a.TryAdvance().status==AdvanceStatus::ClockLimit);
    CHECK(a.Calendar().steps==INT_MAX);
    return 0;
}

int DemoLoad()
{
#ifdef SC2K_DEMO_DIR
    auto loaded=std::make_unique<sc2k::data::CityFileResult>(
        sc2k::data::CityFile::Load(std::filesystem::path(SC2K_DEMO_DIR)/"DEMOCITY.SC2"));
    CHECK(*loaded);
    SimulationInputs inputs({0x12345678,1,0xabcd},StatisticsScratch::Storage{});
    SimulationSession session;std::string error;
    CHECK(session.Load(loaded->city,inputs,error));
    CHECK(session.Calendar().steps==9610 && session.Calendar().phase==10);
    CHECK(session.Calendar().year==1982 && session.State().graphMaxima && session.State().availability.initialized);
    CHECK(session.State().utilities && session.State().utilities->powerCapacity>0);
    CHECK(session.State().treasury==967006);
#endif
    return 0;
}

int TrafficPhase()
{
    if(!OriginalGraphMinima()) return 0;
    auto city=std::make_unique<CityModel>();SessionFixture(*city);Word(*city,4,9618);city->xtrf->fill(255);
    SimulationInputs inputs({7,1,9},StatisticsScratch::Storage{});
    SimulationSession session;std::string error;CHECK(session.Load(*city,inputs,error));
    const auto flags=session.City().xbit;const auto streams=session.RandomStreams();
    session.SetSpeed(Speed::Swallow);session.Heartbeat();const auto traffic=session.TryAdvance();
    CHECK(traffic.status==AdvanceStatus::Advanced && traffic.phase==19 && traffic.cityChanged);
    CHECK(session.Calendar().steps==9619 && session.State().statistics.traffic==786432);
    for(auto value:*session.City().xtrf) CHECK(value==192);
    CHECK(session.City().xbit==flags && session.RandomStreams().crt==streams.crt);
    CHECK(session.RandomStreams().game==streams.game && session.RandomStreams().feedback==streams.feedback);
    CHECK(session.TryAdvance().status==AdvanceStatus::Advanced && session.Calendar().phase==20);
    const auto failed=session.TryAdvance();
    CHECK(failed.status==AdvanceStatus::Failed && failed.phase==21 && session.Calendar().steps==9620);
    CHECK(failed.error.find("environment")!=std::string::npos);
    CHECK(!session.State().census.period); // Missing runtime environment cannot advance phase21.
    return 0;
}
int Phase21Session()
{
    if(!OriginalNoticePriorities()||!OriginalNoticeDecayRates())return 0;
    auto city=std::make_unique<CityModel>();SessionFixture(*city);Word(*city,4,20);Word(*city,1019,3);Word(*city,22,1);Word(*city,8,6);
    city->xbld.fill(6);city->xbit.fill(0);city->xzon.fill(0);
    for(unsigned i=0;i<17;++i)Word(*city,462+i,2100);Word(*city,474,1950);
    SimulationInputs inputs({7,11,9},StatisticsScratch::Storage{});std::string error;
    const SimulationEnvironment environment{0,AdvisoryInputs{NoticeInsertionInputs{OriginalNoticePriorities(),0,0},OriginalNoticeDecayRates()}};
    SimulationSession session;CHECK(session.Load(*city,inputs,error));const auto* original=&session.City();const auto flags=session.City().xbit;
    const auto traffic=session.City().xtrf;const auto before=session.RandomStreams();session.Heartbeat();session.Heartbeat();
    const auto result=session.TryAdvance(environment);
    CHECK(result.status==AdvanceStatus::Advanced);CHECK(result.phase==21&&result.step==21);CHECK(session.Calendar().steps==21);
    CHECK(result.cityChanged&&!result.calendarChanged);CHECK(&session.City()!=original);CHECK(session.City().xbit==flags&&session.City().xtrf==traffic);
    CHECK(session.City().xbld!=city->xbld);CHECK(session.State().census.period);CHECK(session.RandomStreams().crt!=before.crt);CHECK(session.RandomStreams().feedback!=before.feedback);CHECK(session.RandomStreams().game==before.game);
    // Presentation effects must come only from the committed candidate.
    CHECK(result.unlockEffects.index==12);CHECK(result.unlockEffects.presentation.menuRefreshCount==2&&result.unlockEffects.presentation.markToolbarItem5);
    CHECK(session.State().availability.years[12]==0&&(session.State().availability.masks[5]&0x10)!=0);
    const auto idle=session.TryAdvance(environment);CHECK(idle.status==AdvanceStatus::NotDue&&!idle.unlockEffects.index);
    CHECK(idle.unlockEffects.presentation.menuRefreshCount==0&&!idle.unlockEffects.presentation.markToolbarItem5);
    const SimulationEnvironment playing{1,environment.notices};SimulationSession busy;CHECK(busy.Load(*city,inputs,error));busy.Heartbeat();busy.Heartbeat();
    CHECK(busy.TryAdvance(playing).status==AdvanceStatus::Advanced);CHECK(busy.RandomStreams().crt!=session.RandomStreams().crt);
    // Live speed, rather than the remembered MISC1019 value, controls the
    // opening callback. This seed distinguishes its two speed divisors.
    SimulationInputs speedInputs({7,3,9},StatisticsScratch::Storage{});SimulationSession slow,fast;
    CHECK(slow.Load(*city,speedInputs,error)&&fast.Load(*city,speedInputs,error));fast.SetSpeed(Speed::Swallow);
    slow.Heartbeat();slow.Heartbeat();fast.Heartbeat();CHECK(slow.TryAdvance(environment).status==AdvanceStatus::Advanced&&fast.TryAdvance(environment).status==AdvanceStatus::Advanced);
    CHECK(slow.City().xbld!=fast.City().xbld);CHECK(fast.State().controls.rememberedSpeed==3&&fast.CurrentSpeed()==Speed::Swallow);
    // A history failure after earlier city/RNG changes preserves the committed
    // snapshot and time, and returns no candidate presentation effects.
    Word(*city,749,0xffffffff);CHECK(session.Load(*city,inputs,error));original=&session.City();const auto random=session.RandomStreams();
    const auto buildings=session.City().xbld;session.Heartbeat();session.Heartbeat();const auto failed=session.TryAdvance(environment);
    CHECK(failed.status==AdvanceStatus::Failed&&failed.phase==21&&failed.error.find("History")!=std::string::npos);
    CHECK(session.Calendar().steps==20&&&session.City()==original);CHECK(session.City().xbld==buildings);CHECK(session.RandomStreams().crt==random.crt&&session.RandomStreams().feedback==random.feedback);
    CHECK(!failed.cityChanged&&!failed.calendarChanged&&!failed.unlockEffects.index);CHECK(failed.unlockEffects.presentation.menuRefreshCount==0&&!failed.unlockEffects.presentation.markToolbarItem5);
    session.SetSpeed(Speed::Swallow);session.Heartbeat();const auto again=session.TryAdvance(environment);CHECK(again.status==AdvanceStatus::Failed&&!again.unlockEffects.index);CHECK(session.CurrentSpeed()==Speed::Swallow&&session.Calendar().steps==20);
    Word(*city,749,0);Word(*city,474,1986);
    for(unsigned month:{0u,6u}){
        Word(*city,4,35*300+month*25+20);CHECK(session.Load(*city,inputs,error));session.Heartbeat();session.Heartbeat();const auto calendar=session.TryAdvance(environment);
        CHECK(calendar.status==AdvanceStatus::Advanced&&!calendar.unlockEffects.index);CHECK(session.Calendar().year==1985&&session.Calendar().month==month);
        CHECK(session.State().availability.years[12]==1986); // Base + elapsed, once.
        const auto& row=session.State().graphHistory[15];CHECK(row[0]!=0&&row[12]==row[0]);CHECK(row[32]==(month==0?row[0]:0));
    }
    return 0;
}
int Phase22Session()
{
    SimulationSession empty;std::string rejected;CHECK(!empty.PendingChoice()&&!empty.ResolveDecision(0,7,rejected));
#ifdef SC2K_DEMO_DIR
    CHECK(OriginalMilestoneThresholds()&&OriginalNoticePriorities());
    auto city=std::make_unique<CityModel>();SessionFixture(*city);Word(*city,4,21);Word(*city,8,3);Word(*city,1035,(*OriginalMilestoneThresholds())[3]+1);
    city->xbld.fill(6);city->xbit.fill(0);city->xzon.fill(0);city->xter.fill(0);city->altm.fill(10);city->xund.emplace();city->xund->fill(0);
    SimulationInputs inputs({7,11,9},StatisticsScratch::Storage{});inputs.phase22.emplace();inputs.phase22->terminal.cityActive=1;
    const SimulationEnvironment environment{0,AdvisoryInputs{NoticeInsertionInputs{OriginalNoticePriorities(),0,0},OriginalNoticeDecayRates()}};
    SimulationSession session;std::string error;CHECK(session.Load(*city,inputs,error));const auto* committed=&session.City();
    auto expectedCity=std::make_unique<CityModel>(session.City());auto expectedState=std::make_unique<SimulationState>(session.State());Random expectedRandom(session.RandomStreams());
    auto expectedRuntime=*inputs.phase22;Phase22Effects expectedEffects;CHECK(UpdatePhase22(*expectedCity,*expectedState,expectedRandom,6,environment.notices.insertion,expectedRuntime.scenario,expectedRuntime.terminal,expectedEffects,error));
    const auto before=session.RandomStreams();session.Heartbeat();const auto waiting=session.TryAdvance(environment);
    CHECK(waiting.status==AdvanceStatus::NeedsDecision&&!waiting.completed&&waiting.step==22&&waiting.decision);const auto id=waiting.decision->id;
    CHECK(!session.CaptureCity(error) && !error.empty());
    CHECK(session.PendingChoice() && session.PendingChoice()->id==id);
    CHECK(session.PendingChoice()&&session.PendingChoice()->id==id);CHECK(session.Calendar().steps==21&&&session.City()==committed&&session.State().controls.milestoneIndex==3);
    CHECK(waiting.phase22Effects.milestone.count==0&&waiting.phase22Effects.terminal.count==0&&!waiting.cityChanged);
    CHECK(session.RandomStreams().game==before.game&&session.RandomStreams().crt==before.crt);
    for(unsigned n=0;n<11;++n){session.Heartbeat();CHECK(session.TryAdvance().status==AdvanceStatus::NeedsDecision);}
    session.SetSpeed(Speed::Turtle);session.Heartbeat();session.SetSpeed(Speed::Pause);
    CHECK(!session.ResolveDecision(id+1,6,error));CHECK(session.ResolveDecision(id,0,error));CHECK(!session.ResolveDecision(id,7,error));
    CHECK(session.TryAdvance(environment).status==AdvanceStatus::Paused&&session.Calendar().steps==21&&session.PendingChoice());
    session.SetSpeed(Speed::Llama);const auto done=session.TryAdvance();
    CHECK(done.status==AdvanceStatus::Advanced&&done.completed&&done.step==22&&done.cityChanged&&!done.decision&&!session.PendingChoice());
    CHECK(done.phase22Effects.milestone.count==expectedEffects.milestone.count&&done.phase22Effects.terminal.count==0);
    CHECK(session.CurrentSpeed()==Speed::Llama&&session.Calendar().steps==22&&session.State().controls.milestoneIndex==4);
    CHECK(session.City().xzon==expectedCity->xzon&&session.State().buildingTileCounts==expectedState->buildingTileCounts);
    for(unsigned i=0;i<9;++i){CHECK(session.State().messages.notices[i].words==expectedState->messages.notices[i].words);CHECK(session.State().messages.notices[i].bytes==expectedState->messages.notices[i].bytes);}
    for(unsigned i=0;i<expectedEffects.milestone.count;++i){const auto& a=done.phase22Effects.milestone.events[i];const auto& b=expectedEffects.milestone.events[i];CHECK(a.kind==b.kind&&a.first==b.first&&a.second==b.second&&a.mask5==b.mask5&&a.milestone==b.milestone);}
    CHECK(session.RandomStreams().game==expectedRandom.State().game&&session.RandomStreams().crt==before.crt&&session.RandomStreams().feedback==before.feedback);
    CHECK(!session.ResolveDecision(id,6,error));const auto next=session.TryAdvance(environment);
    CHECK(next.status==AdvanceStatus::Failed&&next.step==23&&session.Calendar().steps==22&&!next.completed&&next.phase22Effects.milestone.count==0);
    // An unsuccessful reload preserves the pending candidate and its identity.
    CHECK(session.Load(*city,inputs,error));session.Heartbeat();const auto second=session.TryAdvance(environment);CHECK(second.decision&&second.decision->id!=id);
    Word(*city,6,51);CHECK(!session.Load(*city,inputs,error));CHECK(session.PendingChoice()->id==second.decision->id);Word(*city,6,0);
    CHECK(session.ResolveDecision(second.decision->id,7,error));const auto decline=session.TryAdvance();CHECK(decline.completed&&!decline.cityChanged&&session.State().availability.specialAreaState==1);
    CHECK(session.TryAdvance().status==AdvanceStatus::NotDue); // Resolution did not consume or invent a heartbeat.
    // Failure after the staged notice/index must publish nothing or repeat.
    city->xund.reset();CHECK(session.Load(*city,inputs,error));committed=&session.City();const auto entry=session.RandomStreams();session.Heartbeat();const auto broken=session.TryAdvance(environment);
    CHECK(broken.decision);CHECK(session.ResolveDecision(broken.decision->id,6,error));session.SetSpeed(Speed::Swallow);session.Heartbeat();const auto failed=session.TryAdvance();
    CHECK(failed.status==AdvanceStatus::Failed&&!failed.completed&&session.Calendar().steps==21&&&session.City()==committed);
    CHECK(session.State().controls.milestoneIndex==3&&session.RandomStreams().game==entry.game&&session.RandomStreams().crt==entry.crt&&session.RandomStreams().feedback==entry.feedback&&session.CurrentSpeed()==Speed::Swallow);
    CHECK(failed.phase22Effects.milestone.count==0&&failed.phase22Effects.terminal.count==0&&!session.PendingChoice());CHECK(session.TryAdvance().status==AdvanceStatus::Failed);
    // Successful reload cancels the old choice; a new choice cannot accept its ID.
    CHECK(session.Load(*city,inputs,error));session.Heartbeat();const auto canceled=session.TryAdvance(environment);CHECK(canceled.decision);
    CHECK(session.Load(*city,inputs,error));CHECK(!session.ResolveDecision(canceled.decision->id,7,error));session.Heartbeat();const auto replacement=session.TryAdvance(environment);
    CHECK(replacement.decision&&replacement.decision->id!=canceled.decision->id);session.Reset();CHECK(!session.PendingChoice()&&!session.ResolveDecision(replacement.decision->id,7,error));
    // The resumed branch must finish the tail and commit its ending after reservation.
    city->xund.emplace();city->xund->fill(0);Word(*city,5,static_cast<unsigned>(-100001));
    inputs.phase22->terminal={2,1,3,4,5};inputs.phase22->scenario.countdown=1;inputs.phase22->scenario.goals.minimumPopulation=0xffffffff;
    CHECK(session.Load(*city,inputs,error));session.Heartbeat();const auto endingOffer=session.TryAdvance(environment);CHECK(endingOffer.decision&&session.Calendar().steps==21);
    CHECK(session.ResolveDecision(endingOffer.decision->id,0,error));const auto resumedEnding=session.TryAdvance();
    CHECK(resumedEnding.status==AdvanceStatus::Stopped&&resumedEnding.completed&&resumedEnding.cityChanged&&resumedEnding.stopCode==2&&session.Calendar().steps==22);
    CHECK(resumedEnding.phase22Effects.milestone.count>2&&resumedEnding.phase22Effects.terminal.count==2&&!session.PendingChoice());
    const auto& first=resumedEnding.phase22Effects.terminal.invocations[0];const auto& secondEnding=resumedEnding.phase22Effects.terminal.invocations[1];
    CHECK(first.code==0&&secondEnding.code==2&&first.effects.count==3&&secondEnding.effects.count==3);
    CHECK(first.effects.events[0].visible.scenarioActive==2&&secondEnding.effects.events[0].visible.scenarioActive==0&&secondEnding.effects.events[0].visible.cityActive==0);
    CHECK(session.State().controls.milestoneIndex==4&&session.Phase22State()->scenario.countdown==0);
    const auto endedAgain=session.TryAdvance();CHECK(endedAgain.status==AdvanceStatus::Stopped&&!endedAgain.completed&&endedAgain.stopCode==2&&endedAgain.phase22Effects.milestone.count==0&&endedAgain.phase22Effects.terminal.count==0);
    // A valid ending tick commits both callbacks, then later attempts return no effects.
    Word(*city,8,0);Word(*city,1035,0);Word(*city,5,static_cast<unsigned>(-100001));
    inputs.phase22->terminal={2,1,3,4,5};inputs.phase22->scenario.countdown=1;inputs.phase22->scenario.goals.minimumPopulation=1;
    CHECK(session.Load(*city,inputs,error));session.Heartbeat();const auto terminal=session.TryAdvance(environment);
    CHECK(terminal.status==AdvanceStatus::Stopped&&terminal.completed&&terminal.step==22&&session.Calendar().steps==22);
    CHECK(terminal.phase22Effects.terminal.count==2&&terminal.phase22Effects.terminal.invocations[0].code==0&&terminal.phase22Effects.terminal.invocations[1].code==2);
    CHECK(session.Phase22State()->terminal.scenarioActive==0&&session.Phase22State()->terminal.cityActive==0);
    session.Heartbeat();const auto stopped=session.TryAdvance();CHECK(stopped.status==AdvanceStatus::Stopped&&!stopped.completed&&stopped.phase22Effects.terminal.count==0&&session.Calendar().steps==22);
    inputs.phase22->scenario.goals={};inputs.phase22->scenario.goals.minimumBalance=(-2147483647-1);
    CHECK(session.Load(*city,inputs,error));session.Heartbeat();const auto winAndBankrupt=session.TryAdvance(environment);
    CHECK(winAndBankrupt.status==AdvanceStatus::Stopped&&winAndBankrupt.completed&&winAndBankrupt.phase22Effects.terminal.count==2);
    CHECK(winAndBankrupt.phase22Effects.terminal.invocations[0].code==1&&winAndBankrupt.phase22Effects.terminal.invocations[1].code==2);
    // Scenario success alone does not stop the session.
    Word(*city,5,0);inputs.phase22->scenario.goals={};CHECK(session.Load(*city,inputs,error));session.Heartbeat();const auto won=session.TryAdvance(environment);
    CHECK(won.status==AdvanceStatus::Advanced&&won.completed&&won.phase22Effects.terminal.count==1&&won.phase22Effects.terminal.invocations[0].code==1);
    CHECK(session.Phase22State()->terminal.cityActive==1&&session.TryAdvance().status==AdvanceStatus::NotDue);
    CHECK(session.Load(*city,inputs,error));session.Heartbeat();const auto noEnvironment=session.TryAdvance();CHECK(noEnvironment.status==AdvanceStatus::Failed&&noEnvironment.error.find("environment")!=std::string::npos&&session.Calendar().steps==21);
    inputs.phase22.reset();CHECK(session.Load(*city,inputs,error));session.Heartbeat();const auto missing=session.TryAdvance(environment);
    CHECK(missing.status==AdvanceStatus::Failed&&missing.error.find("runtime")!=std::string::npos&&session.Calendar().steps==21);
#endif
    return 0;
}

int Phase24Session()
{
    if(!OriginalGraphMinima())return 0;
    auto city=std::make_unique<CityModel>();SessionFixture(*city);Word(*city,4,23);Word(*city,27,11);Word(*city,7,1);
    SimulationInputs inputs({7,1,9},StatisticsScratch::Storage{});
    inputs.phase24=EventSelectionRuntime{123,-456};
    SimulationEnvironment environment{0,AdvisoryInputs{NoticeInsertionInputs{OriginalNoticePriorities(),0,0},OriginalNoticeDecayRates()}};
    SimulationSession session;std::string error;CHECK(session.Load(*city,inputs,error));
    CHECK(session.Phase24State()&&session.Phase24State()->x==123);
    CHECK(session.TryAdvance(environment).status==AdvanceStatus::NotDue);
    session.Heartbeat();const auto before=session.RandomStreams();const auto advanced=session.TryAdvance(environment);
    CHECK(advanced.status==AdvanceStatus::Advanced&&advanced.completed&&advanced.phase==24&&advanced.step==24);
    CHECK(advanced.phase24Effects.events.size()==5&&advanced.phase24Effects.advice.code==-2);
    CHECK(advanced.phase24Effects.status.weather==11&&session.Calendar().steps==24);
    CHECK(session.RandomStreams().game==before.game&&session.RandomStreams().feedback==before.feedback);
    // No event eligibility yet: elapsedSteps/25 is below the original divisor.
    CHECK(advanced.phase24Effects.selection.crtDraws==0&&session.Phase24State()->x==123);
    session.Heartbeat();const auto unavailable=session.TryAdvance(environment);
    CHECK(unavailable.phase==0&&unavailable.status==AdvanceStatus::Failed&&unavailable.phase24Effects.events.empty());
    CHECK(session.Calendar().steps==24);
    // Missing explicit location owner fails the attempt and preserves the clock.
    inputs.phase24.reset();CHECK(session.Load(*city,inputs,error));session.Heartbeat();
    const auto missing=session.TryAdvance(environment);
    CHECK(missing.status==AdvanceStatus::Failed&&missing.phase==24&&missing.phase24Effects.events.empty());
    CHECK(session.Calendar().steps==23&&!session.Phase24State());
    inputs.phase24=EventSelectionRuntime{123,-456};CHECK(session.Load(*city,inputs,error));session.Heartbeat();
    CHECK(session.TryAdvance().status==AdvanceStatus::Failed&&session.Calendar().steps==23);
    CHECK(session.Phase24State()->x==123);
    Word(*city,7,65535);CHECK(session.Load(*city,inputs,error));session.Heartbeat();
    const auto streams=session.RandomStreams();const auto* snapshot=&session.City();
    const auto late=session.TryAdvance(environment);
    CHECK(late.status==AdvanceStatus::Failed&&!late.completed&&!late.calendarChanged&&!late.cityChanged);
    CHECK(late.phase24Effects.events.empty()&&!late.phase24Effects.advice.statusResource);
    CHECK(session.Calendar().steps==23&&&session.City()==snapshot&&session.Phase24State()->x==123);
    CHECK(session.RandomStreams().crt==streams.crt&&session.RandomStreams().feedback==streams.feedback);
    CHECK(session.TryAdvance(environment).status==AdvanceStatus::Failed); // Failure latches until reload.
    return 0;
}

int Phase23Session()
{
    if(!OriginalGraphMinima())return 0;
    auto city=std::make_unique<CityModel>();SessionFixture(*city);Word(*city,4,22);
    city->xtxt.emplace();(*city->xtxt)[129]=0xfb;(*city->xtxt)[258]=0xc9;(*city->xthg)[0]=1;
    SimulationInputs inputs({7,11,9},StatisticsScratch::Storage{});
    inputs.phase23.emplace();inputs.phase23->runtime={0xa5a5a5a5,{9,10,11,12}};
    inputs.phase0.emplace();inputs.phase0->annual={123,"USA"};
    inputs.phase0->redraw.dirty={9,10,11,12};inputs.phase0->redraw.shadowMode=0xa5a5a5a5;
    inputs.phase0->redraw.diagonalBounds={1,2,3,4};inputs.phase0->redraw.redrawWord=0xbeef;
    inputs.phase23->metrics.assign(1500,MarkerSpriteMetrics{8,8});
    SimulationEnvironment environment{0,AdvisoryInputs{NoticeInsertionInputs{OriginalNoticePriorities(),0,0},OriginalNoticeDecayRates()}};
    environment.phase23.emplace();
    environment.phase23->activeView.view={1,0,0};
    environment.phase23->views={{true,true,false,0,0,{-1,-1000,1,1000}},{true,true,false,0,2,{-1,-1000,1,1000}}};
    SimulationSession session;std::string error;CHECK(session.Load(*city,inputs,error));
    // The session owns graphics metadata; later caller edits cannot alter a tick.
    inputs.phase23->metrics[1269].present=false;
    CHECK(session.TryAdvance(environment).status==AdvanceStatus::NotDue);
    session.Heartbeat();session.SetSpeed(Speed::Pause);const auto paused=session.TryAdvance(environment);
    CHECK(paused.status==AdvanceStatus::Paused&&!paused.completed&&paused.phase23Effects.events.empty());
    session.SetSpeed(Speed::Cheetah);const auto before=session.RandomStreams();const auto advanced=session.TryAdvance(environment);
    CHECK(advanced.status==AdvanceStatus::Advanced&&advanced.completed&&advanced.phase==23&&advanced.step==23&&advanced.cityChanged);
    CHECK(advanced.phase23Effects.views.size()==2&&advanced.phase23Effects.events.size()==9);
    CHECK(advanced.phase23Effects.views[0].overlay.requests[0].sprite==996&&(*session.City().xtxt)[258]==0);
    CHECK(session.Phase23State()&&session.Phase23State()->shadowMode==0xa5a5a5a5);
    CHECK(session.Phase23State()->dirty.left==4&&session.Phase23State()->dirty.top==0&&session.Phase23State()->dirty.right==12&&session.Phase23State()->dirty.bottom==12);
    CHECK(session.Phase0State()&&session.Phase0State()->redraw.dirty.top==0&&session.Phase0State()->redraw.dirty.left==4);
    CHECK(session.Phase0State()->redraw.shadowMode==session.Phase23State()->shadowMode);
    CHECK(session.Phase0State()->annual.locale=="USA"&&session.Phase0State()->redraw.redrawWord==0xbeef);
    CHECK(session.Phase0State()->redraw.diagonalBounds[3]==4);
    // Conflicting caller seeds cannot choose two versions of the same native
    // globals. Failed reload preserves the actual post-render canonical owner.
    const auto* prior=&session.City();inputs.phase0->redraw.shadowMode^=1;
    CHECK(!session.Load(*city,inputs,error)&& &session.City()==prior);
    CHECK(session.Phase0State()->redraw.dirty.left==4&&session.Phase0State()->redraw.shadowMode==0xa5a5a5a5);
    inputs.phase0->redraw.shadowMode^=1;
    ++inputs.phase0->redraw.dirty.top;
    CHECK(!session.Load(*city,inputs,error)&& &session.City()==prior);
    CHECK(session.Phase23State()->dirty.top==0&&session.Phase0State()->redraw.dirty.top==0);
    --inputs.phase0->redraw.dirty.top;
    CHECK(session.RandomStreams().crt!=before.crt&&session.RandomStreams().game==before.game&&session.RandomStreams().feedback==before.feedback);
    const auto idle=session.TryAdvance(environment);CHECK(idle.status==AdvanceStatus::NotDue&&idle.phase23Effects.events.empty());
    // A later-view failure rolls back the clock, runtime, maps and every intent.
    CHECK(session.Load(*city,inputs,error));const auto* committed=&session.City();const auto streams=session.RandomStreams();
    session.Heartbeat();const auto failed=session.TryAdvance(environment);
    CHECK(failed.status==AdvanceStatus::Failed&&!failed.completed&&failed.phase23Effects.events.empty()&&session.Calendar().steps==22);
    CHECK(&session.City()==committed&&(*session.City().xtxt)[258]==0xc9&&session.RandomStreams().crt==streams.crt);
    CHECK(session.Phase23State()->dirty.left==9&&session.Phase23State()->dirty.top==10&&session.Phase23State()->dirty.right==11&&session.Phase23State()->dirty.bottom==12);
    CHECK(session.Phase0State()->redraw.dirty.left==9&&session.Phase0State()->redraw.dirty.top==10);
    CHECK(session.TryAdvance(environment).status==AdvanceStatus::Failed);
    // No implicit headless/empty-view policy when runtime or live input is absent.
    inputs.phase23.reset();CHECK(session.Load(*city,inputs,error));session.Heartbeat();
    CHECK(session.TryAdvance(environment).status==AdvanceStatus::Failed&&session.Calendar().steps==22);
    inputs.phase0.reset();inputs.phase23.emplace();CHECK(session.Load(*city,inputs,error));session.Heartbeat();
    CHECK(session.TryAdvance().status==AdvanceStatus::Failed&&session.Calendar().steps==22);
    const auto registered=*environment.phase23;
    CHECK(session.Load(*city,inputs,error));session.Heartbeat();environment.phase23.reset();
    CHECK(session.TryAdvance(environment).status==AdvanceStatus::Failed&&session.Calendar().steps==22);
    // Legacy phase23-only callers still initialize and update the canonical
    // owner without requiring a phase0 seed.
    environment.phase23=registered;inputs.phase23->runtime={0xa5a5a5a5,{9,10,11,12}};
    inputs.phase23->metrics.assign(1500,MarkerSpriteMetrics{8,8});
    CHECK(session.Load(*city,inputs,error)&&!session.Phase0State());
    CHECK(session.Phase23State()->shadowMode==0xa5a5a5a5&&session.Phase23State()->dirty.left==9&&session.Phase23State()->dirty.top==10);
    CHECK(session.Phase23State()->dirty.right==11&&session.Phase23State()->dirty.bottom==12);
    session.Heartbeat();
    CHECK(session.TryAdvance(environment).status==AdvanceStatus::Advanced);
    CHECK(session.Phase23State()->dirty.left==4&&session.Phase23State()->dirty.top==0);
    return 0;
}

int NeighbourNamesOnLoad()
{
    const auto resources=OriginalNeighbourNameResources();if(!resources)return 0;
    auto city=std::make_unique<CityModel>();SessionFixture(*city);
    SimulationInputs inputs({7,11,9},StatisticsScratch::Storage{});
    SimulationSession session;std::string error;
    CHECK(session.Load(*city,inputs,error));
    for(const auto& name:session.NeighbourNames()){
        CHECK(name[0]=='O'&&name[5]==0);
        for(unsigned b=6;b<32;++b)CHECK(name[b]==0);
    }
    std::array<std::uint16_t,4> longKinds{};std::array<std::string,4> longTexts{};
    unsigned found=0,overflowKind=0;
    for(const auto& entry:*resources){
        const auto kind=static_cast<std::uint16_t>(entry.first-0x223);
        if(found<4&&kind&&entry.second.size()>6&&entry.second.size()<32){
            longKinds[found]=kind;longTexts[found]=entry.second;++found;
        }
        if(kind&&entry.second.size()>=32)overflowKind=kind;
    }
    CHECK(found==4&&overflowKind);
    for(unsigned i=0;i<4;++i)Word(*city,438+i*4,longKinds[i]);
    CHECK(session.Load(*city,inputs,error));const auto longNames=session.NeighbourNames();
    for(unsigned i=0;i<4;++i){
        for(unsigned b=0;b<longTexts[i].size();++b)CHECK(longNames[i][b]==static_cast<unsigned char>(longTexts[i][b]));
        CHECK(longNames[i][longTexts[i].size()]==0);
    }
    const auto* snapshot=&session.City();const auto streams=session.RandomStreams();
    const auto steps=session.Calendar().steps;
    session.SetSpeed(Speed::Pause);session.Heartbeat();
    for(unsigned i=0;i<4;++i)Word(*city,438+i*4,0);
    Word(*city,450,overflowKind);AvailabilityRefreshEffects effects{77,true};
    CHECK(!session.Load(*city,inputs,effects,error)&&!error.empty());
    CHECK(session.NeighbourNames()==longNames && &session.City()==snapshot);
    CHECK(effects.menuRefreshCount==77&&effects.markToolbarItem5);
    CHECK(session.RandomStreams().crt==streams.crt&&session.RandomStreams().feedback==streams.feedback&&session.RandomStreams().game==streams.game);
    CHECK(session.Calendar().steps==steps);
    CHECK(session.TryAdvance().status==AdvanceStatus::Paused);
    Word(*city,450,0);CHECK(session.Load(*city,inputs,error));
    for(unsigned i=0;i<4;++i){
        CHECK(session.NeighbourNames()[i][0]=='O'&&session.NeighbourNames()[i][5]==0);
        for(unsigned b=6;b<32;++b)CHECK(session.NeighbourNames()[i][b]==longNames[i][b]);
    }
    for(unsigned i=0;i<4;++i)Word(*city,438+i*4,longKinds[i]);
    CHECK(session.Load(*city,inputs,error));session.Reset();CHECK(!session.Ready());
    for(unsigned i=0;i<4;++i)Word(*city,438+i*4,0);
    CHECK(session.Load(*city,inputs,error));
    for(unsigned i=0;i<4;++i)for(unsigned b=6;b<32;++b)CHECK(session.NeighbourNames()[i][b]==longNames[i][b]);
    return 0;
}

int FullAvailabilityOnLoad()
{
    SimulationInputs inputs({7,11,9},StatisticsScratch::Storage{});SimulationSession session;std::string error;
    if(!OriginalGraphMinima()){
        auto city=std::make_unique<CityModel>();SessionFixture(*city);AvailabilityRefreshEffects effects{77,true};
        CHECK(!session.Load(*city,inputs,effects,error));CHECK(!session.Ready()&&effects.menuRefreshCount==77&&effects.markToolbarItem5);return 0;
    }
#ifdef SC2K_DEMO_DIR
    const unsigned expected[]={
        0x575AA8DCu,0xF1F4A72Fu,0x1F01890Cu,0x2BC4333Au,0x4327FAF0u,0xF1F75EC2u,0x0AE9E262u,0xF2F76055u,
        0xF5CFECE7u,0x171DD239u,0x575AA8DCu,0xF1F4A72Fu,0x1F01890Cu,0x2BC4333Au,0x4327FAF0u,0x575AA8DCu,
        0xF1F4A72Fu,0x1F01890Cu,0x2BC4333Au,0x4327FAF0u,0xF1F75EC2u,0x0AE9E262u,0xF2F76055u,0xF5CFECE7u,
        0x171DD239u,0x575AA8DCu,0xF1F4A72Fu,0x1F01890Cu,0x2BC4333Au,0x4327FAF0u,0xC8153253u,0x07AEDE06u,
        0x06A3A129u };
    const unsigned milestones[]={5,6,0xffff,0x8000,0x7fff,0},masks[]={0,1,16,0x8000,0xffff};
    for(unsigned c=0;c<33;++c){
        auto city=std::make_unique<CityModel>();SessionFixture(*city);
        if(c==32){auto loaded=std::make_unique<sc2k::data::CityFileResult>(sc2k::data::CityFile::Load(std::filesystem::path(SC2K_DEMO_DIR)/"DEMOCITY.SC2"));CHECK(loaded->ok);*city=std::move(loaded->city);}
        else {for(unsigned i=0;i<17;++i)Word(*city,462+i,c==31?0:2100);if(c!=30)Word(*city,474,0);
            Word(*city,8,c<30?milestones[c/5]:6);Word(*city,30,c<30?masks[c%5]:0);if(c==31){Word(*city,1000,0x20000);Word(*city,915,3);}}
        const auto misc=city->misc;AvailabilityRefreshEffects effects{77,true};CHECK(session.Load(*city,inputs,effects,error));CHECK(error.empty()&&city->misc==misc);
        unsigned h=2166136261u;const auto add=[&](unsigned v,unsigned n){while(n--){h=(h^(v&255))*16777619u;v>>=8;}};
        const auto& a=session.State().availability;for(auto v:a.years)add(v,2);for(auto v:a.masks)add(v,4);add(a.additionalMask,2);add(a.unlockedGroupCount,2);add(effects.menuRefreshCount,4);add(effects.markToolbarItem5,1);
        if(h!=expected[c]){std::fprintf(stderr,"open case%u: %08X != %08X\n",c,h,expected[c]);return 1;}
        const auto* snapshot=&session.City();const auto steps=session.Calendar().steps;const auto random=session.RandomStreams();session.SetSpeed(Speed::Pause);session.Heartbeat();
        Word(*city,6,51);effects={77,true};CHECK(!session.Load(*city,inputs,effects,error));CHECK(effects.menuRefreshCount==77&&effects.markToolbarItem5);
        CHECK(&session.City()==snapshot&&session.Calendar().steps==steps&&session.CurrentSpeed()==Speed::Pause);CHECK(session.RandomStreams().crt==random.crt&&session.RandomStreams().feedback==random.feedback);
        CHECK(session.TryAdvance().status==AdvanceStatus::Paused);
    }
#endif
    return 0;
}
}

int Phase0Continuation()
{
    if(!OriginalGraphMinima())return 0;
    auto city=std::make_unique<CityModel>();SessionFixture(*city);Word(*city,4,299);Word(*city,911,1);Word(*city,1020,1);
    city->xtxt.emplace();(*city->xmic)[8]=0xe9;
    SimulationInputs inputs({7,11,9},StatisticsScratch::Storage{});inputs.phase0.emplace();inputs.phase0->annual={123,"USA"};
    SimulationEnvironment environment{0,AdvisoryInputs{NoticeInsertionInputs{OriginalNoticePriorities(),1,0},OriginalNoticeDecayRates()}};
    environment.phase0.emplace();environment.phase0->annualView=AnnualMicroView{123,false};
    SimulationSession session;std::string error;CHECK(session.Load(*city,inputs,error));
    const auto oldCity=session.City();const auto streams=session.RandomStreams();session.Heartbeat();
    auto result=session.TryAdvance(environment);
    CHECK(result.status==AdvanceStatus::NeedsCallback&&result.callback&&!result.completed);
    const auto first=result.callback->id;CHECK(session.Calendar().steps==299&&session.City().xmic==oldCity.xmic);
    CHECK(session.ClaimCallback(first,error));CHECK(!session.ClaimCallback(first,error));
    CHECK(session.CommitEdit({EditTool::Trees,0,0}).status==EditStatus::Busy);
    CHECK(session.PendingPhase0Callback()->id==first && session.City().xbld==oldCity.xbld);
    CHECK(session.TryAdvance(environment).callback->id==first&&session.TryAdvance(environment).callback->claimed);
    session.CallbackState(first).utilities->native004B1200=0x12345;
    session.SetSpeed(Speed::Pause);CHECK(session.ResolveCallback(first,error));CHECK(!session.ResolveCallback(first,error));
    result=session.TryAdvance(environment); // In-flight source call finishes despite Pause.
    CHECK(result.status==AdvanceStatus::NeedsCallback&&result.callback->id!=first);
    CHECK(result.callback->kind==Phase0CallbackKind::Finance);
    const auto second=result.callback->id;CHECK(session.ClaimCallback(second,error));
    CHECK(session.ResolveCallback(second,error));result=session.TryAdvance(environment);
    CHECK(result.status==AdvanceStatus::Advanced&&result.completed&&result.step==300&&result.cityChanged);
    CHECK(session.Calendar().steps==300&&session.CurrentSpeed()==Speed::Pause);
    CHECK((*session.City().xmic)[14]==0x23&&(*session.City().xmic)[15]==0x45);
    CHECK(result.phase0Effects.finance.settled&&session.RandomStreams().game==streams.game);
    CHECK(!session.PendingPhase0Callback()&&!session.ResolveCallback(first,error));
    CHECK(session.TryAdvance(environment).status==AdvanceStatus::Paused);
    return 0;
}
int Phase0CallbackEdges()
{
    if(!OriginalGraphMinima())return 0;
    auto city=std::make_unique<CityModel>();SessionFixture(*city);Word(*city,4,74);Word(*city,1025,1);city->xtxt.emplace();
    SimulationInputs inputs({7,11,9},StatisticsScratch::Storage{});inputs.phase0.emplace();inputs.phase0->annual={123,"USA"};
    SimulationEnvironment environment{0,AdvisoryInputs{NoticeInsertionInputs{OriginalNoticePriorities(),1,0},OriginalNoticeDecayRates()}};
    SimulationSession session;std::string error;CHECK(session.Load(*city,inputs,error));session.Heartbeat();
    auto result=session.TryAdvance(environment);auto id=result.callback->id;
    bool denied=false;try{session.CallbackState(id);}catch(const std::logic_error&){denied=true;}CHECK(denied);
    CHECK(session.ClaimCallback(id,error)&&session.ResolveCallback(id,error));result=session.TryAdvance(environment);
    CHECK(result.callback->outer==Phase0Stage::NeedsNewspaperConstruct);id=result.callback->id;
    CHECK(session.ClaimCallback(id,error));session.CallbackState(id).settings.newspaperSelection=0xffff;
    CHECK(session.ResolveCallback(id,error));result=session.TryAdvance(environment);
    CHECK(result.callback->outer==Phase0Stage::NeedsNewspaperShow&&result.callback->newspaperSelection==-1);id=result.callback->id;
    CHECK(session.ClaimCallback(id,error));session.CallbackSteps(id)=225;
    session.Heartbeat();session.SetSpeed(Speed::Pause);
    CHECK(session.TryAdvance(environment).callback->claimed&&session.ResolveCallback(id,error));result=session.TryAdvance(environment);
    CHECK(result.callback->outer==Phase0Stage::NeedsNewspaperDestroy);id=result.callback->id;
    CHECK(session.ClaimCallback(id,error));session.CallbackSteps(id)=300;
    session.CallbackCity(id).xund.emplace();(*session.CallbackCity(id).xund)[1]=7;
    CHECK(session.ResolveCallback(id,error));result=session.TryAdvance(environment);
    CHECK(result.completed&&result.step==300&&result.phase==0&&result.cityChanged&&session.Calendar().steps==300);
    session.SetSpeed(Speed::Cheetah); // The beat supplied during the callback survives publication.
    result=session.TryAdvance(environment);CHECK(result.completed&&result.step==301&&result.phase==1);
    CHECK(session.Load(*city,inputs,error));session.Heartbeat();result=session.TryAdvance(environment);id=result.callback->id;
    CHECK(session.ClaimCallback(id,error));const auto cash=session.State().treasury;const auto crt=session.RandomStreams().crt;
    session.CallbackState(id).treasury=12345;session.CallbackStreams(id).Crt();session.Heartbeat();session.SetSpeed(Speed::Pause);
    auto invalid=std::make_unique<CityModel>(*city);Word(*invalid,6,51);
    CHECK(!session.Load(*invalid,inputs,error)&&session.PendingPhase0Callback()->id==id&&session.PendingPhase0Callback()->claimed);
    CHECK(session.FailCallback(id,"injected handler failure",error));CHECK(!session.ResolveCallback(id,error));
    result=session.TryAdvance(environment);CHECK(result.status==AdvanceStatus::Failed&&!result.completed&&!result.callback);
    CHECK(session.Calendar().steps==74&&session.State().treasury==cash&&session.RandomStreams().crt==crt&&session.CurrentSpeed()==Speed::Pause);
    CHECK(session.Load(*city,inputs,error));session.Heartbeat();result=session.TryAdvance(environment);const auto cancelled=result.callback->id;
    CHECK(cancelled>id&&session.ClaimCallback(cancelled,error));
    CHECK(session.Load(*city,inputs,error)&&!session.PendingPhase0Callback());CHECK(!session.ResolveCallback(cancelled,error));
    denied=false;try{session.CallbackState(cancelled);}catch(const std::logic_error&){denied=true;}CHECK(denied);
    session.Heartbeat();result=session.TryAdvance(environment);CHECK(result.callback->id>cancelled);
    CHECK(session.ClaimCallback(result.callback->id,error));session.Reset();CHECK(!session.ResolveCallback(result.callback->id,error));
    CHECK(session.TryAdvance(environment).status==AdvanceStatus::NotLoaded);
    // Negative edited time is rejected at the final boundary, after all actual
    // numeric work, without publishing the candidate or tentative clock.
    CHECK(session.Load(*city,inputs,error));session.Heartbeat();result=session.TryAdvance(environment);
    for(unsigned n=0;n<4;++n){CHECK(result.status==AdvanceStatus::NeedsCallback);id=result.callback->id;CHECK(session.ClaimCallback(id,error));
        if(result.callback->outer==Phase0Stage::NeedsNewspaperDestroy)session.CallbackSteps(id)=-1;
        CHECK(session.ResolveCallback(id,error));result=session.TryAdvance(environment);}
    CHECK(result.status==AdvanceStatus::Failed&&session.Calendar().steps==74&&!result.completed&&result.phase0Effects.callbacks.empty());
    return 0;
}
int Phase0RemovalProtocol()
{
    if(!OriginalGraphMinima())return 0;
    auto city=std::make_unique<CityModel>();SessionFixture(*city);Word(*city,4,297);Word(*city,911,1);Word(*city,1020,1);Word(*city,1024,1);
    city->xbld.fill(0);city->xbit.fill(0);city->xtxt.emplace();(*city->xtxt)[17*128+29]=52;
    (*city->xmic)[8]=0xc9;(*city->xmic)[9]=50;
    for(int dx=0;dx<4;++dx)for(int dy=0;dy<4;++dy)city->xbld[(17+dx)*128+29-dy]=0xc9;
    SimulationInputs inputs({7,11,9},StatisticsScratch::Storage{});inputs.phase0.emplace();inputs.phase0->annual={123,"USA"};
    inputs.phase23.emplace();inputs.phase23->metrics.assign(1500,MarkerSpriteMetrics{8,8});
    inputs.phase24.emplace();
    SimulationEnvironment env{0,AdvisoryInputs{NoticeInsertionInputs{OriginalNoticePriorities(),1,0},OriginalNoticeDecayRates()}};
    env.phase0.emplace();env.phase0->annualView=AnnualMicroView{999,false};env.phase0->removal.emplace();
    env.phase0->removal->receiverToken=123;env.phase0->removal->environment.tile.view.clip={-10000,-10000,10000,10000};
    env.phase23.emplace();env.phase23->views={{true,true,false,0,0,{-10000,-10000,10000,10000}}};
    SimulationSession session;std::string error;CHECK(session.Load(*city,inputs,error));session.Heartbeat();
    unsigned entry=0,waits=0,tail=0,loops=0,noticeResources=1;
    const auto advance=[&](){SimulationEnvironment fresh{0,AdvisoryInputs{NoticeInsertionInputs{OriginalNoticePriorities(),noticeResources,0},OriginalNoticeDecayRates()}};
        fresh.phase0=env.phase0;fresh.phase23=env.phase23;return session.TryAdvance(fresh);};
    auto result=advance();
    CHECK(result.completed&&result.phase==23&&result.step==298);
    CHECK(session.Phase0State()->redraw.dirty.bottom==session.Phase23State()->dirty.bottom);
    session.Heartbeat();result=advance();CHECK(result.completed&&result.phase==24&&result.step==299);
    session.Heartbeat();result=advance();
    while(result.status==AdvanceStatus::NeedsCallback){
        CHECK(++loops<30);const auto call=*result.callback;CHECK(session.ClaimCallback(call.id,error));
        CHECK(advance().callback->id==call.id&&advance().callback->claimed);
        if(call.kind==Phase0CallbackKind::Finance&&call.finance==MonthlyFinanceStage::NeedsTitle){
            CHECK(!call.receiver);env.phase0->annualView=AnnualMicroView{123,false};
            if(OriginalNoticePriorities())noticeResources=0;
        }
        if(call.kind==Phase0CallbackKind::PlantEntry){++entry;CHECK(call.entry&&call.receiver->receiverToken==123);
            const auto& readOnly=std::as_const(session);CHECK(readOnly.CallbackCity(call.id).xbld[17*128+29]==0xc9);
            (void)readOnly.CallbackRedraw(call.id);bool denied=false;try{session.CallbackState(call.id);}catch(const std::logic_error&){denied=true;}CHECK(denied);
        }else if(call.kind==Phase0CallbackKind::PlantPresent){
            const auto* ordinary=call.removal?std::get_if<OrdinaryRemovalStepEffects>(&*call.removal):nullptr;
            CHECK(ordinary&&ordinary->frame&&call.receiver->receiverToken==123);
            CHECK(ordinary->frame->requests.size()==16&&ordinary->frame->events.back().kind==RemovalExplosionEventKind::Present);
            unsigned invalidations=0;for(const auto& event:ordinary->frame->events)if(event.kind==RemovalExplosionEventKind::InvalidateActive)++invalidations;
            CHECK(invalidations==(waits==0?0u:16u));
        }else if(call.kind==Phase0CallbackKind::PlantWait){
            ++waits;const auto* ordinary=call.removal?std::get_if<OrdinaryRemovalStepEffects>(&*call.removal):nullptr;
            CHECK(ordinary&&!ordinary->frame&&call.receiver->receiverToken==123);
            CHECK(ordinary->events.back().kind==OrdinaryRemovalEventKind::Wait&&ordinary->events.back().value==100);
            if(waits==1){session.CallbackMonth(call.id)=7;session.CallbackState(call.id).settings.newspaperSubscription=1;session.CallbackState(call.id).census.scanTotals.fill(91);
                env.phase0->annualView=AnnualMicroView{999,false};env.phase0->removal->environment.tile.view.zoom=1;
                env.phase0->removal->environment.redraw.activeView.view.zoom=1;env.phase0->removal->environment.tile.view.automaticInvalidate=1;}
            CHECK(session.City().xbld[17*128+29]==0xc9&&session.Calendar().steps==299);
        }else if(call.kind==Phase0CallbackKind::PlantTail){++tail;const auto* ordinary=call.removal?std::get_if<OrdinaryRemovalStepEffects>(&*call.removal):nullptr;CHECK(ordinary&&ordinary->footprint&&ordinary->redraw);
            CHECK(std::as_const(session).CallbackCity(call.id).xbld[17*128+29]!=0xc9);
            CHECK((*std::as_const(session).CallbackCity(call.id).xmic)[8]==0xc9);(void)std::as_const(session).CallbackRedraw(call.id);
        }else if(call.kind==Phase0CallbackKind::Outer&&call.outer==Phase0Stage::NeedsNewspaperConstruct){CHECK(!call.receiver&&session.CallbackMonth(call.id)==7&&session.CallbackState(call.id).census.scanTotals[0]==91);}
        if(call.kind==Phase0CallbackKind::Outer&&call.outer==Phase0Stage::NeedsNewspaperDestroy)session.CallbackSteps(call.id)=322;
        CHECK(session.ResolveCallback(call.id,error));CHECK(!session.ResolveCallback(call.id,error));result=advance();
    }
    CHECK(result.completed&&entry==1&&waits==4&&tail==1&&session.City().xbld[17*128+29]!=0xc9);
    CHECK((*session.City().xmic)[8]==0&&session.State().census.scanTotals[0]==0);
    bool warning=false;for(const auto& notice:session.State().messages.notices)if(notice.words[0]==36)warning=true;
    CHECK(!OriginalNoticePriorities()||warning);
    CHECK(session.Phase0State()->redraw.dirty.top==session.Phase23State()->dirty.top);
    const auto shared=session.Phase0State()->redraw;CHECK(result.step==322&&shared.dirty.bottom!=inputs.phase23->runtime.dirty.bottom);
    env.phase23.emplace();env.phase23->documentUpdatesBlocked=1;session.Heartbeat();result=session.TryAdvance(env);
    CHECK(result.completed&&result.phase==23&&result.step==323);
    CHECK(session.Phase23State()->dirty.bottom==shared.dirty.bottom&&session.Phase0State()->redraw.dirty.bottom==shared.dirty.bottom);
    // A changed target token cannot be silently substituted for the captured
    // receiver after a wait, even when the active helper view has changed.
    env.phase0->annualView=AnnualMicroView{123,false};env.phase0->removal->receiverToken=123;
    Word(*city,4,299);
    CHECK(session.Load(*city,inputs,error));session.Heartbeat();result=session.TryAdvance(env);
    while(result.status==AdvanceStatus::NeedsCallback&&result.callback->kind!=Phase0CallbackKind::PlantWait){CHECK(session.ClaimCallback(result.callback->id,error)&&session.ResolveCallback(result.callback->id,error));result=session.TryAdvance(env);}
    CHECK(result.callback&&session.ClaimCallback(result.callback->id,error));env.phase0->removal->receiverToken=999;
    CHECK(session.ResolveCallback(result.callback->id,error));result=session.TryAdvance(env);
    CHECK(result.status==AdvanceStatus::Failed&&session.Calendar().steps==299&&session.City().xbld[17*128+29]==0xc9);
    return 0;
}

int GrowthRuntimeOwnership()
{
    auto city=std::make_unique<CityModel>();SessionFixture(*city);Word(*city,4,18);
    SimulationInputs inputs({7,11,9},StatisticsScratch::Storage{});inputs.growth.emplace();
    inputs.growth->vehicles={0x1111,0x2222,0x3333,0x4444,0xabcdef01,-123,456,0x5555,0x6666};
    auto& d=inputs.growth->redraw;d.dirty={9,10,11,12};d.traversalClip={21,22,23,24};d.rasterClip={31,32,33,34};d.shadowMode=0xa5a5a5a5;d.redrawWord=0xbeef;d.diagonalBounds={41,42,43,44};d.bufferBound=true;
    const auto values=[](const GrowthInputs& g){const auto& v=g.vehicles;const auto& r=g.redraw;return std::array<std::int64_t,28>{v.airplanes,v.helicopters,v.ships,v.native004D1864,v.helicopterTimer,v.shipX,v.shipY,v.ferries,v.trains,r.dirty.left,r.dirty.top,r.dirty.right,r.dirty.bottom,r.traversalClip.left,r.traversalClip.top,r.traversalClip.right,r.traversalClip.bottom,r.rasterClip.left,r.rasterClip.top,r.rasterClip.right,r.rasterClip.bottom,r.shadowMode,r.redrawWord,r.diagonalBounds[0],r.diagonalBounds[1],r.diagonalBounds[2],r.diagonalBounds[3],r.bufferBound};};
    const auto expected=values(*inputs.growth);const auto redrawSeed=d;const auto seed=inputs;std::string error;SimulationSession session;
    bool unloaded=false;try{session.GrowthState();}catch(const std::logic_error&){unloaded=true;}CHECK(unloaded);
    if(!OriginalGraphMinima()){CHECK(!session.Load(*city,inputs,error)&&!session.Ready()&&error.find("original table assets")!=std::string::npos);return 0;}
    for(unsigned mix=0;mix<4;++mix){
        inputs=seed;if(mix&1){inputs.phase0.emplace();inputs.phase0->redraw=redrawSeed;}if(mix&2){inputs.phase23.emplace();inputs.phase23->runtime={redrawSeed.shadowMode,redrawSeed.dirty};}
        CHECK(session.Load(*city,inputs,error)&&session.GrowthState()&&values(*session.GrowthState())==expected);
        const auto* committed=&session.City();const auto rejects=[&](const SimulationInputs& bad){return !session.Load(*city,bad,error)&& &session.City()==committed&&values(*session.GrowthState())==expected&&session.Calendar().steps==18;};
        if(mix&1){
            for(unsigned field=0;field<19;++field){auto bad=inputs;auto& r=bad.phase0->redraw;
                if(field<12){auto* rect=field<4?&r.dirty:field<8?&r.traversalClip:&r.rasterClip;auto* value=field%4==0?&rect->left:field%4==1?&rect->top:field%4==2?&rect->right:&rect->bottom;++*value;}
                else if(field==12)++r.shadowMode;else if(field==13)++r.redrawWord;else if(field<18)++r.diagonalBounds[field-14];else r.bufferBound=false;CHECK(rejects(bad));
            }
        }
        if(mix&2){for(unsigned field=0;field<5;++field){auto bad=inputs;auto& r=bad.phase23->runtime;if(field==4)++r.shadowMode;else{auto* value=field==0?&r.dirty.left:field==1?&r.dirty.top:field==2?&r.dirty.right:&r.dirty.bottom;++*value;}CHECK(rejects(bad));}}
        auto returned=*session.GrowthState();returned.vehicles.ships=0;returned.redraw.diagonalBounds.fill(0);inputs.growth->vehicles={};inputs.growth->redraw={};CHECK(values(*session.GrowthState())==expected);
        session.Heartbeat();const auto result=session.TryAdvance();CHECK(result.completed&&result.phase==19&&values(*session.GrowthState())==expected);
        session.Reset();unloaded=false;try{session.GrowthState();}catch(const std::logic_error&){unloaded=true;}CHECK(unloaded);
    }
    // Phase23 and growth share the canonical redraw even without a phase0 seed.
    inputs=seed;inputs.phase23.emplace();inputs.phase23->runtime={redrawSeed.shadowMode,redrawSeed.dirty};inputs.phase23->metrics.assign(1500,MarkerSpriteMetrics{8,8});
    Word(*city,4,22);city->xtxt.emplace();(*city->xtxt)[129]=0xfb;(*city->xtxt)[258]=0xc9;(*city->xthg)[0]=1;
    CHECK(session.Load(*city,inputs,error)&&!session.Phase0State());
    SimulationEnvironment env{0,AdvisoryInputs{NoticeInsertionInputs{OriginalNoticePriorities(),0,0},OriginalNoticeDecayRates()}};env.phase23.emplace();env.phase23->activeView.view={1,0,0};env.phase23->views={{true,true,false,0,0,{-1,-1000,1,1000}},{true,true,false,0,2,{-1,-1000,1,1000}}};
    session.Heartbeat();CHECK(session.TryAdvance(env).completed);auto observed=values(*session.GrowthState());auto changed=expected;changed[9]=4;changed[10]=0;changed[11]=12;CHECK(observed==changed&&session.Phase23State()->dirty.left==4&&session.Phase23State()->dirty.top==0);
    inputs.growth.reset();inputs.phase23.reset();CHECK(session.Load(*city,inputs,error)&&!session.GrowthState());return 0;
}


int GrowthSessionContinuation()
{
    if(!OriginalGraphMinima())return 0;
    auto city=std::make_unique<CityModel>();SessionFixture(*city);city->xbld.fill(0);city->xzon.fill(0);city->xbit.fill(0);
    SimulationInputs inputs({7,0,0},StatisticsScratch::Storage{});inputs.growth.emplace();inputs.growth->redraw.dirty={11,22,33,44};
    SimulationEnvironment env{0,AdvisoryInputs{NoticeInsertionInputs{std::nullopt,1,0},std::nullopt}};env.growth.emplace();env.growth->receiver=RemovalReceiver{123,false};env.growth->removalReceivers.push_back({123,0,{},false});
    SimulationSession session;std::string error;std::uint64_t previous=0;
    for(unsigned phase=3;phase<=18;++phase){
        const auto x=static_cast<std::int16_t>(4+(phase-3)/4),y=static_cast<std::int16_t>(4+(phase-3)%4);city->xbld.fill(0);city->xbld[x*128+y]=0x51;Word(*city,4,phase-1);
        CHECK(session.Load(*city,inputs,error));const auto* committed=&session.City();session.Heartbeat();auto result=session.TryAdvance(env);
        unsigned centers=0,entries=0,tails=0;std::uint64_t operation=0;
        while(result.status==AdvanceStatus::NeedsCallback){
            CHECK(result.growthCallback&&!result.callback&&!result.decision&&!session.PendingChoice()&&!session.PendingPhase0Callback());const auto call=*result.growthCallback;
            CHECK(call.id>previous&&call.step==phase&&call.location&&(*call.location)[0]==x&&(*call.location)[1]==y);previous=call.id;
            if(!operation)operation=call.operationId;CHECK(operation==call.operationId&&call.invocation==1&&call.receiver.receiverToken==123);
            CHECK(session.Calendar().steps==phase-1&& &session.City()==committed&&session.City().xbld[x*128+y]==0x51);
            CHECK(!session.ResolveGrowthCallback(call.id,error)&&session.ClaimGrowthCallback(call.id,error)&&!session.ClaimGrowthCallback(call.id,error));
            CHECK(!session.ClaimCallback(call.id,error)&&!session.ResolveDecision(call.id,7,error));
            if(call.kind==GrowthCallbackKind::Center){++centers;session.GrowthCallbackCity(call.id).xbld[x*128+y]=0;}
            else{bool denied=false;try{session.GrowthCallbackCity(call.id);}catch(const std::logic_error&){denied=true;}CHECK(denied);CHECK(std::as_const(session).GrowthCallbackCity(call.id).xbld[x*128+y]==0);
                if(call.kind==GrowthCallbackKind::Entry){++entries;CHECK(call.entry&&call.entry->acquireBitmapBuffer&&call.removalCallId==1);}
                else{CHECK(call.kind==GrowthCallbackKind::Tail);++tails;}
            }
            CHECK(session.ResolveGrowthCallback(call.id,error)&&!session.ResolveGrowthCallback(call.id,error));result=session.TryAdvance(env);
        }
        CHECK(result.completed&&result.phase==phase&&centers==1&&entries==1&&tails==1&&result.growthEffects.tiles==1024&&result.growthEffects.maintenanceInvocations==1);
        CHECK(session.Calendar().steps==phase&&session.City().xbld[x*128+y]==0&&session.GrowthState()->redraw.dirty.top==-1000&&session.GrowthState()->redraw.dirty.left==11);
        CHECK(!session.PendingGrowthCallback()&&!session.ResolveGrowthCallback(previous,error)&&!session.PendingChoice());
    }
    city->xbld.fill(0);Word(*city,4,2);env.growth->receiver=RemovalReceiver{0,false};CHECK(session.Load(*city,inputs,error));session.Heartbeat();const auto nullReceiver=session.TryAdvance(env);CHECK(nullReceiver.status==AdvanceStatus::Failed&&session.Calendar().steps==2&&!nullReceiver.growthCallback&&nullReceiver.error.find("registered pass receiver")!=std::string::npos);
    city->xbld[4*128+4]=0x51;env.growth->receiver=RemovalReceiver{123,false};CHECK(session.Load(*city,inputs,error));session.Heartbeat();auto pending=session.TryAdvance(env);CHECK(pending.growthCallback);const auto abandoned=pending.growthCallback->id;const auto original=session.RandomStreams();CHECK(session.ClaimGrowthCallback(abandoned,error));session.GrowthCallbackCity(abandoned).xbld[4*128+4]=0;CHECK(session.FailGrowthCallback(abandoned,"headless decline",error));
    const auto declined=session.TryAdvance(env);CHECK(declined.status==AdvanceStatus::Failed&&declined.error=="headless decline"&&!declined.growthCallback&&declined.growthEffects.tiles==0&&!session.PendingChoice()&&!session.PendingGrowthOperationId()&&session.Calendar().steps==2&&session.City().xbld[4*128+4]==0x51&&session.RandomStreams().crt==original.crt);
    CHECK(session.Load(*city,inputs,error));session.Heartbeat();pending=session.TryAdvance(env);CHECK(pending.growthCallback&&pending.growthCallback->id>abandoned&&!session.ResolveGrowthCallback(abandoned,error));const auto cancelled=pending.growthCallback->id;session.Reset();CHECK(!session.PendingGrowthCallback()&&!session.PendingGrowthOperationId()&&!session.ClaimGrowthCallback(cancelled,error));
    return 0;
}


static_assert(!std::is_default_constructible_v<sc2k::sim::GrowthTransportScratch>,"Native scratch bytes must be explicit");
static_assert(!std::is_constructible_v<sc2k::sim::GrowthTransportScratch,std::int16_t,std::int16_t>,"Coordinates alone do not supply native scratch");

int GrowthScratchTransaction()
{
    if(!OriginalGraphMinima())return 0;
    auto city=std::make_unique<CityModel>();SessionFixture(*city);Word(*city,4,17);city->xbld.fill(0);city->xzon.fill(0);city->xbit.fill(0x80);city->xund.emplace();city->xtxt.emplace();city->xbld[1]=0xc6;
    for(int i:{3*128+3,127*128+127}){city->xbld[i]=0x70;city->xzon[i]=0x82;}
    SimulationInputs inputs({7,0,0},StatisticsScratch::Storage{});inputs.growth.emplace();inputs.growth->redraw.dirty={11,22,33,44};
    SimulationEnvironment env{0,AdvisoryInputs{NoticeInsertionInputs{std::nullopt,1,0},std::nullopt}};env.growth.emplace();env.growth->receiver=RemovalReceiver{123,false};env.growth->transportScratch={{3,3,0}};
    SimulationSession session;std::string error;CHECK(session.Load(*city,inputs,error));CHECK((session.City().xbit[3*128+3]&0x40)&&(session.City().xbit[127*128+127]&0x40));
    const auto initial=session.City().xbld;const auto streams=session.RandomStreams();session.Heartbeat();const auto failed=session.TryAdvance(env);
    CHECK(failed.status==AdvanceStatus::Failed&&!failed.completed&&!failed.growthCallback&&failed.growthEffects.tiles==0&&failed.error.find("(127,127)")!=std::string::npos);
    CHECK(session.Calendar().steps==17&&session.City().xbld==initial&&session.RandomStreams().crt==streams.crt&&session.GrowthState()->redraw.dirty.top==22&&!session.PendingGrowthOperationId()&&!session.PendingChoice());
    // The first attempt's private cursor is gone. Reload starts a fresh sequence;
    // both explicitly supplied unequal bytes must bind to the two actual searches.
    env.growth->transportScratch.push_back({127,127,0xa5});CHECK(session.Load(*city,inputs,error));session.Heartbeat();const auto completed=session.TryAdvance(env);
    CHECK(completed.completed&&completed.phase==18&&!completed.growthCallback&&completed.growthEffects.tiles==1024&&session.Calendar().steps==18&&session.GrowthState()->redraw.dirty.top==-1000);
    CHECK(env.growth->transportScratch.size()==2&&env.growth->transportScratch[0].cost==0&&env.growth->transportScratch[1].cost==0xa5);
    // Both powered searches must use the same constant; unlike the strict
    // sequence above, the policy is not consumed by the first reached tile.
    env.growth->transportScratch.clear();env.growth->transportRootCost=0;
    CHECK(session.Load(*city,inputs,error));session.Heartbeat();const auto repeated=session.TryAdvance(env);
    CHECK(repeated.completed&&repeated.phase==18&&repeated.growthEffects.tiles==1024&&session.Calendar().steps==18&&!session.PendingGrowthOperationId());
    return 0;
}


int GrowthRemovalCallbacks()
{
    if(!OriginalGraphMinima())return 0;
    auto city=std::make_unique<CityModel>();SessionFixture(*city);Word(*city,4,2);city->xbld.fill(0);city->xzon.fill(0);city->xbit.fill(0);city->xtxt.emplace();city->xund.emplace();city->xbld[4*128+4]=0x51;
    SimulationInputs inputs({7,0,0},StatisticsScratch::Storage{});inputs.growth.emplace();inputs.phase23.emplace();inputs.phase23->metrics.assign(1500,MarkerSpriteMetrics{8,8});
    SimulationEnvironment env{0,AdvisoryInputs{NoticeInsertionInputs{std::nullopt,1,0},std::nullopt}};env.growth.emplace();env.growth->receiver=RemovalReceiver{123,false};env.growth->removalReceivers.push_back({123,0,{},false});env.growth->removalReceivers[0].environment.tile.view.clip={-10000,-10000,10000,10000};
    SimulationSession session;std::string error;CHECK(session.Load(*city,inputs,error));session.Heartbeat();auto result=session.TryAdvance(env);unsigned centers=0,entries=0,presents=0,waits=0,tails=0,loops=0;
    while(result.status==AdvanceStatus::NeedsCallback){
        CHECK(++loops<30&&result.growthCallback&&!result.callback&&!result.decision);const auto call=*result.growthCallback;CHECK(session.ClaimGrowthCallback(call.id,error));
        const auto observed=session.TryAdvance(env);CHECK(observed.growthCallback&&observed.growthCallback->id==call.id&&observed.growthCallback->claimed);
        CHECK(session.Calendar().steps==2&&session.City().xbld[4*128+4]==0x51&&session.GrowthState()->vehicles.helicopterTimer==0);
        switch(call.kind){
        case GrowthCallbackKind::Center:++centers;for(int x=4;x<8;++x)for(int y=1;y<=4;++y)session.GrowthCallbackCity(call.id).xbld[x*128+y]=0xc9;(*session.GrowthCallbackCity(call.id).xtxt)[4*128+4]=52;session.GrowthCallbackStreams(call.id)=Random({7,11,0});break;
        case GrowthCallbackKind::Entry:++entries;CHECK(call.entry&&call.entry->acquireBitmapBuffer&&call.removalCallId==1&&call.invocation==1);break;
        case GrowthCallbackKind::Present:{++presents;const auto* effect=std::get_if<OrdinaryRemovalStepEffects>(&*call.removal);CHECK(effect&&effect->frame&&effect->frame->requests.size()==16);unsigned invalidates=0;for(const auto& event:effect->frame->events)if(event.kind==RemovalExplosionEventKind::InvalidateActive)++invalidates;CHECK(invalidates==(waits?16u:0u));break;}
        case GrowthCallbackKind::Wait:{++waits;const auto* effect=std::get_if<OrdinaryRemovalStepEffects>(&*call.removal);CHECK(effect&&!effect->frame&&effect->events.back().kind==OrdinaryRemovalEventKind::Wait);if(waits==1){auto& c=session.GrowthCallbackCity(call.id);c.xbld[8*128+8]=0xfb;c.xzon[8*128+8]=0x80;c.xbit[8*128+8]=0;(*c.xtxt)[8*128+8]=51;(*c.xmic)[0]=0xfb;(*c.xmic)[1]=0xa5;session.GrowthCallbackVehicles(call.id).helicopterTimer=0xabcdef01;env.growth->removalReceivers[0].environment.tile.view.automaticInvalidate=1;session.SetSpeed(Speed::Pause);}break;}
        case GrowthCallbackKind::Tail:++tails;CHECK(std::as_const(session).GrowthCallbackCity(call.id).xbld[4*128+4]!=0xc9);break;
        case GrowthCallbackKind::Frontend:break;
        default:CHECK(false);
        }
        CHECK(session.ResolveGrowthCallback(call.id,error));result=session.TryAdvance(env);
    }
    CHECK(result.completed&&centers==1&&entries==1&&presents==4&&waits==4&&tails==1&&session.Calendar().steps==3);
    CHECK((*session.City().xmic)[1]==3&&session.City().xbld[8*128+8]==0xfb&&session.GrowthState()->vehicles.helicopterTimer==0xabcdef01&&session.CurrentSpeed()==Speed::Pause);
    session.Heartbeat();CHECK(session.TryAdvance(env).status==AdvanceStatus::Paused);return 0;
}


int GrowthFrontendWithoutMetrics()
{
    if(!OriginalGraphMinima())return 0;
    auto city=std::make_unique<CityModel>();SessionFixture(*city);Word(*city,4,2);city->xbld.fill(0);city->xzon.fill(0);city->xbit.fill(0);city->xtxt.emplace();city->xund.emplace();city->xbld[4*128+4]=0xf3;city->xzon[4*128+4]=10;(*city->xund)[4*128+4]=35;Word(*city,1018,1);city->xzon[4*128+8]=0x80;(*city->xtxt)[4*128+8]=51;(*city->xmic)[0]=0xfb;(*city->xmic)[1]=0xa5;
    std::array<unsigned,256> counts{};for(auto id:city->xbld)++counts[id];for(unsigned id=0;id<256;++id)Word(*city,124+id,counts[id]);
    SimulationInputs inputs({7,0,0},StatisticsScratch::Storage{});inputs.growth.emplace();inputs.growth->redraw.dirty={11,22,33,44};inputs.growth->redraw.diagonalBounds={1000,1000,0,0};
    SimulationEnvironment env{0,AdvisoryInputs{NoticeInsertionInputs{std::nullopt,1,0},std::nullopt}};env.growth.emplace();env.growth->receiver=RemovalReceiver{123,false};env.growth->removalReceivers.push_back({123,0,{},false});
    SimulationSession session;std::string error;
    const auto snapshot=[&](){unsigned h=2166136261u;const auto add=[&](unsigned v,unsigned n){for(unsigned i=0;i<n;++i)h=(h^((v>>(i*8))&255))*16777619u;};const auto& c=session.City();
        for(const auto* plane:{&c.xbld,&c.xbit,&c.xzon,&*c.xund})for(auto v:*plane)add(v,1);for(auto v:session.State().buildingTileCounts)add(static_cast<std::uint16_t>(v),2);for(auto v:*c.xthg)add(v,1);for(auto v:*c.xtxt)add(v,1);for(auto v:*c.xmic)add(v,1);for(const auto* plane:{&*c.xval,&*c.xcrm,&*c.xplt})for(auto v:*plane)add(v,1);
        const auto r=session.RandomStreams();add(r.game,4);add(r.feedback,2);add(r.crt,4);const auto g=*session.GrowthState();for(auto v:{g.redraw.dirty.left,g.redraw.dirty.top,g.redraw.dirty.right,g.redraw.dirty.bottom})add(v,4);for(auto v:session.State().census.sectorCounts)add(v,2);add(session.State().support.native004B301C,2);add(session.State().availability.masks[5],4);add(session.State().treasury,4);
        for(const auto& rect:{g.redraw.traversalClip,g.redraw.rasterClip})for(auto v:{rect.left,rect.top,rect.right,rect.bottom})add(v,4);add(g.redraw.shadowMode,4);add(g.redraw.redrawWord,2);add(g.redraw.bufferBound,1);for(auto v:g.redraw.diagonalBounds)add(v,2);return h;};
    env.growth->removalReceivers[0].environment.tile.view.clip={-100000,-100000,100000,100000};env.growth->removalReceivers[0].environment.redraw.viewClip={-100000,-100000,100000,100000};
for(bool available:{false,true}){inputs.phase23.reset();if(available){inputs.phase23.emplace();inputs.phase23->runtime={0,inputs.growth->redraw.dirty};inputs.phase23->metrics.assign(1500,MarkerSpriteMetrics{8,8});}CHECK(session.Load(*city,inputs,error));CHECK(snapshot()==growthScheduledFrontendExpected[0]);const auto initialCalendar=session.Calendar();const auto calendarUnchanged=[&](){const auto now=session.Calendar();return now.steps==initialCalendar.steps&&now.year==initialCalendar.year&&now.month==initialCalendar.month&&now.phase==initialCalendar.phase&&now.season==initialCalendar.season;};session.Heartbeat();auto result=session.TryAdvance(env);unsigned frontend=0,entries=0,tails=0;std::vector<GrowthCallbackKind> order;
    while(result.status==AdvanceStatus::NeedsCallback){CHECK(result.growthCallback&&order.size()<3);const auto call=*result.growthCallback;order.push_back(call.kind);CHECK(session.ClaimGrowthCallback(call.id,error)&&snapshot()==growthScheduledFrontendExpected[0]&&calendarUnchanged());
        if(call.kind==GrowthCallbackKind::Entry)++entries;
        else if(call.kind==GrowthCallbackKind::Frontend){++frontend;CHECK(call.removal);const auto* effect=std::get_if<OrdinaryRemovalStepEffects>(&*call.removal);CHECK(effect&&effect->prefix&&effect->prefix->availability);CHECK(effect->prefix->availability->count==2&&effect->prefix->availability->events[0].kind==AvailabilitySetterEffectKind::Mark5&&effect->prefix->availability->events[0].mask5==0&&effect->prefix->availability->events[1].kind==AvailabilitySetterEffectKind::Menu&&effect->prefix->availability->events[1].mask5==1);session.GrowthCallbackState(call.id).treasury=777;session.GrowthCallbackCity(call.id).xbld[4*128+8]=0xfb;}
        else{CHECK(call.kind==GrowthCallbackKind::Tail);++tails;}
        CHECK(snapshot()==growthScheduledFrontendExpected[0]&&calendarUnchanged());CHECK(session.ResolveGrowthCallback(call.id,error));CHECK(snapshot()==growthScheduledFrontendExpected[0]&&calendarUnchanged());result=session.TryAdvance(env);
    }
    const auto expectedOrder=available?std::vector<GrowthCallbackKind>{GrowthCallbackKind::Entry,GrowthCallbackKind::Frontend,GrowthCallbackKind::Tail}:std::vector<GrowthCallbackKind>{GrowthCallbackKind::Entry,GrowthCallbackKind::Frontend};CHECK(order==expectedOrder);
    CHECK(frontend==1&&entries==1);if(available)CHECK(result.completed&&tails==1&&session.State().treasury==777&&session.Calendar().steps==initialCalendar.steps+1&&session.Calendar().phase==3&&session.Calendar().year==initialCalendar.year&&session.Calendar().month==initialCalendar.month&&session.Calendar().season==initialCalendar.season&&snapshot()==growthScheduledFrontendExpected[1]&&(*session.City().xmic)[1]==3&&!session.PendingGrowthCallback()&&!session.PendingGrowthOperationId());else CHECK(result.status==AdvanceStatus::Failed&&tails==0&&result.error.find("sprite metric")!=std::string::npos&&calendarUnchanged()&&snapshot()==growthScheduledFrontendExpected[0]&&session.City().xbld[4*128+4]==0xf3&&!session.Phase23State()&&!session.PendingGrowthCallback()&&!session.PendingGrowthOperationId());}return 0;
}
int RunGrowthNestedRepair(bool invalidReceiver)
{
    if(!OriginalGraphMinima())return 0;
    auto city=std::make_unique<CityModel>();SessionFixture(*city);Word(*city,4,2);city->xbld.fill(0);city->xzon.fill(0);city->xbit.fill(0);city->xtxt.emplace();city->xund.emplace();city->xbld[20*128+28]=0x51;
    SimulationInputs inputs({7,0,0},StatisticsScratch::Storage{});inputs.growth.emplace();inputs.phase23.emplace();inputs.phase23->metrics.assign(1500,MarkerSpriteMetrics{8,8});
    SimulationEnvironment env{0,AdvisoryInputs{NoticeInsertionInputs{std::nullopt,1,0},std::nullopt}};env.growth.emplace();env.growth->receiver=RemovalReceiver{0x1111,false};bool nested=false;
    const auto refresh=[&](){env.growth->removalReceivers.clear();for(auto token:{0x1111u,0x2222u}){Phase0RemovalInput r;r.receiverToken=token;r.receiverZoom=token==0x1111?0:2;r.environment.activeViewToken=nested?0x3333:0x2222;r.environment.tile.view.zoom=nested?0:1;r.environment.tile.view.originX=100;r.environment.tile.view.originY=200;r.environment.tile.view.clip={-10000,-10000,10000,10000};r.environment.tile.view.automaticInvalidate=1;r.environment.redraw.view.zoom=r.receiverZoom;r.environment.redraw.viewClip=r.environment.redraw.client={-10000,-10000,10000,10000};r.environment.redraw.activeView.view={static_cast<unsigned>(r.environment.tile.view.zoom),100,200};env.growth->removalReceivers.push_back(r);}};
    refresh();SimulationSession session;std::string error;CHECK(session.Load(*city,inputs,error));session.Heartbeat();auto result=session.TryAdvance(env);
    unsigned entries=0,tails=0,childWaits=0,repairs=0,loops=0;std::vector<std::uint64_t> bindings,entered,returned;std::optional<std::array<std::uint8_t,kTileCount>> underground;RandomState repairRandom{};
    while(result.status==AdvanceStatus::NeedsCallback){CHECK(++loops<80&&result.growthCallback);const auto call=*result.growthCallback;CHECK(session.ClaimGrowthCallback(call.id,error));
        if(call.kind==GrowthCallbackKind::Center){ChainFixture f(168);session.GrowthCallbackCity(call.id)=*f.city;auto& state=session.GrowthCallbackState(call.id);state.buildingTileCounts[0xc9]=16;state.buildingTileCounts[0x61]=3;state.controls.mode=0;state.waterLevel=0;session.GrowthCallbackStreams(call.id)=Random({7,11,9});}
        else if(call.kind==GrowthCallbackKind::Entry){++entries;CHECK(call.entry&&call.entry->acquireBitmapBuffer&&call.removalDepth==bindings.size()+1);bindings.push_back(call.removalCallId);entered.push_back(call.removalCallId);CHECK(call.receiver.receiverToken==(entries==1?0x1111u:0x2222u));}
        else if(call.kind==GrowthCallbackKind::Nested){CHECK(bindings.size()==1&&call.nestedReceiverToken==0x2222);nested=true;}
        else if(call.kind==GrowthCallbackKind::Tail){++tails;CHECK(!bindings.empty()&&bindings.back()==call.removalCallId);returned.push_back(call.removalCallId);bindings.pop_back();}
        else if(call.kind==GrowthCallbackKind::Wait&&call.removalDepth==2){if(++childWaits==4){underground=session.GrowthCallbackCity(call.id).xund;session.GrowthCallbackCity(call.id).xund.reset();}}
        else if(call.kind==GrowthCallbackKind::Repair){++repairs;CHECK(underground&&bindings==std::vector<std::uint64_t>{1}&&call.removalCallId==1&&call.removalDepth==1&&call.receiver.receiverToken==0x1111&&!call.repairError.empty());
            const auto now=std::as_const(session).GrowthCallbackStreams(call.id).State();if(repairs==1)repairRandom=now;CHECK(now.crt==repairRandom.crt&&now.game==repairRandom.game&&now.feedback==repairRandom.feedback);
            for(unsigned owner=0;owner<5;++owner){bool denied=false;try{if(owner==0)session.GrowthCallbackCity(call.id);else if(owner==1)session.GrowthCallbackState(call.id);else if(owner==2)session.GrowthCallbackStreams(call.id);else if(owner==3)session.GrowthCallbackRedraw(call.id);else session.GrowthCallbackVehicles(call.id);}catch(const std::logic_error&){denied=true;}CHECK(denied);}
            CHECK(!session.AppendGrowthScratch(call.id,{{0,0,1}},error));if(repairs==2&&!invalidReceiver)CHECK(session.RepairGrowthUnderground(call.id,*underground,error));CHECK(repairs<=2);
        }else CHECK(call.kind==GrowthCallbackKind::Present||call.kind==GrowthCallbackKind::Wait||call.kind==GrowthCallbackKind::Frontend);
        CHECK(session.Calendar().steps==2&&session.City().xbld[20*128+28]==0x51);CHECK(session.ResolveGrowthCallback(call.id,error));refresh();if(invalidReceiver&&repairs)env.growth->removalReceivers.erase(env.growth->removalReceivers.begin());result=session.TryAdvance(env);
    }
    if(invalidReceiver){CHECK(result.status==AdvanceStatus::Failed&&result.error.find("does not describe")!=std::string::npos&&entries==2&&tails==1&&repairs==1&&bindings==std::vector<std::uint64_t>{1}&&session.Calendar().steps==2&&session.City().xbld[20*128+28]==0x51&&!session.PendingGrowthCallback());return 0;}
    if(!result.completed)std::fprintf(stderr,"nested growth failed:%s\n",result.error.c_str());CHECK(result.completed&&entries==2&&tails==2&&repairs==2&&childWaits==4&&bindings.empty());CHECK((entered==std::vector<std::uint64_t>{1,2})&&(returned==std::vector<std::uint64_t>{2,1}));return 0;
}


int GrowthNestedRepair(){if(RunGrowthNestedRepair(false))return 1;return RunGrowthNestedRepair(true);}

int GrowthTileEffects()
{
    if(!OriginalGraphMinima())return 0;
    PortFixture port(5);auto city=std::make_unique<CityModel>();SessionFixture(*city);Word(*city,4,7);city->xbld.fill(0);city->xzon.fill(0);city->xbit.fill(0);city->xbld[129]=0x51;
    SimulationInputs inputs({7,0,0},StatisticsScratch::Storage{});inputs.growth.emplace();inputs.phase23.emplace();inputs.phase23->metrics=port.metrics;
    SimulationEnvironment env{0,AdvisoryInputs{NoticeInsertionInputs{std::nullopt,1,0},std::nullopt}};env.growth.emplace();env.growth->receiver=RemovalReceiver{123,false};env.growth->tile=port.environment;env.growth->removalReceivers.push_back({123,0,{},false});
    SimulationSession session;std::string error;CHECK(session.Load(*city,inputs,error));session.Heartbeat();auto result=session.TryAdvance(env);std::vector<std::array<std::int16_t,2>> tiles;
    while(result.status==AdvanceStatus::NeedsCallback){const auto call=*result.growthCallback;CHECK(session.ClaimGrowthCallback(call.id,error));
        if(call.kind==GrowthCallbackKind::Center){auto& c=session.GrowthCallbackCity(call.id);c=*port.city;session.GrowthCallbackState(call.id)=*port.state;session.GrowthCallbackStreams(call.id)=Random({7,3,9});
            for(int x=1;x<128;x+=4)for(int y=1;y<128;y+=4){c.xbld[x*128+y]=0;c.xzon[x*128+y]=0;}
            for(int y:{29,33}){c.xzon[17*128+y]=8;c.xbit[16*128+y]|=0x40;}
        }else if(call.kind==GrowthCallbackKind::TileEffects){CHECK(call.location&&call.tile.port&&call.tile.port->activeInvalidations==1&&!call.tile.port->shipSound&&!call.tile.military);tiles.push_back(*call.location);CHECK(session.City().xbld[17*128+29]==0&&session.Calendar().steps==7);
            const auto& c=std::as_const(session).GrowthCallbackCity(call.id);CHECK(c.xbld[17*128+29]==0xe1);if(tiles.size()==1)CHECK(c.xbld[17*128+33]==0);
            bool denied=false;try{session.GrowthCallbackVehicles(call.id);}catch(const std::logic_error&){denied=true;}CHECK(denied&&!session.AppendGrowthScratch(call.id,{{1,1,0}},error));
        }else CHECK(call.kind==GrowthCallbackKind::Entry||call.kind==GrowthCallbackKind::Tail);
        CHECK(session.ResolveGrowthCallback(call.id,error));result=session.TryAdvance(env);
    }
    if(!result.completed)std::fprintf(stderr,"port growth failed:%s\n",result.error.c_str());CHECK(result.completed&&(tiles==std::vector<std::array<std::int16_t,2>>{{17,29},{17,33}})&&session.City().xbld[17*128+33]==0xe1);return 0;
}
int GrowthScratchAcrossCallback()
{
    if(!OriginalGraphMinima())return 0;
    auto city=std::make_unique<CityModel>();SessionFixture(*city);Word(*city,4,2);city->xbld.fill(0);city->xzon.fill(0);city->xbit.fill(0x80);city->xtxt.emplace();city->xund.emplace();city->xbld[1]=0xc6;city->xbld[4*128+4]=0x51;
    for(int index:{0,8*128+8}){city->xbld[index]=0x70;city->xzon[index]=0x82;}
    SimulationInputs inputs({7,0,0},StatisticsScratch::Storage{});inputs.growth.emplace();SimulationEnvironment env{0,AdvisoryInputs{NoticeInsertionInputs{std::nullopt,1,0},std::nullopt}};env.growth.emplace();env.growth->receiver=RemovalReceiver{123,false};env.growth->transportScratch={{0,0,0}};env.growth->removalReceivers.push_back({123,0,{},false});
    SimulationSession session;std::string error;CHECK(session.Load(*city,inputs,error));session.Heartbeat();auto result=session.TryAdvance(env);unsigned centers=0;
    while(result.status==AdvanceStatus::NeedsCallback){const auto call=*result.growthCallback;CHECK(!session.AppendGrowthScratch(call.id,{{8,8,0xa5}},error)&&session.ClaimGrowthCallback(call.id,error));
        if(call.kind==GrowthCallbackKind::Center){++centers;session.GrowthCallbackCity(call.id).xbld[4*128+4]=0;std::vector<GrowthTransportScratch> extra{{8,8,0xa5}};CHECK(session.AppendGrowthScratch(call.id,extra,error));extra[0]={99,99,0};env.growth->transportScratch={{99,99,1}};}
        else CHECK((call.kind==GrowthCallbackKind::Entry||call.kind==GrowthCallbackKind::Tail)&&!session.AppendGrowthScratch(call.id,{{1,1,0}},error));
        CHECK(session.ResolveGrowthCallback(call.id,error));result=session.TryAdvance(env);
    }
    if(!result.completed)std::fprintf(stderr,"callback scratch failed:%s\n",result.error.c_str());CHECK(result.completed&&centers==1&&result.growthEffects.tiles==1024);return 0;
}


int GrowthScheduledCallback(unsigned mode=0)
{
    if(!OriginalGraphMinima())return 0;const bool context=mode!=0&&mode!=8,f7=mode==2,transport=mode>=3&&mode<=7,constant=mode>=5;
    const auto zones=OriginalZoneBuildingTables();const auto tiles=OriginalTileDirtyTables();CHECK(zones&&tiles);unsigned rci=0;while(rci<86&&(zones->states[rci]!=2||zones->growthClasses[rci]<=0))++rci;CHECK(rci<86);
    const auto corners=OriginalCornerMarkers();unsigned construction=0;while(construction<86&&(zones->states[construction]!=1||!(zones->growthClasses[construction]&2)))++construction;CHECK(construction<86&&corners);
    const auto* expected=mode==6?growthScheduledTransportA5Expected:transport?growthScheduledTransportExpected:f7?growthScheduledF7Expected:context?growthScheduledContextExpected:growthScheduledCallbackExpected;
    auto city=std::make_unique<CityModel>();SessionFixture(*city);Word(*city,4,2);if(context)Word(*city,1035,1);city->xbld.fill(0);city->xbit.fill(0);city->xzon.fill(0);
    city->xbld[4*128+4]=0x51;city->xzon[4*128+8]=0x80;city->xtxt.emplace();city->xund.emplace();(*city->xtxt)[4*128+8]=51;(*city->xmic)[0]=0xfb;(*city->xmic)[1]=0xa5;
    std::array<unsigned,256> counts{};for(auto id:city->xbld)++counts[id];for(unsigned id=0;id<256;++id)Word(*city,124+id,counts[id]);
    SimulationInputs inputs({7,1,0},StatisticsScratch::Storage{});inputs.growth.emplace();inputs.growth->redraw.dirty={11,22,33,44};
    if(context){inputs.growth->vehicles.ferries=0x1357;inputs.growth->vehicles.trains=0x2468;inputs.growth->redraw.diagonalBounds={1000,1000,0,0};}
    SimulationSession session;std::string error;CHECK(session.Load(*city,inputs,error));
    const auto initialCalendar=session.Calendar();CHECK(initialCalendar.steps==2);
    const auto calendarUnchanged=[&](){const auto now=session.Calendar();return now.steps==initialCalendar.steps&&now.year==initialCalendar.year&&now.month==initialCalendar.month&&now.phase==initialCalendar.phase&&now.season==initialCalendar.season;};
    const auto snapshot=[&](){
        unsigned h=2166136261u;const auto add=[&](unsigned v,unsigned n){for(unsigned i=0;i<n;++i)h=(h^((v>>(i*8))&255))*16777619u;};
        const auto& c=session.City();for(const auto* plane:{&c.xbld,&c.xbit,&c.xzon,&*c.xund})for(auto v:*plane)add(v,1);
        for(auto v:session.State().buildingTileCounts)add(static_cast<std::uint16_t>(v),2);for(auto v:*c.xthg)add(v,1);for(auto v:*c.xtxt)add(v,1);for(auto v:*c.xmic)add(v,1);
        for(const auto* plane:{&*c.xval,&*c.xcrm,&*c.xplt})for(auto v:*plane)add(v,1);
        const auto r=session.RandomStreams();add(r.game,4);add(r.feedback,2);add(r.crt,4);const auto d=session.GrowthState()->redraw.dirty;for(auto v:{d.left,d.top,d.right,d.bottom})add(v,4);
        if(context){for(auto v:session.State().census.scanTotals)add(v,4);add(session.State().controls.rotation,2);add(session.State().census.population,4);const auto g=*session.GrowthState();
            for(auto v:{g.vehicles.airplanes,g.vehicles.helicopters,g.vehicles.ships,g.vehicles.native004D1864})add(v,2);add(g.vehicles.helicopterTimer,4);add(static_cast<std::uint16_t>(g.vehicles.shipX),2);add(static_cast<std::uint16_t>(g.vehicles.shipY),2);add(g.vehicles.ferries,2);add(g.vehicles.trains,2);for(auto v:g.redraw.diagonalBounds)add(v,2);}
        if(transport){for(auto v:*c.xtrf)add(v,1);const auto& u=*session.State().utilities;for(auto v:{u.native004B11A0,u.native004B11A4,u.native004B1200})add(v,4);}
        return h;
    };
    CHECK(snapshot()==expected[0]);
    SimulationEnvironment env{0,AdvisoryInputs{NoticeInsertionInputs{std::nullopt,1,0},std::nullopt}};env.growth.emplace();env.growth->receiver=RemovalReceiver{123,false};env.growth->removalReceivers.push_back({123,0,{},false});
    env.growth->tile.view.clip={-100000,-100000,100000,100000};
    std::vector<GrowthTransportScratch> scratch{{4,12,0}};
    if(constant)env.growth->transportRootCost=mode==6?0xa5:0;
    if(mode==7)env.growth->transportScratch=scratch;
    session.Heartbeat();auto result=session.TryAdvance(env);std::vector<GrowthCallbackKind> order;
    if(mode==7){CHECK(result.status==AdvanceStatus::Failed&&!result.completed&&result.error=="Growth constant root cost conflicts with coordinate scratch sequence"&&snapshot()==expected[0]&&calendarUnchanged()&&!session.PendingGrowthCallback()&&!session.PendingGrowthOperationId());return 0;}
    while(result.status==AdvanceStatus::NeedsCallback){
        CHECK(result.growthCallback&&order.size()<3);const auto call=*result.growthCallback;order.push_back(call.kind);CHECK(call.location&&(*call.location==std::array<std::int16_t,2>{4,4})&&call.invocation==1&&call.receiver.receiverToken==123);
        CHECK(session.ClaimGrowthCallback(call.id,error)&&snapshot()==expected[0]&&calendarUnchanged());
        if(call.kind==GrowthCallbackKind::Center){
            if(constant){CHECK(!session.AppendGrowthScratch(call.id,scratch,error)&&!error.empty());CHECK(session.AppendGrowthScratch(call.id,{},error));
                env.growth->transportRootCost=mode==6?0:0xa5;env.growth->transportScratch={{99,99,1}};}
            auto& c=session.GrowthCallbackCity(call.id);c.xbld[4*128+4]=0;if(context){c.xbld[4*128+8]=0xdd;c.xzon[4*128+8]=8;c.xbit[4*128+8]=0x40;c.xbld[4*128+12]=static_cast<std::uint8_t>(0x70+rci);c.xzon[4*128+12]=static_cast<std::uint8_t>(tiles->corners[0]|2);
                session.GrowthCallbackState(call.id).controls.rotation=1;session.GrowthCallbackState(call.id).census.population=0;session.GrowthCallbackStreams(call.id)=Random({7,f7?958u:159u,9});
                if(transport){c.xbit[4*128+12]=0x40;for(auto at:{4*128+13,4*128+14,5*128+13})c.xbld[at]=0x1d;
                    if(mode==3){CHECK(session.AppendGrowthScratch(call.id,scratch,error));scratch[0]={4,12,0xa5};env.growth->transportScratch=scratch;}}
                if(f7){session.GrowthCallbackState(call.id).buildingTileCounts[0xf7]=100;for(int x:{4,5})for(int y:{15,16}){const auto i=x*128+y;c.xbld[i]=static_cast<std::uint8_t>(0x70+construction);c.xzon[i]=static_cast<std::uint8_t>(x==4&&y==16?(tiles->corners[0]|2):2);c.xbit[i]=0;}}}
            else c.xbld[4*128+8]=0xfb;}
        else CHECK(call.kind==GrowthCallbackKind::Entry||call.kind==GrowthCallbackKind::Tail);
        CHECK(snapshot()==expected[0]&&calendarUnchanged());
        CHECK(session.ResolveGrowthCallback(call.id,error));CHECK(snapshot()==expected[0]&&calendarUnchanged());result=session.TryAdvance(env);
    }
    CHECK((order==std::vector<GrowthCallbackKind>{GrowthCallbackKind::Center,GrowthCallbackKind::Entry,GrowthCallbackKind::Tail}));
    if(mode==4){CHECK(result.missingInput==SimulationInput::GrowthTransportRootCost);CHECK(result.status==AdvanceStatus::Failed&&result.error=="Growth tile (4,12): Reached growth transport requires its root scratch byte"&&snapshot()==expected[0]&&calendarUnchanged()&&!session.PendingGrowthCallback()&&!session.PendingGrowthOperationId());return 0;}
    CHECK(!result.missingInput);
    if(!result.completed)std::fprintf(stderr,"scheduled callback: %s\n",result.error.c_str());
    CHECK(result.completed&&result.phase==3&&result.growthEffects.tiles==1024&&result.growthEffects.maintenanceInvocations==1&&result.growthEffects.maintenanceNotices==1);
    CHECK(snapshot()==expected[1]&&(*session.City().xmic)[1]==(context?0xa5:3));
    if(context)CHECK(session.State().census.scanTotals[7]==static_cast<unsigned>(zones->scanWeights[zones->growthClasses[rci]])&&session.GrowthState()->vehicles.airplanes==1&&session.State().controls.rotation==1);
    if(f7){CHECK(session.State().buildingTileCounts[0xf7]==104&&session.State().buildingTileCounts[0x70+construction]==-4);unsigned i=0;const unsigned indices[]={4,7,5,6};for(int x:{4,5})for(int y:{15,16}){const auto at=x*128+y;CHECK(session.City().xbld[at]==0xf7&&session.City().xbit[at]==0xe0&&session.City().xzon[at]==(*corners)[indices[i++]]);}}
    return 0;
}

int GrowthScheduledNested()
{
    if(!OriginalGraphMinima())return 0;
    for(bool repair:{false,true}){
        auto city=std::make_unique<CityModel>();SessionFixture(*city);Word(*city,4,2);city->xbld.fill(0);city->xzon.fill(0);city->xbit.fill(0);city->xtxt.emplace();city->xund.emplace();city->xbld[20*128+28]=0x51;
        std::array<unsigned,256> counts{};for(auto id:city->xbld)++counts[id];for(unsigned id=0;id<256;++id)Word(*city,124+id,counts[id]);
        SimulationInputs inputs({7,0,0},StatisticsScratch::Storage{});inputs.growth.emplace();inputs.growth->redraw.dirty={11,22,33,44};inputs.growth->redraw.diagonalBounds={1000,1000,0,0};inputs.phase23.emplace();inputs.phase23->runtime={0,inputs.growth->redraw.dirty};inputs.phase23->metrics.assign(1500,MarkerSpriteMetrics{8,8});
        SimulationSession session;std::string error;CHECK(session.Load(*city,inputs,error));std::vector<MarkerSpriteRequest> requests;
        const auto snapshot=[&](bool sprites){unsigned h=2166136261u;const auto add=[&](unsigned v,unsigned n){for(unsigned i=0;i<n;++i)h=(h^((v>>(i*8))&255))*16777619u;};const auto& c=session.City();if(!c.xund||!c.xtxt||!c.xthg)return 0u;for(auto v:c.altm)add(v,2);for(const auto* plane:{&c.xbld,&c.xbit,&c.xzon,&c.xter,&*c.xund,&*c.xtxt})for(auto v:*plane)add(v,1);for(auto v:*c.xthg)add(v,1);
            for(auto v:session.State().buildingTileCounts)add(static_cast<std::uint16_t>(v),2);for(auto v:session.State().census.sectorCounts)add(v,2);add(session.State().support.native004B301C,2);const auto r=session.RandomStreams();add(r.crt,4);add(r.game,4);add(r.feedback,2);const auto d=session.GrowthState()->redraw;
            for(const auto& rect:{d.dirty,d.traversalClip,d.rasterClip})for(auto v:{rect.left,rect.top,rect.right,rect.bottom})add(v,4);add(d.shadowMode,4);add(d.redrawWord,2);add(d.bufferBound,1);for(auto v:d.diagonalBounds)add(v,2);
            if(sprites){add(static_cast<unsigned>(requests.size()),4);for(const auto& r:requests){add(r.sprite,2);add(static_cast<std::uint16_t>(r.x),2);add(static_cast<std::uint16_t>(r.y),2);add(r.flip,2);}}return h;};
        const auto initialCalendar=session.Calendar();const auto calendarUnchanged=[&](){const auto now=session.Calendar();return now.steps==initialCalendar.steps&&now.year==initialCalendar.year&&now.month==initialCalendar.month&&now.phase==initialCalendar.phase&&now.season==initialCalendar.season;};CHECK(snapshot(false)==growthScheduledNestedExpected[0]);
        SimulationEnvironment env{0,AdvisoryInputs{NoticeInsertionInputs{std::nullopt,1,0},std::nullopt}};env.growth.emplace();env.growth->receiver=RemovalReceiver{0x1111,false};
        for(auto token:{0x1111u,0x2222u}){Phase0RemovalInput r;r.receiverToken=token;r.receiverZoom=0;r.environment.activeViewToken=0x2222;r.environment.tile.view.clip=r.environment.redraw.viewClip=r.environment.redraw.client={-10000,-10000,10000,10000};env.growth->removalReceivers.push_back(r);}
        using Key=std::array<std::uint64_t,2>;std::vector<Key> bindings,entered,retired;unsigned centers=0,waits=0,childWaits=0,repairs=0,presents=0,loops=0;std::uint64_t operation=0;std::optional<std::array<std::uint8_t,kTileCount>> underground;RandomState repairRandom{};
        session.Heartbeat();auto result=session.TryAdvance(env);
        while(result.status==AdvanceStatus::NeedsCallback){CHECK(++loops<80&&result.growthCallback);const auto call=*result.growthCallback;CHECK(session.ClaimGrowthCallback(call.id,error)&&snapshot(false)==growthScheduledNestedExpected[0]&&calendarUnchanged());if(!operation)operation=call.operationId;CHECK(operation==call.operationId);
            if(call.removal){if(const auto* bridge=std::get_if<BridgeRemovalStepEffects>(&*call.removal)){for(const auto& span:bridge->spans)requests.insert(requests.end(),span.requests.begin(),span.requests.end());for(const auto& e:bridge->events)if(e.kind==BridgeRemovalEventKind::Present)++presents;}
                else if(const auto* ordinary=std::get_if<OrdinaryRemovalStepEffects>(&*call.removal)){if(ordinary->frame)requests.insert(requests.end(),ordinary->frame->requests.begin(),ordinary->frame->requests.end());}}
            if(call.kind==GrowthCallbackKind::Center){CHECK(call.location);if(++centers==1){CHECK((*call.location==std::array<std::int16_t,2>{20,28}));ChainFixture f(168);auto& c=session.GrowthCallbackCity(call.id);c.altm=f.city->altm;c.xbld=f.city->xbld;c.xbit=f.city->xbit;c.xzon=f.city->xzon;c.xter=f.city->xter;c.xund=f.city->xund;c.xtxt=f.city->xtxt;c.xthg=f.city->xthg;auto& state=session.GrowthCallbackState(call.id);state.buildingTileCounts[0xc9]=16;state.buildingTileCounts[0x61]=3;state.controls.mode=0;state.waterLevel=0;session.GrowthCallbackStreams(call.id)=Random({7,11,0});}
                else{CHECK(centers==2&&(*call.location==std::array<std::int16_t,2>{28,28}));session.GrowthCallbackCity(call.id).xbld[28*128+28]=0;}}
            else if(call.kind==GrowthCallbackKind::Entry){CHECK(call.entry&&call.entry->acquireBitmapBuffer&&call.removalDepth==bindings.size()+1);Key key{call.invocation,call.removalCallId};bindings.push_back(key);entered.push_back(key);CHECK(call.receiver.receiverToken==(entered.size()==2?0x2222u:0x1111u));}
            else if(call.kind==GrowthCallbackKind::Nested){CHECK(bindings.size()==1&&call.nestedReceiverToken==0x2222);}
            else if(call.kind==GrowthCallbackKind::Tail){CHECK(!bindings.empty()&&(bindings.back()==Key{call.invocation,call.removalCallId}));retired.push_back(bindings.back());bindings.pop_back();}
            else if(call.kind==GrowthCallbackKind::Present)++presents;
            else if(call.kind==GrowthCallbackKind::Wait){++waits;if(call.removalDepth==2&&++childWaits==4&&repair){underground=session.GrowthCallbackCity(call.id).xund;session.GrowthCallbackCity(call.id).xund.reset();}if(waits==5){auto& c=session.GrowthCallbackCity(call.id);c.xbld[28*128+28]=0x51;c.xzon[28*128+28]=0;c.xbit[28*128+28]=0;}}
            else if(call.kind==GrowthCallbackKind::Repair){CHECK(repair&&underground&&!bindings.empty()&&(bindings.back()==Key{call.invocation,call.removalCallId})&&(bindings==std::vector<Key>{{1,1}})&&call.removalDepth==1&&call.receiver.receiverToken==0x1111);const auto r=std::as_const(session).GrowthCallbackStreams(call.id).State();if(++repairs==1)repairRandom=r;CHECK(r.crt==repairRandom.crt&&r.game==repairRandom.game&&r.feedback==repairRandom.feedback);if(repairs==2)CHECK(session.RepairGrowthUnderground(call.id,*underground,error));CHECK(repairs<=2);}
            else CHECK(false);
            CHECK(snapshot(false)==growthScheduledNestedExpected[0]&&calendarUnchanged());CHECK(session.ResolveGrowthCallback(call.id,error));CHECK(snapshot(false)==growthScheduledNestedExpected[0]&&calendarUnchanged());result=session.TryAdvance(env);
        }
        if(!result.completed)std::fprintf(stderr,"scheduled nested: %s\n",result.error.c_str());CHECK(result.completed&&result.phase==3&&result.growthEffects.tiles==1024&&result.growthEffects.maintenanceInvocations==2&&result.growthEffects.maintenanceNotices==2&&centers==2&&waits==5&&childWaits==4&&presents==5&&repairs==(repair?2u:0u)&&requests.size()==64&&bindings.empty());
        CHECK(session.City().misc==city->misc&&session.City().xmic==city->xmic&&session.City().xtrf==city->xtrf&&session.City().xplt==city->xplt&&session.City().xval==city->xval&&session.City().xcrm==city->xcrm&&session.City().xplc==city->xplc&&session.City().xfir==city->xfir&&session.City().xpop==city->xpop&&session.City().xrog==city->xrog);
        CHECK((entered==std::vector<Key>{{1,1},{1,2},{2,1}})&&(retired==std::vector<Key>{{1,2},{1,1},{2,1}}));CHECK(snapshot(true)==growthScheduledNestedExpected[1]&&!session.PendingGrowthCallback()&&!session.PendingGrowthOperationId());const auto finalCalendar=session.Calendar();CHECK(finalCalendar.steps==initialCalendar.steps+1&&finalCalendar.phase==3&&finalCalendar.year==initialCalendar.year&&finalCalendar.month==initialCalendar.month&&finalCalendar.season==initialCalendar.season);
    }
    return 0;
}

int GrowthScheduledSpecial()
{
    if(!OriginalGraphMinima())return 0;
    for(unsigned military=0;military<2;++military){
        auto city=std::make_unique<CityModel>();SessionFixture(*city);Word(*city,4,2);Word(*city,915,military?5:0);Word(*city,1002,military?18:0);
        city->xbld.fill(0);city->xzon.fill(0);city->xbit.fill(0x80);city->xbld[1]=0xc6;city->xund.emplace();city->xtxt.emplace();(*city->xmic)[0]=0xfb;(*city->xmic)[1]=0xa5;
        if(military){for(int x=3;x<6;++x)for(int y:{7,8,9,11,12,13})city->xzon[x*128+y]=7;}
        else{for(int y=1;y<6;++y)city->xbld[128+y]=0xdd;for(int y:{8,12})city->xzon[4*128+y]=8;}
        std::array<unsigned,256> counts{};for(unsigned i=0;i<city->xbld.size();++i)if((city->xzon[i]&15)!=7)++counts[city->xbld[i]];for(unsigned id=0;id<256;++id)Word(*city,124+id,counts[id]);
        SimulationInputs inputs({7,3,0},StatisticsScratch::Storage{});inputs.growth.emplace();inputs.growth->redraw.dirty={11,22,33,44};inputs.growth->redraw.diagonalBounds={1000,1000,0,0};inputs.growth->vehicles.ferries=0x1357;inputs.growth->vehicles.trains=0x2468;
        inputs.phase23.emplace();inputs.phase23->runtime={0,inputs.growth->redraw.dirty};inputs.phase23->metrics.assign(1500,MarkerSpriteMetrics{8,8});
        SimulationSession session;std::string error;CHECK(session.Load(*city,inputs,error));
        const auto initialCalendar=session.Calendar();CHECK(initialCalendar.steps==2);const auto calendarUnchanged=[&](){const auto now=session.Calendar();return now.steps==initialCalendar.steps&&now.year==initialCalendar.year&&now.month==initialCalendar.month&&now.phase==initialCalendar.phase&&now.season==initialCalendar.season;};
        const auto snapshot=[&](){unsigned h=2166136261u;const auto add=[&](unsigned v,unsigned n){for(unsigned i=0;i<n;++i)h=(h^((v>>(i*8))&255))*16777619u;};const auto& c=session.City();
            for(const auto* plane:{&c.xbld,&c.xbit,&c.xzon,&*c.xund})for(auto v:*plane)add(v,1);for(auto v:session.State().buildingTileCounts)add(static_cast<std::uint16_t>(v),2);
            for(auto v:*c.xthg)add(v,1);for(auto v:*c.xtxt)add(v,1);for(auto v:*c.xmic)add(v,1);for(const auto* plane:{&*c.xval,&*c.xcrm,&*c.xplt})for(auto v:*plane)add(v,1);
            const auto r=session.RandomStreams();add(r.game,4);add(r.feedback,2);add(r.crt,4);const auto g=*session.GrowthState();for(auto v:{g.redraw.dirty.left,g.redraw.dirty.top,g.redraw.dirty.right,g.redraw.dirty.bottom})add(v,4);
            for(auto v:session.State().census.sectorCounts)add(v,2);add(session.State().support.native004B301C,2);for(auto v:{g.vehicles.airplanes,g.vehicles.helicopters,g.vehicles.ships,g.vehicles.native004D1864})add(v,2);
            add(g.vehicles.helicopterTimer,4);add(static_cast<std::uint16_t>(g.vehicles.shipX),2);add(static_cast<std::uint16_t>(g.vehicles.shipY),2);add(g.vehicles.ferries,2);add(g.vehicles.trains,2);for(auto v:g.redraw.diagonalBounds)add(v,2);return h;};
        CHECK(snapshot()==growthScheduledSpecialExpected[military][0]);
        SimulationEnvironment env{0,AdvisoryInputs{NoticeInsertionInputs{std::nullopt,1,0},std::nullopt}};env.growth.emplace();env.growth->receiver=RemovalReceiver{123,false};env.growth->tile.view.clip={-100000,-100000,100000,100000};env.growth->tile.view.automaticInvalidate=1;
        session.Heartbeat();auto result=session.TryAdvance(env);unsigned callbacks=0;
        while(result.status==AdvanceStatus::NeedsCallback){CHECK(!military&&callbacks<2&&result.growthCallback);const auto call=*result.growthCallback;CHECK(call.kind==GrowthCallbackKind::TileEffects&&call.location&&(*call.location==std::array<std::int16_t,2>{4,static_cast<std::int16_t>(8+callbacks*4)})&&call.tile.port&&!call.tile.military&&call.tile.port->activeInvalidations==1&&!call.tile.port->shipSound);
            CHECK(session.ClaimGrowthCallback(call.id,error)&&snapshot()==growthScheduledSpecialExpected[military][0]&&calendarUnchanged());
            const auto& candidate=std::as_const(session).GrowthCallbackCity(call.id);CHECK(candidate.xbld[4*128+8]==0xe1&&candidate.xbld[4*128+12]==(callbacks?0xea:0));
            CHECK(session.ResolveGrowthCallback(call.id,error)&&snapshot()==growthScheduledSpecialExpected[military][0]&&calendarUnchanged());++callbacks;result=session.TryAdvance(env);}
        if(!result.completed)std::fprintf(stderr,"scheduled special: %s\n",result.error.c_str());CHECK(result.completed&&result.phase==3&&result.growthEffects.tiles==1024&&result.growthEffects.maintenanceInvocations==0&&callbacks==(military?0u:2u));CHECK(snapshot()==growthScheduledSpecialExpected[military][1]);const auto finalCalendar=session.Calendar();CHECK(finalCalendar.steps==initialCalendar.steps+1&&finalCalendar.phase==3&&finalCalendar.year==initialCalendar.year&&finalCalendar.month==initialCalendar.month&&finalCalendar.season==initialCalendar.season&&!session.PendingGrowthCallback()&&!session.PendingGrowthOperationId());
        if(military){CHECK(session.State().census.sectorCounts[15]==18&&session.State().census.sectorCounts[0]==0&&session.State().buildingTileCounts[0xf9]==0);for(int x=3;x<6;++x)for(int y:{7,8,9,11,12,13})CHECK(session.City().xbld[x*128+y]==0xf9&&(*session.City().xund)[x*128+y]==0x22);}
        else CHECK(session.State().buildingTileCounts[0xdd]==5&&session.State().buildingTileCounts[0xe1]==1&&session.State().buildingTileCounts[0xea]==1);
    }
    return 0;
}

int GrowthScheduledVehicles()
{
    const auto rules=OriginalEntityTransportTables();if(!OriginalGraphMinima())return 0;CHECK(rules);
    for(unsigned profile=0;profile<3;++profile){
        const bool ferry=profile!=0;
        auto city=std::make_unique<CityModel>();SessionFixture(*city);Word(*city,4,2);Word(*city,124+0xf4,0);
        city->xbld.fill(0);city->xbit.fill(0x80);city->xzon.fill(0);city->xbld[1]=0xc6;
        city->xund.emplace();city->xtxt.emplace();city->xthg.emplace();
        const unsigned building=ferry?0xf8:0xed,saved=profile==2?18:ferry?36:8,current=profile==1?3:1;
        for(int y:{48,60}){
            for(unsigned d=0;d<4;++d){
                const int x1=32+(ferry?rules->ferryDx[d]:rules->trainDx[d]),y1=y+(ferry?rules->ferryDy[d]:rules->trainDy[d]);
                if(ferry){if(profile!=2||y!=48||d==0)city->xbit[x1*128+y1]|=4;}
                else{city->xbld[x1*128+y1]=0x2c;for(unsigned r=0;r<4;++r)city->xbld[(x1+rules->routeDx[r])*128+y1+rules->routeDy[r]]=0x2c;}
            }
            city->xbld[32*128+y]=static_cast<std::uint8_t>(building);
        }
        for(unsigned y=1;y<saved-1;++y)city->xbld[128+y]=static_cast<std::uint8_t>(building);
        std::array<unsigned,256> counts{};for(auto id:city->xbld)++counts[id];for(unsigned id=0;id<256;++id)Word(*city,124+id,counts[id]);
        SimulationInputs inputs({7,1,0},StatisticsScratch::Storage{});inputs.growth.emplace();inputs.growth->redraw.dirty={11,22,33,44};
        if(ferry)inputs.growth->vehicles.ferries=current;else inputs.growth->vehicles.trains=current;
        SimulationSession session;std::string error;CHECK(session.Load(*city,inputs,error));
        const auto snapshot=[&](){
            unsigned h=2166136261u;const auto add=[&](unsigned v,unsigned n){for(unsigned i=0;i<n;++i)h=(h^((v>>(i*8))&255))*16777619u;};
            const auto& c=session.City();for(const auto* plane:{&c.xbld,&c.xbit,&c.xzon,&*c.xund})for(auto v:*plane)add(v,1);
            for(auto v:session.State().buildingTileCounts)add(static_cast<std::uint16_t>(v),2);
            for(auto v:*c.xthg)add(v,1);for(auto v:*c.xtxt)add(v,1);
            add(session.RandomStreams().game,4);add(session.RandomStreams().feedback,2);const auto growth=*session.GrowthState();
            add(growth.vehicles.ferries,2);add(growth.vehicles.trains,2);for(auto v:{growth.redraw.dirty.left,growth.redraw.dirty.top,growth.redraw.dirty.right,growth.redraw.dirty.bottom})add(v,4);return h;
        };
        CHECK(session.State().buildingTileCounts[building]==saved&&session.RandomStreams().crt==1);
        CHECK(snapshot()==growthScheduledVehiclesExpected[profile][0]);
        SimulationEnvironment env{0,AdvisoryInputs{NoticeInsertionInputs{std::nullopt,1,0},std::nullopt}};
        env.growth.emplace();env.growth->receiver=RemovalReceiver{123,false};session.Heartbeat();const auto result=session.TryAdvance(env);
        if(!result.completed)std::fprintf(stderr,"scheduled vehicles: %s\n",result.error.c_str());
        CHECK(result.completed&&result.phase==3&&result.growthEffects.tiles==1024&&!result.growthCallback);
        CHECK(snapshot()==growthScheduledVehiclesExpected[profile][1]);
        CHECK(session.State().buildingTileCounts[building]==saved&&session.RandomStreams().crt==1);
        CHECK((ferry?session.GrowthState()->vehicles.ferries:session.GrowthState()->vehicles.trains)==(profile==1?7:2));
    }
    return 0;
}

int SimulationMonthTests();
int main()
{
    if(SimulationMonthTests() || GrowthScheduledCallback(8) || GrowthScheduledCallback(7) || GrowthScheduledCallback(6) || GrowthScheduledCallback(5) || GrowthScheduledNested() || GrowthScheduledSpecial() || GrowthScheduledCallback(4) || GrowthScheduledCallback(3) || GrowthScheduledCallback(2) || GrowthScheduledCallback(true) || GrowthScheduledCallback() || GrowthScheduledVehicles() || GrowthScratchAcrossCallback() || GrowthTileEffects() || GrowthNestedRepair() || GrowthFrontendWithoutMetrics() || GrowthRemovalCallbacks() || GrowthScratchTransaction() || GrowthSessionContinuation() || GrowthRuntimeOwnership() || LoadAndPacing() || IndependentAndTransactional() || DemoLoad() || TrafficPhase() || Phase21Session() || Phase22Session() || Phase23Session() || Phase24Session() || FullAvailabilityOnLoad() || NeighbourNamesOnLoad() || Phase0Continuation() || Phase0CallbackEdges() || Phase0RemovalProtocol()) return 1;
    std::printf("simulation session ownership tests passed\n");return 0;
}
