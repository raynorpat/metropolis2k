#include "sim/MonthlyCallback.h"
#include "sim/Phase21.h"
#include "sim/SimulationState.h"
#include "sim/CityModel.h"
#include "sim/Random.h"
#include "sim/SimulationClock.h"
#include "data/CityFile.h"
#include <cstdio>
#include <memory>
#include <filesystem>
#include <string>

#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"FAIL monthly:%d: %s\n",__LINE__,#c);return 1;}}while(0)
namespace {
using namespace sc2k::sim;
MonthlyCallbackEnvironment Fixture(CityModel& city,SimulationState& s,unsigned c)
{
    MonthlyCallbackEnvironment e{3,0,1950,34,1};
    const auto pattern=c%8;
    for(unsigned i=0;i<16384;++i){city.xbld[i]=static_cast<std::uint8_t>((i*7+i/128+pattern)%14);city.xbit[i]=(i+pattern)%11==0?4:128;city.xzon[i]=pattern==7?7:0;++s.buildingTileCounts[city.xbld[i]];}
    s.buildingTileCounts[0xd7]=1;for(unsigned i=0;i<16;++i)s.census.sectorCounts[i]=static_cast<std::uint16_t>(0xffff+i);
    s.utilities.emplace();s.census.scanTotals={0,100,200,30,40,50,60,7};s.census.population=123;s.census.populationAccumulator=456;
    s.regionalDemand.previousSectorTotal=300;s.controls.difficulty=1;for(unsigned i=0;i<3;++i)s.accounts[i].rate=7;
    s.graphHistory[4][0]=s.graphHistory[5][0]=s.graphHistory[7][0]=50;s.support.native004B31F8=25;
    s.demographics.selectedSupportAverageA=80;s.demographics.selectedSupportAverageB=60;s.feedback.sectorMask=31;s.regionalDemand.controlB=3;
    s.controls.milestoneIndex=6;s.availability.years.fill(0);for(unsigned i=12;i<17;++i)s.availability.years[i]=2100;s.availability.years[12+c%5]=1984;
    s.availability.masks.fill(0xa5a5a5a5);s.availability.masks[5]=0;s.availability.additionalMask=0x5a5a;s.availability.unlockedGroupCount=0x6b6b;
    const unsigned p[]={6,5,4,3,2,1,0,0x8000,0x7fff};for(unsigned i=0;i<9;++i)s.messages.notices[i]={{static_cast<std::uint16_t>(i),static_cast<std::uint16_t>(p[i])},{static_cast<std::uint8_t>(50+i),0,1,2}};
    s.weather={17,129,254,3};s.treasury=-1234567;
    if(c>=64)switch((c-64)/8){
    case 0:e.playbackState=0xffffffff;break;
    case 1:e.liveSpeed=1;break;
    case 2:e.liveSpeed=-32768;break;
    case 3:e.liveSpeed=32767;break;
    case 4:e.season=-1;s.weather.condition=12;s.demographics.selectedSupportAverageA=0xffffffff;s.demographics.selectedSupportAverageB=0;s.graphHistory[4][0]=-1;s.graphHistory[5][0]=0;s.graphHistory[7][0]=127;break;
    case 5:e.baseYear=e.elapsedYears=-32768;s.availability.years.fill(-32768);s.controls.milestoneIndex=32768;s.availability.masks[5]=0x80000000;break;
    case 6:s.settings.policies=0xcd003;for(unsigned i=0;i<3;++i)s.accounts[i].rate=0;s.controls.difficulty=3;s.utilities->markedTransportTiles=s.native004B2FF0=65535;s.feedback.native004B20C4=0xffffffed;break;
    case 7:s.census.scanTotals.fill(0);s.census.population=0;s.census.populationAccumulator=0xffffffff;s.regionalDemand.previousSectorTotal=0;break;
    }
    return e;
}
AdvisoryInputs Inputs(unsigned c)
{
    if(c>=128)return AdvisoryInputs{NoticeInsertionInputs{OriginalNoticePriorities(),0,0},OriginalNoticeDecayRates()};
    NoticePriorities priorities{};NoticeDecayRates decays{};
    for(unsigned i=0;i<80;++i){priorities[i]=static_cast<std::int16_t>(int((i*3)%17)-8);decays[i]=static_cast<std::uint16_t>(i%7);}
    return AdvisoryInputs{NoticeInsertionInputs{priorities,c>=88&&c<96?1u:0u,c>=80&&c<88?1u:0u},decays};
}
unsigned Fingerprint(const CityModel& city,const SimulationState& s,const Random& r,const UnlockEffects& effects,unsigned h=2166136261u)
{
    const auto add=[&](unsigned v,unsigned n){while(n--){h=(h^(v&255))*16777619u;v>>=8;}};
    for(auto v:city.xbld)add(v,1);for(auto v:s.buildingTileCounts)add(v,2);for(auto v:s.census.sectorCounts)add(v,2);
    for(auto v:s.census.scanTotals)add(v,4);const auto period=s.census.period.value_or(CensusPeriod{});for(auto v:period.sectorUnits)add(v,4);
    for(auto v:{s.census.population,s.census.populationAccumulator,period.decrease,period.increase,s.regionalDemand.previousSectorTotal})add(v,4);
    for(unsigned i=0;i<3;++i)add(s.accounts[i].amount,4);for(auto v:s.census.demand)add(v,2);
    for(const auto& notice:s.messages.notices){for(auto v:notice.words)add(v,2);for(auto v:notice.bytes)add(v,1);}
    for(auto v:s.availability.years)add(v,2);for(auto v:s.availability.masks)add(v,4);add(s.availability.additionalMask,2);add(s.availability.unlockedGroupCount,2);
    for(auto v:{s.weather.supportA,s.weather.supportB,s.weather.supportC,s.weather.condition})add(v,1);add(r.State().crt,4);
    add(effects.presentation.menuRefreshCount,4);add(effects.presentation.markToolbarItem5,1);add(effects.index?*effects.index:65535u,2);return h;
}
int NativeCases()
{
#ifdef SC2K_DEMO_DIR
    // FNVs of direct complete00458959 captures; not chained component outputs.
    const unsigned expected[]={
        0x8561B827u,0x1B9BE93Cu,0x2971D211u,0xF28496BDu,0x609934B0u,0xD2F415AAu,0x9A9E5577u,0x2525A7D8u,
        0xB62E737Du,0xFC2CCE07u,0x908931D3u,0x116D7A48u,0xA2272ACFu,0x9C50783Cu,0xD98015CCu,0xFF0C3BC3u,
        0x7F73FEB4u,0xE3800BF2u,0xAF399A50u,0x055D1B59u,0xC877C1E9u,0x4CC2C7F6u,0xF2D8D2A4u,0x4D426CD6u,
        0x419C46AAu,0xC6FD681Eu,0xA525BB3Au,0x40080E1Au,0x9EE8F674u,0xD8972EFDu,0x8A7EE4CAu,0xCC567B64u,
        0x2B97B71Bu,0x52B5CCB3u,0xD15BE53Fu,0x2F553650u,0x3B53484Du,0xC8609B04u,0xA61E9C43u,0x83E04990u,
        0xB24B6989u,0x3944DEDFu,0x0E2E3AFBu,0xC8664925u,0x169C24BAu,0x907BA0F9u,0x186C5C2Eu,0xA382A247u,
        0x9A226EA8u,0x696F0F67u,0x4D1FEE14u,0xF818B44Bu,0x8900CF33u,0xF81930BBu,0x3294018Au,0x938AFAD9u,
        0xD30AC25Eu,0xA5069E66u,0x5BAE9CF4u,0x17C13488u,0xC0187FBAu,0x166AB394u,0x8AE83457u,0xC6F43CA1u,
        0x1002064Fu,0xB31C3280u,0x3D333FA0u,0x8AAC8D51u,0x5C2D03FDu,0xF5ECC689u,0x5162B4B1u,0x88C8C2BBu,
        0x679FE58Du,0xECE7C50Fu,0xC89E985Cu,0x678B9BD5u,0x1526AB29u,0x62A3A36Bu,0x6781FD3Au,0xE9D1E880u,
        0x4040B52Au,0xD8927D6Bu,0x3D5B65FDu,0xE5C0216Bu,0x0C4CF3A9u,0x0FA512C4u,0xCD996432u,0x7BDED5BFu,
        0xC71888BCu,0x0BAD1251u,0x2B05B735u,0x0C6CA292u,0x10B45BB3u,0x8C7FC2C9u,0x0AACBB98u,0x621123D7u,
        0x045EB767u,0xAE65D294u,0xAD02BA0Bu,0x49FBD160u,0x3E0FFF1Eu,0xB01C1D97u,0x65E1D858u,0xF7250424u,
        0xEC170FD0u,0x880A4C5Au,0x8F7227ABu,0x535E608Au,0x902DCED9u,0x5BFFEE73u,0x07210DA9u,0x78B2D437u,
        0xF3E5A93Au,0x9724C7C5u,0x30ACC57Du,0x10852F04u,0xD2F62483u,0xF5ACFA24u,0x2F6F97C0u,0xD08D7BAEu,
        0x32C7BEF4u,0x0DD635B0u,0x5A5C7D97u,0xAFDE1D9Bu,0x35D54684u,0x83A9715Du,0x94227097u,0xF3D358E7u };
    unsigned combined=2166136261u;
    for(unsigned c=0;c<128;++c){auto city=std::make_unique<CityModel>();auto s=std::make_unique<SimulationState>();const auto e=Fixture(*city,*s,c);const auto flags=city->xbit,zones=city->xzon;
        Random r({0x12345678,c,0x4567});UnlockEffects effects{777,{9,true}};std::string error;
        CHECK(UpdateMonthlyCallback(*city,*s,r,e,Inputs(c),effects,error));CHECK(error.empty());
        const auto actual=Fingerprint(*city,*s,r,effects);if(actual!=expected[c]){std::fprintf(stderr,"case%u: %08X != %08X\n",c,actual,expected[c]);return 1;}
        combined=Fingerprint(*city,*s,r,effects,combined);CHECK(city->xbit==flags);CHECK(city->xzon==zones);CHECK(s->treasury==-1234567);CHECK(r.State().game==0x12345678);CHECK(r.State().feedback==0x4567);
    }
    CHECK(combined==0x38c24b82u);
#else
    std::printf("SKIP: complete native monthly fixtures (original data unavailable)\n");
#endif
    return 0;
}
int Rollback()
{
    for(unsigned c:{0u,20u}){
        auto city=std::make_unique<CityModel>();auto s=std::make_unique<SimulationState>();auto e=Fixture(*city,*s,c);
        Random r({7,c,9});UnlockEffects effects{777,{9,true}};std::string error;
        // Weather rejects last. Native case0 made two tile writes; case20
        // also unlocked index12 and requested toolbar/menu presentation.
        e.season=4;const auto before=Fingerprint(*city,*s,r,effects);
        CHECK(!UpdateMonthlyCallback(*city,*s,r,e,Inputs(c),effects,error));CHECK(!error.empty());CHECK(Fingerprint(*city,*s,r,effects)==before);
#ifdef SC2K_DEMO_DIR
        CHECK(error.find("Weather")!=std::string::npos);
#endif
        CHECK(!s->census.period);CHECK(!s->availability.initialized);CHECK(s->treasury==-1234567);CHECK(r.State().game==7);CHECK(r.State().feedback==9);
    }
    return 0;
}
int DemoCases()
{
#ifdef SC2K_DEMO_DIR
    // Direct native callbacks on the saved demo inputs.
    const unsigned expected[]={0xC0AF3C5Du,0x0F26D1C6u,0x042C8572u,0x837735E4u,0xF52B3871u,0x87B7403Au,0x657008E7u,0x293263D2u};
    for(unsigned c=0;c<8;++c){
        auto loaded=std::make_unique<sc2k::data::CityFileResult>(sc2k::data::CityFile::Load(std::filesystem::path(SC2K_DEMO_DIR)/"DEMOCITY.SC2"));CHECK(loaded->ok);
        auto s=std::make_unique<SimulationState>();std::string error;CHECK(s->Load(loaded->city,error));HeartbeatRuntime heartbeat;SimulationClock clock(heartbeat);CHECK(clock.Load(loaded->city,error));
        // Explicit environment: no playback, supplied zero transport, and
        // controlled availability prefix. This does not claim a live snapshot.
        s->utilities.emplace();const auto mask5=s->availability.masks[5];s->availability.masks.fill(0xa5a5a5a5);s->availability.masks[5]=mask5;s->availability.additionalMask=0x5a5a;s->availability.unlockedGroupCount=0x6b6b;
        const auto word=[&](unsigned index){unsigned value=0;for(unsigned i=0;i<4;++i)value=(value<<8)|loaded->city.misc[index*4+i];return value;};
        const MonthlyCallbackEnvironment e{static_cast<std::int16_t>(word(1019)),0,static_cast<std::int16_t>(word(3)),static_cast<std::int16_t>(word(4)/300),static_cast<std::int16_t>(clock.Season())};
        Random r({7,c,9});UnlockEffects effects;CHECK(UpdateMonthlyCallback(loaded->city,*s,r,e,Inputs(128),effects,error));
        const auto actual=Fingerprint(loaded->city,*s,r,effects);if(actual!=expected[c]){std::fprintf(stderr,"demo%u: %08X != %08X\n",c,actual,expected[c]);return 1;}
    }
#endif
    return 0;
}
int SurvivingNoticeParameter()
{
#ifdef SC2K_DEMO_DIR
    auto city=std::make_unique<CityModel>();auto s=std::make_unique<SimulationState>();const auto e=Fixture(*city,*s,96);
    s->regionalDemand.controlA=0x5678;s->regionalDemand.controlB=0x1234;
    NoticePriorities priorities{};NoticeDecayRates decays{};for(unsigned i=0;i<80;++i){priorities[i]=static_cast<std::int16_t>(int((i*3)%17)-8);decays[i]=static_cast<std::uint16_t>(i%7);}priorities[7]=30000;
    Random r({7,96,9});UnlockEffects effects;std::string error;
    CHECK(UpdateMonthlyCallback(*city,*s,r,e,AdvisoryInputs{NoticeInsertionInputs{priorities,0,0},decays},effects,error));
    CHECK(s->messages.notices[0].words[0]==7);CHECK(s->messages.notices[0].bytes[0]==0x34);
    CHECK(Fingerprint(*city,*s,r,effects)==0xfd33b31bu);
#endif
    return 0;
}
Phase21Environment PhaseFixture(SimulationState& s,MonthlyCallbackEnvironment e,unsigned c)
{
    unsigned month=(c%3)*5;
    if(c<128){
        s.census.population=3330;
        if(c>=32){const unsigned months[]={0,6,11,0,6,0,11,0},years[]={35,35,35,0,0,40,40,40};month=months[c-32];e.elapsedYears=static_cast<std::int16_t>(years[c-32]);
            if(c==38){s.census.scanTotals.fill(0);s.census.population=0;}
            if(c==39){s.settings.policies=0x80760;s.demographics.selectedSupportAverageA=131;}}
        s.regionalDemand.quantityA=s.regionalDemand.quantityB=10000;s.regionalDemand.controlA=1;
        const unsigned a[]={10000,20000,0,5000001},b[]={3000,5000,98765,3500001};
        for(unsigned i=0;i<4;++i){s.regionalDemand.neighbours[i].quantityA=a[i];s.regionalDemand.neighbours[i].quantityB=b[i];}
        for(unsigned i=0;i<11;++i)s.industries[i]={static_cast<std::int16_t>(25+i*3),7,11+i*3};
        for(unsigned i=0;i<20;++i){const unsigned n=100+i*7;s.demographics.cohorts[i]={n,n*(50+i),n*(30+i*3)};}
        s.buildingTileCounts[0xd1]=s.buildingTileCounts[0xd6]=9;s.buildingTileCounts[0xd9]=16;
        s.accounts[7].rate=s.accounts[8].rate=s.accounts[9].rate=100;s.accounts[10].amount=1;s.accounts[11].amount=2;s.accounts[12].amount=3;
        s.statistics.pollution=1000;s.statistics.traffic=12345;s.statistics.landValue=500;s.statistics.crime=600;s.demographics.selectedPopulationPercent=0x12345678;
        for(unsigned i=0;i<16;++i)for(unsigned j=0;j<52;++j){const int n=i*10000+j*73+c*11;s.graphHistory[i][j]=j%2?n:-n;}
        s.graphHistory[4][0]=s.graphHistory[5][0]=s.graphHistory[7][0]=50;
    }
    s.graphMaxima.emplace();for(int i=0;i<16;++i)(*s.graphMaxima)[i]=i*1000-500;
    s.utilities->activeTiles=12;s.utilities->powerMetric=13;s.utilities->waterMetric=74;s.feedback.pollutionIndustryModifier=0x7ace;
    e.season=static_cast<std::int16_t>(((month+1)%12)/3);return {e,month};
}
unsigned PhaseFingerprint(const CityModel& city,const SimulationState& s,const Random& r,const UnlockEffects& effects)
{
    unsigned h=Fingerprint(city,s,r,effects);const auto add=[&](unsigned v,unsigned n){while(n--){h=(h^(v&255))*16777619u;v>>=8;}};
    add(s.regionalDemand.quantityA,4);add(s.regionalDemand.quantityB,4);add(s.regionalDemand.controlA,2);add(s.regionalDemand.controlB,2);
    for(const auto& n:s.regionalDemand.neighbours)add(n.quantityA,4);for(const auto& n:s.regionalDemand.neighbours)add(n.quantityB,4);
    for(const auto& i:s.industries)add(i.smoothedDemand,2);for(const auto& i:s.industries)add(i.taxRatePercent,2);for(const auto& i:s.industries)add(i.quantity,4);
    add(s.feedback.pollutionIndustryModifier,2);add(s.feedback.industryPeakModifier,2);
    for(const auto& c:s.demographics.cohorts)add(c.population,4);for(const auto& c:s.demographics.cohorts)add(c.supportTotalA,4);for(const auto& c:s.demographics.cohorts)add(c.supportTotalB,4);
    add(s.demographics.selectedPopulationPercent,4);add(s.demographics.selectedSupportAverageA,4);add(s.demographics.selectedSupportAverageB,4);add(r.State().feedback,4);
    for(const auto& row:s.graphHistory)for(auto v:row)add(v,4);for(auto v:s.graphMaxima.value_or(GraphSeriesValues{}))add(v,4);add(s.support.native004B31F8,4);return h;
}
unsigned PhaseInputFingerprint(const SimulationState& s,const Random& r,unsigned month)
{
    unsigned h=2166136261u;const auto add=[&](unsigned v,unsigned n){while(n--){h=(h^(v&255))*16777619u;v>>=8;}};
    add(s.regionalDemand.quantityA,4);add(s.regionalDemand.quantityB,4);add(s.regionalDemand.controlA,2);add(s.regionalDemand.controlB,2);
    for(const auto& n:s.regionalDemand.neighbours)add(n.quantityA,4);for(const auto& n:s.regionalDemand.neighbours)add(n.quantityB,4);
    for(const auto& i:s.industries)add(i.smoothedDemand,2);for(const auto& i:s.industries)add(i.taxRatePercent,2);for(const auto& i:s.industries)add(i.quantity,4);
    for(const auto& c:s.demographics.cohorts)add(c.population,4);for(const auto& c:s.demographics.cohorts)add(c.supportTotalA,4);for(const auto& c:s.demographics.cohorts)add(c.supportTotalB,4);
    add(s.demographics.selectedPopulationPercent,4);for(const auto& row:s.graphHistory)for(auto v:row)add(v,4);for(auto v:*s.graphMaxima)add(v,4);for(auto v:s.buildingTileCounts)add(v,2);
    for(auto v:{s.statistics.pollution,s.statistics.traffic,s.statistics.landValue,s.statistics.crime,s.utilities->powerMetric,s.utilities->waterMetric})add(v,4);add(s.utilities->activeTiles,2);
    for(unsigned i:{7u,8u,9u})add(s.accounts[i].rate,4);for(unsigned i:{10u,11u,12u})add(s.accounts[i].amount,4);
    add(s.feedback.pollutionIndustryModifier,2);add(r.State().feedback,4);add(month,2);return h;
}
int PhaseCases()
{
#ifdef SC2K_DEMO_DIR
    const unsigned inputExpected[]={
        0xB2FE9244u,0x9E14DC85u,0xACEFF1E6u,0xB2B88692u,0x6FA8487Cu,0x49BB1F1Fu,0x63531896u,0xAAD24788u,
        0xAD569232u,0x40116719u,0x948A25F3u,0xC3D95905u,0x5D1DA713u,0x30DDF85Eu,0x8FFE064Au,0x701576AEu,
        0xFDB63378u,0xF7EEF53Cu,0xD5497D86u,0x60E648F1u,0xF51E55ABu,0x98BD9F2Au,0x309F9FF0u,0x4103111Eu,
        0xD61E0E37u,0xF3849CFEu,0x99323538u,0x4AE74AE3u,0x459B98DBu,0xAF54FBC8u,0x50EF40AEu,0x87822EE5u,
        0x8A654C00u,0xE919330Au,0x32ACA995u,0x3F3DC558u,0x046BB20Bu,0x46EB32E7u,0x9F4F41EEu,0xA6E5F10Cu,
        0x72056F22u,0x72056F22u,0x72056F22u,0x72056F22u,0x72056F22u,0x72056F22u,0x72056F22u,0x72056F22u };
    const unsigned expected[]={
        0xA4194A8Bu,0xF861CB33u,0x54BDA817u,0x08F74E9Fu,0x6D7FF095u,0xBA10E460u,0xD15A7944u,0xBE195622u,
        0x0E2159A0u,0x38FAE6F4u,0x1EE081DAu,0x7853D517u,0x3A09B24Bu,0xAAB6A269u,0xB2F5E8B4u,0x5FB39C38u,
        0x84EA8803u,0x84BBA462u,0x9304586Du,0x8707F546u,0xED58AFDEu,0x88F9E3B8u,0xCFF676CFu,0x2620FCFAu,
        0xF83CA87Du,0xBC29ABF8u,0xEDBCE69Du,0x0D4A3528u,0x22391DF4u,0x2B3091E0u,0xBE5D996Du,0x35FA677Eu,
        0x3D475700u,0x27A41E71u,0x2D1AC0B3u,0x630FF3C8u,0x18EC7AC8u,0xBF8925F9u,0x2F5673B0u,0x593E4F46u,
        0xAC5300DCu,0x752A4CBDu,0x549C8DCAu,0x96490C34u,0x51B0D784u,0x6270389Bu,0x85067B10u,0x867EC67Au};
    for(unsigned i=0;i<48;++i){const unsigned c=i<40?i:128+i-40;auto city=std::make_unique<CityModel>();auto s=std::make_unique<SimulationState>();MonthlyCallbackEnvironment e{3,0,1950,34,1};std::string error;
        if(c<128)e=Fixture(*city,*s,c);
        else {auto loaded=std::make_unique<sc2k::data::CityFileResult>(sc2k::data::CityFile::Load(std::filesystem::path(SC2K_DEMO_DIR)/"DEMOCITY.SC2"));CHECK(loaded->ok);*city=std::move(loaded->city);CHECK(s->Load(*city,error));s->utilities.emplace();
            const auto mask5=s->availability.masks[5];s->availability.masks.fill(0xa5a5a5a5);s->availability.masks[5]=mask5;s->availability.additionalMask=0x5a5a;s->availability.unlockedGroupCount=0x6b6b;
            const auto word=[&](unsigned index){unsigned value=0;for(unsigned j=0;j<4;++j)value=(value<<8)|city->misc[index*4+j];return value;};
            const auto month=(word(4)/25)%12;e={static_cast<std::int16_t>(word(1019)),0,static_cast<std::int16_t>(word(3)),static_cast<std::int16_t>(word(4)/300),static_cast<std::int16_t>(((month+1)%12)/3)};}
        auto environment=PhaseFixture(*s,e,c);if(c>=128){HeartbeatRuntime heartbeat;SimulationClock clock(heartbeat);CHECK(clock.Load(*city,error));environment.month=clock.Month();environment.callback.season=static_cast<std::int16_t>(clock.Season());}
        Random r({7,c<128?c:c-128,0x4567});CHECK(PhaseInputFingerprint(*s,r,environment.month)==inputExpected[i]);UnlockEffects effects;CHECK(UpdatePhase21(*city,*s,r,environment,Inputs(c),effects,error));CHECK(error.empty());
        const auto actual=PhaseFingerprint(*city,*s,r,effects);if(actual!=expected[i]){std::fprintf(stderr,"phase%u: %08X != %08X\n",c,actual,expected[i]);return 1;}CHECK(r.State().game==7);
    }
#else
    std::printf("SKIP: original phase21 fixtures (original data unavailable)\n");
#endif
    return 0;
}
int PhaseRollback()
{
    auto city=std::make_unique<CityModel>();auto s=std::make_unique<SimulationState>();auto e=PhaseFixture(*s,Fixture(*city,*s,20),20);
    s->graphMaxima.reset();Random r({7,20,0x4567});UnlockEffects effects{777,{9,true}};std::string error;const auto before=PhaseFingerprint(*city,*s,r,effects);
    CHECK(!UpdatePhase21(*city,*s,r,e,Inputs(20),effects,error));CHECK(!error.empty());CHECK(PhaseFingerprint(*city,*s,r,effects)==before);
#ifdef SC2K_DEMO_DIR
    CHECK(error.find("History")!=std::string::npos);
#endif
    CHECK(!s->graphMaxima);CHECK(!s->census.period);CHECK(!s->availability.initialized);return 0;
}
}
int main(int argc,char** argv){if(argc==2&&std::string(argv[1])=="phase21")return PhaseCases()||PhaseRollback();return NativeCases()||Rollback()||DemoCases()||SurvivingNoticeParameter();}
