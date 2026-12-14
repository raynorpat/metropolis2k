#include "sim/AnnualMicro.h"
#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include "annual_micro_expected.h"
#include <cstdio>
#include <memory>
#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"FAIL annual micro:%d profile%u: %s\n",__LINE__,profile,#c);return 1;}}while(0)
using namespace sc2k::sim;
void Record(CityModel& c,unsigned slot,unsigned kind,unsigned age,unsigned a,unsigned b,unsigned d)
{
    auto* p=c.xmic->data()+slot*8;p[0]=static_cast<std::uint8_t>(kind);p[1]=static_cast<std::uint8_t>(age);
    for(auto v:{a,b,d}){p[2]=static_cast<std::uint8_t>(v>>8);p[3]=static_cast<std::uint8_t>(v);p+=2;}
}
struct Inputs{AnnualMicroRuntime runtime{123,"USA"};unsigned disabled=0,suppressed=0;RandomState seeds{7,1,9};};
void Fixture(unsigned profile,CityModel& c,SimulationState& s,Inputs& f)
{
    c.xmic.emplace();c.xtxt.emplace();s.utilities.emplace();
    for(unsigned id=0xc6;id<0xff;++id)s.buildingTileCounts[id]=16;
    for(unsigned id:{0xd1u,0xd2u,0xd3u,0xd6u})s.buildingTileCounts[id]=9;
    Record(c,0,0xff,0xfe,0x2301,0x6745,0xab89); // Native slot0 bytes ff fe 01 23 45 67 89 ab.
    const unsigned kinds[]={0xc6,0xc7,0xc8,0xc9,0xca,0xcb,0xcc,0xcd,0xce,0xcf,0xd0,0xd1,0xd2,0xd3,0xd4,0xd5,0xd6,0xd7,0xd8,0xd9,0xda,0xdb,0xe9,0xec,0xed,0xf3,0xf4,0xf5,0xf8,0xfa,0xfb,0xfc,0xfd,0xfe,0xff,0,1};
    for(unsigned slot=1;slot<(profile<8?150u:2u);++slot)Record(c,slot,kinds[profile<8?(slot-1)%37:(profile-8)%37],12,600,400,3);
    for(auto& a:s.accounts)a.rate=80;
    s.census.population=100000;s.feedback.native004B20C4=12345;s.statistics.crime=100000;
    s.policeStrengthModifier=1;s.feedback.native004B3030=1200;s.utilities->powerMetric=88;s.utilities->waterMetric=77;
    s.utilities->native004B11A0=0x12345;s.utilities->native004B11A4=0x23456;s.utilities->native004B1200=0x34567;
    for(unsigned i=0;i<20;++i)s.demographics.cohorts[i].population=1000+i*33;
    f.seeds.crt=profile+1;s.treasury=1000000;f.runtime.locale=profile&1?"AUS":"USA";
    if(profile>=45&&profile<82){const int v[]={-32768,-1,0,1,8,9,15,16,32767};s.buildingTileCounts.fill(static_cast<std::int16_t>(v[profile%9]));}
    if(profile>=82&&profile<119){const int v[]={(-2147483647-1),-100,-1,0,1,50,100,101,2147483647};for(auto& a:s.accounts)a.rate=v[profile%9];}
    if(profile>=119&&profile<156){const unsigned pop[]={0,1,0x7fffffff,0x80000000,0xffffffff},raw[]={0,0x7fffffff,0x80000000,0xffffffff};const int mod[]={-32768,-1,0,5,32767};
        s.census.population=pop[profile%5];s.feedback.native004B20C4=raw[profile%4];s.statistics.crime=raw[profile%4];s.policeStrengthModifier=static_cast<std::int16_t>(mod[profile%5]);s.feedback.native004B3030=65535;}
    const auto clear=[&](){std::fill(c.xmic->begin()+8,c.xmic->end(),0);};
    if(profile>=156){clear();
        if(profile<164){const unsigned age[]={47,48,49,50,51,255,50,50};Record(c,1,0xc9,age[profile-156],1,2,3);s.settings.eventSuppression=profile<162?0:1;s.treasury=profile==162?0:2147483647;}
        else if(profile<172){const unsigned a[]={0,100,10000,65535},crime[]={0,90,10000,65535};const int rate[]={0,90,100,2147483647};Record(c,1,0xd8,12,a[profile%4],400,3);s.feedback.native004B3030=static_cast<std::uint16_t>(crime[profile%4]);s.accounts[5].rate=rate[profile%4];}
        else if(profile<180){const unsigned n[]={0,1,32768,65535};Record(c,1,0xf3,255,100,200,n[profile%4]);}
        else{for(unsigned slot=1;slot<150;++slot)Record(c,slot,0xfe,255,65000,profile<186?45000:65000,3);s.buildingTileCounts[0xfe]=4816;for(auto& a:s.accounts)a.rate=0;}
    }
    if(profile==4||profile==5)f.disabled=0x80000000;
    if(profile==6||profile==7)f.suppressed=0x80000000;
    if(profile>=192&&profile<200){clear();
        if(profile<196){const int rate[]={110,109,111,120};Record(c,1,0xd8,12,12134,400,3);s.feedback.native004B3030=0;s.accounts[5].rate=rate[profile-192];}
        else{for(unsigned slot=1;slot<150;++slot)Record(c,slot,0xd2,12,600,400,3);s.statistics.crime=0xffffffff;s.policeStrengthModifier=32767;const int n[]={1,9,32767,-32768};s.buildingTileCounts[0xd2]=static_cast<std::int16_t>(n[profile-196]);}
    }
    if(profile>=200){clear();Record(c,1,0xc9,48,1,2,3);s.settings.newspaperExtra=0x80000000;f.disabled=profile==201?1:0;f.suppressed=profile==202?1:0;}
    if(profile==159||profile==160||profile==162||profile==163)(*c.xtxt)[2*128+3]=0x34;
    if(profile>=180)(*c.xtxt)[2*128+3]=0xfe;
    for(unsigned i=0;i<9;++i)s.messages.notices[i]={{static_cast<std::uint16_t>(100+i),static_cast<std::uint16_t>((8-i)*3)},{static_cast<std::uint8_t>(50+i),0,1,2}};
}
struct Hash
{
    unsigned value=2166136261u;
    void Add(unsigned v,unsigned n=4){for(unsigned i=0;i<n;++i)value=(value^((v>>(8*i))&255))*16777619u;}
    void Queue(const MessageHistory& m){for(const auto& r:m.notices){for(auto v:r.words)Add(v,2);for(auto v:r.bytes)Add(v,1);}}
    void Micro(const CityModel& c){for(unsigned slot=0;slot<150;++slot){const auto* p=c.xmic->data()+slot*8;Add(p[0],1);Add(p[1],1);for(unsigned j=2;j<8;j+=2){Add(p[j+1],1);Add(p[j],1);}}}
};
unsigned InputHash(const CityModel& c,const SimulationState& s,const Inputs& f,const NoticePriorities& priorities)
{
    Hash h;for(auto v:s.buildingTileCounts)h.Add(v,2);h.Micro(c);for(const auto& a:s.accounts)h.Add(a.rate);for(const auto& a:s.demographics.cohorts)h.Add(a.population);
    const auto g=[&](unsigned address,unsigned value,unsigned n=4){h.Add(address);h.Add(value);h.Add(n);};
    g(0x4b30c8,0x3000000);g(0x4b50cc,0x3010000);g(0x4b3fec,0x3020000);g(0x4b20b4,0x3030000);g(0x4b2dc0,0x3040000);g(0x4b621c,0x3050000);g(0x4b6ba4,0x3070000);g(0x4d403c,0);
    g(0x4b3674,s.census.population);g(0x4b20c4,s.feedback.native004B20C4);g(0x4b4054,s.statistics.crime);g(0x4b2ddc,s.policeStrengthModifier,2);g(0x4b3030,s.feedback.native004B3030,2);
    g(0x4b3650,s.utilities->powerMetric);g(0x4b50b8,s.utilities->waterMetric);g(0x4b11a0,s.utilities->native004B11A0);g(0x4b11a4,s.utilities->native004B11A4);g(0x4b1200,s.utilities->native004B1200);
    g(0x4b3044,s.treasury);g(0x4b50d4,s.settings.eventSuppression);g(0x4b31d8,0);g(0x4d1794,f.runtime.native004D1794,2);g(0x4b6b74,f.disabled);g(0x4b3914,f.suppressed);g(0x4b50bc,s.settings.newspaperExtra);
    g(0x4b6780,f.seeds.game);g(0x4b677c,f.seeds.feedback);g(0x2001014,f.seeds.crt);g(0x4ce6f4,0xdeadbeef);
    h.Queue(s.messages);for(auto v:priorities)h.Add(v,2);for(auto v:f.runtime.locale)h.Add(static_cast<unsigned char>(v),1);h.Add(0,1);for(auto v:*c.xtxt)h.Add(v,1);return h.value;
}
unsigned OutputHash(const CityModel& c,const SimulationState& s,RandomState random,const AnnualMicroRuntime& runtime,const AnnualMicroEffects& effects)
{
    Hash h;h.Micro(c);h.Queue(s.messages);
    for(auto v:{random.game,unsigned(random.feedback),random.crt,s.feedback.native004B20C4,s.utilities->native004B11A0,s.utilities->native004B11A4,s.utilities->native004B1200,static_cast<unsigned>(s.treasury)})h.Add(v);
    h.Add(s.policeStrengthModifier,2);h.Add(s.feedback.native004B3030,2);for(auto v:effects.draws)h.Add(v);h.Add(static_cast<unsigned>(effects.notices.size()));
    for(const auto& n:effects.notices){h.Add(n.id);h.Add(n.parameter);}for(auto v:runtime.locale)h.Add(static_cast<unsigned char>(v),1);h.Add(0,1);return h.value;
}
int main()
{
    const auto costs=OriginalPlantRenewalCosts();NoticePriorities priorities;for(unsigned i=0;i<80;++i)priorities[i]=static_cast<std::int16_t>(int((i*7)%31)-15);
    {const unsigned profile=203;CHECK(costs.has_value()==OriginalGraphMinima().has_value());
        if(costs){Hash h;for(auto v:*costs)h.Add(v);CHECK(h.value==0x3ac9d114u);}}
    for(unsigned profile=0;profile<203;++profile){
        auto city=std::make_unique<CityModel>();auto state=std::make_unique<SimulationState>();Inputs f;Fixture(profile,*city,*state,f);
        CHECK(InputHash(*city,*state,f,priorities)==annualMicroExpected[profile][0]);
        Random random(f.seeds);AnnualMicroEffects effects;effects.draws={999,888,777};const auto old=OutputHash(*city,*state,random.State(),f.runtime,effects);
        std::string error;const bool ok=UpdateAnnualMicro(*city,*state,random,f.runtime,costs,NoticeInsertionInputs{priorities,f.disabled,f.suppressed},effects,error);
        const bool expected=annualMicroExpected[profile][2]==0&&(profile!=163||costs.has_value());
        if(ok!=expected)std::fprintf(stderr,"profile%u error: %s\n",profile,error.c_str());CHECK(ok==expected);
        if(ok)CHECK(OutputHash(*city,*state,random.State(),f.runtime,effects)==annualMicroExpected[profile][1]);
        else{CHECK(!error.empty());CHECK(OutputHash(*city,*state,random.State(),f.runtime,effects)==old);
            const char* kinds[]={"costs","plant removal","mass removal","division fault","extra-newspaper"};
            const unsigned reason=!costs&&(profile==162||profile==163)?0:annualMicroExpected[profile][2];
            CHECK(error.find(kinds[reason])!=std::string::npos);}
    }
    unsigned profile=0;auto city=std::make_unique<CityModel>();auto state=std::make_unique<SimulationState>();Inputs f;Fixture(profile,*city,*state,f);
    state->accounts[8].rate=0; // Reached D6 funding warning after earlier record/RNG changes.
    Random random(f.seeds);AnnualMicroEffects effects;effects.draws={999,888,777};std::string error;
    auto old=OutputHash(*city,*state,random.State(),f.runtime,effects);
    CHECK(!UpdateAnnualMicro(*city,*state,random,f.runtime,costs,NoticeInsertionInputs{std::nullopt,0,0},effects,error));
    CHECK(OutputHash(*city,*state,random.State(),f.runtime,effects)==old);
    f.runtime.locale="USA\xc0";old=OutputHash(*city,*state,random.State(),f.runtime,effects);
    CHECK(!UpdateAnnualMicro(*city,*state,random,f.runtime,costs,NoticeInsertionInputs{priorities,0,0},effects,error));
    CHECK(error.find("non-ASCII")!=std::string::npos&&OutputHash(*city,*state,random.State(),f.runtime,effects)==old);
    profile=163;city=std::make_unique<CityModel>();state=std::make_unique<SimulationState>();f=Inputs{};Fixture(profile,*city,*state,f);random=Random(f.seeds);
    old=OutputHash(*city,*state,random.State(),f.runtime,effects);
    CHECK(!UpdateAnnualMicro(*city,*state,random,f.runtime,std::nullopt,NoticeInsertionInputs{priorities,0,0},effects,error));
    CHECK(error.find("costs")!=std::string::npos&&OutputHash(*city,*state,random.State(),f.runtime,effects)==old);
    profile=158;city=std::make_unique<CityModel>();state=std::make_unique<SimulationState>();f=Inputs{};Fixture(profile,*city,*state,f);random=Random(f.seeds);city->xtxt.reset();
    CHECK(UpdateAnnualMicro(*city,*state,random,f.runtime,std::nullopt,NoticeInsertionInputs{priorities,0,0},effects,error));
    CHECK(OutputHash(*city,*state,random.State(),f.runtime,effects)==annualMicroExpected[profile][1]); // Age50 needs neither lookup nor renewal costs.
    return 0;
}
