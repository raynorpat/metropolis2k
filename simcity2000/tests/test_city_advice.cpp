#include "sim/CityAdvice.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include "city_advice_expected.h"
#include <cstdio>
#include <memory>
#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"FAIL city advice:%d: %s\n",__LINE__,#c);return 1;}}while(0)
using namespace sc2k::sim;
struct Inputs
{
    unsigned seed=7,disabled=0,suppressed=0;
    NoticePriorities priorities{};
    CityAdviceTables tables;
};
void Fixture(unsigned profile,SimulationState& s,Inputs& f)
{
    s.utilities.emplace();s.availability.initialized=true;s.census.population=10000;
    auto& c=s.buildingTileCounts;auto& a=s.accounts;a[10].amount=1000;
    for(unsigned id:{0xd1u,0xd2u,0xd3u,0xd6u})c[id]=9;
    for(unsigned i=0;i<15;++i)f.tables.resources[i]=0x4000+i;
    for(unsigned i=0;i<3;++i)f.tables.severeWeatherResources[i]=0x5000+i;
    for(unsigned i=0;i<80;++i)f.priorities[i]=static_cast<std::int16_t>(profile==126?0:static_cast<int>((i*7)%31)-15);
    for(unsigned i=0;i<9;++i)s.messages.notices[i]={{static_cast<std::uint16_t>(100+i),static_cast<std::uint16_t>((8-i)*3)},
        {static_cast<std::uint8_t>(50+i),0,1,2}};
    if(profile==1)s.utilities->powerMetric=99;
    else if(profile==2)a[10].amount=0;
    else if(profile==3)s.census.population=999;
    else if(profile==4)c[0xd2]=0;
    else if(profile==5)c[0xd3]=0;
    else if(profile==6)s.utilities->waterMetric=99;
    else if(profile==7)s.census.population=2999;
    else if(profile==8)c[0xd1]=0;
    else if(profile==9)c[0xd6]=0;
    else if(profile==10)s.census.population=7999;
    else if(profile==11||profile==12){a[2].amount=1000000;s.support.native004B20C0=profile==11?1:0;}
    else if(profile==13||profile==14){a[1].amount=1000000;s.availability.masks[8]=profile==13?2:0;}
    else if(profile>=15&&profile<=18){const unsigned seeds[]={3,1,0,4};a[0].amount=1000000;f.seed=seeds[profile-15];}
    else if(profile>=19&&profile<=21)s.weather.condition=static_cast<std::uint8_t>(profile-10);
    else if(profile>=22&&profile<=33){const unsigned populations[]={0,999,1000,2999,3000,7999,8000,19999,20000,24999,25000,0xffffffff};s.census.population=populations[profile-22];}
    else if(profile>=34&&profile<=39){const unsigned feedback[]={0x7fffffff,0x80000000,0xffffffff,11,12,13};s.feedback.native004B20C4=feedback[profile-34];}
    else if(profile>=40&&profile<=89){const unsigned ids[]={0xe9,0xed,0xd2,0xd8,0xd3,0xd1,0xd6,0xe0,0xdd,0xda};const std::int16_t values[]={-32768,-9,-1,8,32767};
        c[ids[(profile-40)/5]]=values[(profile-40)%5];}
    else if(profile>=90&&profile<=116){const unsigned family=(profile-90)/9,value=(profile-90)%9,ids[]={2,1,0},feedback[]={0,0x80000000,0x7fffffff};
        const std::int32_t amounts[]={-2147483647-1,2147483647,0};a[ids[family]].amount=amounts[value/3];s.feedback.native004B20C4=feedback[value%3];
        if(family>0){c[0xe0]=32767;s.native004B2FF0=65535;}
        if(family>1){c[0xdd]=c[0xde]=32767;s.utilities->markedTransportTiles=65535;}}
    else if(profile==117){c[0xe0]=-32768;s.native004B2FF0=65535;a[2].amount=1000000;}
    else if(profile==118){c[0xdd]=c[0xde]=-32768;s.utilities->markedTransportTiles=65535;}
    else if(profile==119||profile==120){a[1].amount=1000000;s.availability.masks[8]=profile==119?0xffffffff:0x80000000;}
    else if(profile==121){a[2].amount=1000000;s.support.native004B3FF8=0x80000000;}
    else if(profile==122)s.utilities->powerMetric=0xffffffff;
    else if(profile==123)s.utilities->waterMetric=0xffffffff;
    else if(profile==124||profile==125){a[0].amount=1000000;f.seed=3;(profile==124?f.disabled:f.suppressed)=0x80000000;}
    else if(profile==126){a[0].amount=1000000;f.seed=3;}
    else if(profile==127){s.weather.condition=10;f.tables=*OriginalCityAdviceTables();}
}
struct Hash
{
    unsigned value=2166136261u;
    void Add(unsigned bits,unsigned bytes){for(unsigned i=0;i<bytes;++i)value=(value^((bits>>(8*i))&255))*16777619u;}
    void Queue(const MessageHistory& messages){for(const auto& r:messages.notices){for(auto w:r.words)Add(w,2);for(auto b:r.bytes)Add(b,1);}}
};
unsigned InputHash(const SimulationState& s,const Inputs& f)
{
    Hash h;h.Add(s.weather.condition,1);
    for(auto v:{s.utilities->powerMetric,s.utilities->waterMetric,s.census.population,s.feedback.native004B20C4})h.Add(v,4);
    h.Add(s.native004B2FF0,2);h.Add(s.utilities->markedTransportTiles,2);
    for(auto v:{s.support.native004B20C0,s.support.native004B3FF8,s.availability.masks[8],f.seed,f.disabled,f.suppressed})h.Add(v,4);
    for(auto c:s.buildingTileCounts)h.Add(static_cast<unsigned>(c),2);for(const auto& a:s.accounts)h.Add(static_cast<unsigned>(a.amount),4);
    for(auto id:f.tables.resources)h.Add(id,4);for(auto id:f.tables.severeWeatherResources)h.Add(id,4);
    for(auto p:f.priorities)h.Add(static_cast<unsigned>(p),2);h.Queue(s.messages);return h.value;
}
unsigned OutputHash(const SimulationState& s,RandomState random,const CityAdviceEffects& effects)
{
    Hash h;h.Add(random.crt,4);h.Add(effects.crtDraws,4);h.Add(static_cast<unsigned>(effects.code),2);
    h.Add(effects.statusResource.has_value(),1);h.Add(effects.statusResource.value_or(0),4);h.Queue(s.messages);return h.value;
}
int main()
{
    const auto original=OriginalCityAdviceTables();
#ifdef SC2K_DEMO_DIR
    CHECK(original);const unsigned count=128;
#else
    CHECK(!original);const unsigned count=127;
#endif
    for(unsigned profile=0;profile<count;++profile){
        auto state=std::make_unique<SimulationState>();Inputs f;Fixture(profile,*state,f);
        CHECK(InputHash(*state,f)==kCityAdviceFingerprints[profile][0]);
        Random random({7,f.seed,9});CityAdviceEffects effects;std::string error;
        CHECK(UpdateCityAdvice(*state,random,f.tables,NoticeInsertionInputs{f.priorities,f.disabled,f.suppressed},effects,error));
        CHECK(error.empty()&&OutputHash(*state,random.State(),effects)==kCityAdviceFingerprints[profile][1]);
        CHECK(random.State().game==7&&random.State().feedback==9);
    }
    auto state=std::make_unique<SimulationState>();state->utilities.emplace();state->utilities->powerMetric=99;
    CityAdviceTables tables;for(unsigned i=0;i<15;++i)tables.resources[i]=0x4000+i;
    for(unsigned i=0;i<3;++i)tables.severeWeatherResources[i]=0x5000+i;
    NoticePriorities priorities{};NoticeInsertionInputs notices{priorities,0,0};
    Random random({7,11,9});CityAdviceEffects effects;std::string error;
    CHECK(UpdateCityAdvice(*state,random,tables,notices,effects,error));
    CHECK(effects.code==0&&effects.statusResource==0x4000&&effects.crtDraws==0);
    CHECK(state->messages.notices[0].words[0]==46);
    // A late missing priority table must roll back the random choice as well.
    state=std::make_unique<SimulationState>();Inputs f;Fixture(15,*state,f);random=Random({7,f.seed,9});effects={77,12345,9};
    const auto before=OutputHash(*state,random.State(),effects);
    CHECK(!UpdateCityAdvice(*state,random,f.tables,NoticeInsertionInputs{std::nullopt,0,0},effects,error));
    CHECK(!error.empty()&&OutputHash(*state,random.State(),effects)==before);
    CHECK(!UpdateCityAdvice(*state,random,std::nullopt,NoticeInsertionInputs{f.priorities,0,0},effects,error));
    CHECK(OutputHash(*state,random.State(),effects)==before);
    CHECK(UpdateCityAdvice(*state,random,f.tables,NoticeInsertionInputs{std::nullopt,0,0x80000000},effects,error));
    CHECK(effects.code==9&&effects.crtDraws==1);
    state=std::make_unique<SimulationState>();Inputs clear;Fixture(0,*state,clear);random=Random({7,11,9});
    CHECK(UpdateCityAdvice(*state,random,std::nullopt,NoticeInsertionInputs{std::nullopt,0,0},effects,error));
    CHECK(effects.code==-1&&!effects.statusResource&&random.State().crt==11);
    state->weather.condition=9;state->utilities.reset();
    CHECK(UpdateCityAdvice(*state,random,clear.tables,NoticeInsertionInputs{std::nullopt,0,0},effects,error));
    CHECK(effects.code==-2&&effects.statusResource==0x5000);
    const auto severe=OutputHash(*state,random.State(),effects);state->weather.condition=12;
    CHECK(!UpdateCityAdvice(*state,random,clear.tables,notices,effects,error));CHECK(OutputHash(*state,random.State(),effects)==severe);
    state->weather.condition=0;CHECK(!UpdateCityAdvice(*state,random,clear.tables,notices,effects,error));
    state=std::make_unique<SimulationState>();Inputs road;Fixture(13,*state,road);state->availability.initialized=false;
    CHECK(!UpdateCityAdvice(*state,random,road.tables,notices,effects,error));
    return 0;
}
