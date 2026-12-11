#include "sim/SimulationSession.h"
#include "sim/OriginalTables.h"
#include "data/CityFile.h"

#include <climits>
#include <cstdio>
#include <filesystem>
#include <memory>

#define CHECK(condition) do { if (!(condition)) { \
    std::fprintf(stderr,"FAIL session:%d: %s\n",__LINE__,#condition);return 1;} } while(0)

namespace {
using namespace sc2k::sim;
void Word(CityModel& city,unsigned index,std::uint32_t value)
{
    for(int byte=3;byte>=0;--byte) {city.misc[index*4+byte]=static_cast<std::uint8_t>(value);value>>=8;}
}
void Fixture(CityModel& city)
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
    auto city=std::make_unique<CityModel>();Fixture(*city);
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
    auto city=std::make_unique<CityModel>();Fixture(*city);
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
    auto city=std::make_unique<CityModel>();Fixture(*city);Word(*city,4,9618);city->xtrf->fill(255);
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
    auto city=std::make_unique<CityModel>();Fixture(*city);Word(*city,4,20);Word(*city,1019,3);Word(*city,22,1);Word(*city,8,6);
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
int FullAvailabilityOnLoad()
{
    SimulationInputs inputs({7,11,9},StatisticsScratch::Storage{});SimulationSession session;std::string error;
    if(!OriginalGraphMinima()){
        auto city=std::make_unique<CityModel>();Fixture(*city);AvailabilityRefreshEffects effects{77,true};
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
        auto city=std::make_unique<CityModel>();Fixture(*city);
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

int main()
{
    if(LoadAndPacing() || IndependentAndTransactional() || DemoLoad() || TrafficPhase() || Phase21Session() || FullAvailabilityOnLoad()) return 1;
    std::printf("simulation session ownership tests passed\n");return 0;
}
