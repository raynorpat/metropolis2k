#include "sim/Demand.h"
#include "sim/SimulationState.h"
#include <climits>
#include <cfenv>
#include <cstdio>
#include <memory>
#include <string>

#define CHECK(c) do {if(!(c)){std::fprintf(stderr,"FAIL demand:%d: %s\n",__LINE__,#c);return 1;}}while(0)
namespace {
using namespace sc2k::sim;
void Fixture(SimulationState& s,unsigned v)
{
    s.utilities.emplace();s.census.scanTotals={0,100,200,30,40,50,60,7};
    s.census.population=123;s.census.populationAccumulator=456;
    s.regionalDemand.previousSectorTotal=300;s.controls.difficulty=1;
    for(unsigned i=0;i<3;++i)s.accounts[i].rate=7;
    if(v==1){s.census.scanTotals.fill(0);s.regionalDemand.previousSectorTotal=0;}
    else if(v==2 || v==3)s.controls.difficulty=static_cast<std::uint16_t>(v);
    else if(v>=4 && v<=26)for(unsigned i=0;i<3;++i)s.accounts[i].rate=v-4;
    else if(v>=27 && v<=34){const unsigned p[]={2,0x4000,1,0x1000,0x8000,0x40000,0x2000,0x80000};s.settings.policies=p[v-27];}
    else if(v==35){s.settings.policies=0xcd003;for(unsigned i=0;i<3;++i)s.accounts[i].rate=0;}
    else if(v==36)s.census.demand={32767,-32768,2000};
    else if(v==37)s.feedback.native004B20C4=0xffffffed;
    else if(v==38)s.regionalDemand.previousSectorTotal=0x80000000;
    else if(v==39)s.census.scanTotals={0,0x80000000,0,0xffffffff,0xffffffff,0xffffffff,0xffffffff,1};
    else if(v==40)s.feedback.industryPeakModifier=-32768;
    else if(v==41)s.feedback.industryPeakModifier=32767;
    else if(v==42 || v==43){
        for(unsigned tile:{0xd5u,0xd7u,0xdau,0xf8u,0xddu,0xdeu,0xe0u})s.buildingTileCounts[tile]=v==42?32767:-32768;
        if(v==42)s.utilities->markedTransportTiles=s.native004B2FF0=65535;
    }
    else if(v==44){s.accounts[0].rate=-1;s.accounts[1].rate=INT_MIN;s.accounts[2].rate=0;s.settings.policies=0xc0003;}
    else if(v>=45 && v<=47){s.census.scanTotals[1+(v-45)*2]=0xffffffff;s.census.scanTotals[2+(v-45)*2]=0;s.census.demand={123,-456,789};}
    else if(v==48){s.census.scanTotals={0,0xffffffff,0,0,0,0,0,0};s.regionalDemand.previousSectorTotal=0;s.census.demand={123,-456,789};}
    else if(v==49){for(unsigned i=0;i<3;++i)s.accounts[i].rate=INT_MAX;s.settings.policies=0x80003;}
    else if(v>=50 && v<550){s.census.scanTotals={0,v-49,0,1,0,0,0,0};s.regionalDemand.previousSectorTotal=0;}
}
unsigned Fingerprint(const SimulationState& s,unsigned h=2166136261u)
{
    const auto add=[&](unsigned v,unsigned bytes){while(bytes--){h=(h^(v&255u))*16777619u;v>>=8;}};
    for(auto v:s.census.scanTotals)add(v,4);
    const auto period=s.census.period.value_or(CensusPeriod{});
    for(auto v:period.sectorUnits)add(v,4);
    for(auto v:{s.census.population,s.census.populationAccumulator,period.decrease,period.increase,s.regionalDemand.previousSectorTotal})add(v,4);
    for(unsigned i=0;i<3;++i)add(static_cast<unsigned>(s.accounts[i].amount),4);
    for(auto v:s.census.demand)add(static_cast<unsigned>(v),2);
    return h;
}
int NativeCases()
{
#ifdef SC2K_DEMO_DIR
    const unsigned expected[]={
        0x8ab91717u,0x439983ecu,0x16318bdcu,0xdf8c7d48u,0x4baf719cu,0x04df89e7u,0xa0ccffbfu,0x5c7ac5ebu,0x70ecd89eu,0x1232c0cdu,
        0x48064f7eu,0x8ab91717u,0x9f906160u,0xc4ba8ecau,0x44664b0du,0x7eca087bu,0x1f02c991u,0xad4d2e64u,0x127e6183u,0x0efeed5eu,
        0xcfabfa9cu,0xb7a3592au,0x92c7369du,0x30aa5b44u,0x8d834d22u,0x5e2ccd6cu,0xe3e369ceu,0xd707bac2u,0xa1a898d4u,0x0c2dafcau,
        0x832756b0u,0x832756b0u,0x832756b0u,0x38a2cfb2u,0xa11eb1e8u,0x5ec6bbc7u,0x205630beu,0x1ae4fc6eu,0xf8b58e7du,0x4b2a036fu,
        0xae0fe8e2u,0xe44f523au,0x8ab91717u,0x104d17d2u,0x5ec6bbc7u,0x4503abf5u,0xb3f12616u,0x8544cb5bu,0x9592ec1bu,0x4baf719cu};
    for(unsigned i=0;i<50;++i){
        auto s=std::make_unique<SimulationState>();Fixture(*s,i);s->treasury=-999;
        std::string error;CHECK(FinalizeCensusAndDemand(*s,error));CHECK(error.empty());
        if(Fingerprint(*s)!=expected[i]){std::fprintf(stderr,"native case%u: %08X != %08X\n",i,Fingerprint(*s),expected[i]);return 1;}
        CHECK(s->treasury==-999);CHECK(s->accounts[3].amount==0);
    }
    unsigned sweep=2166136261u;
    for(unsigned i=50;i<550;++i){
        auto s=std::make_unique<SimulationState>();Fixture(*s,i);
        std::string error;CHECK(FinalizeCensusAndDemand(*s,error));
        sweep=Fingerprint(*s,sweep);
        if(i==51)CHECK(s->census.demand[0]==-400); // Original037F instead yields-399.
    }
    CHECK(sweep==0xcb864d80u); // All41,000 original output bytes, CW027F.
#else
    std::printf("SKIP: original demand fixtures (original data unavailable)\n");
#endif
    return 0;
}
int Rejection()
{
    auto s=std::make_unique<SimulationState>();Fixture(*s,0);
    s->census.period=CensusPeriod{{7,8,9},123,456};
    const auto before=Fingerprint(*s);std::string error;
    s->utilities.reset();CHECK(!FinalizeCensusAndDemand(*s,error));CHECK(!error.empty());CHECK(Fingerprint(*s)==before);
    s->utilities.emplace();
#ifdef SC2K_DEMO_DIR
    for(auto difficulty:{4u,65535u}){
        s->controls.difficulty=static_cast<std::uint16_t>(difficulty);
        CHECK(!FinalizeCensusAndDemand(*s,error));CHECK(!error.empty());CHECK(Fingerprint(*s)==before);
    }
    s->controls.difficulty=1;
    // Late invalid lookup must not publish earlier sectors or finalize census.
    for(auto rate:{23,INT_MAX}){
        s->accounts[2].rate=rate;
        CHECK(!FinalizeCensusAndDemand(*s,error));CHECK(!error.empty());CHECK(Fingerprint(*s)==before);
        CHECK(s->accounts[2].rate==rate);
    }
    s->accounts[2].rate=7;
    const auto rounding=std::fegetround();
    CHECK(std::fesetround(FE_DOWNWARD)==0);
    const auto accepted=FinalizeCensusAndDemand(*s,error);
    CHECK(std::fesetround(rounding)==0);
    CHECK(!accepted);CHECK(!error.empty());CHECK(Fingerprint(*s)==before);
#else
    CHECK(!FinalizeCensusAndDemand(*s,error));CHECK(!error.empty());CHECK(Fingerprint(*s)==before);
#endif
    return 0;
}
}
int main(){if(NativeCases() || Rejection())return 1;std::printf("demand tests passed\n");return 0;}
