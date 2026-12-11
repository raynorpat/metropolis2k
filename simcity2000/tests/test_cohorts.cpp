#include "sim/Cohorts.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include <cfenv>
#include <climits>
#include <cstdio>
#include <memory>
#include <string>

#define CHECK(c) do {if(!(c)){std::fprintf(stderr,"FAIL cohorts:%d: %s\n",__LINE__,#c);return 1;}}while(0)
namespace {
using namespace sc2k::sim;
unsigned Fixture(SimulationState& s,unsigned c)
{
    auto& d=s.demographics;auto& census=s.census;census.period.emplace();
    auto& p=*census.period;census.population=3330;census.scanTotals[7]=7;
    for(unsigned i=0;i<20;++i){const auto n=100+i*7;d.cohorts[i]={n,n*(50+i),n*(30+i*3)};}
    s.buildingTileCounts[0xd1]=9;s.buildingTileCounts[0xd6]=9;s.buildingTileCounts[0xd9]=16;
    s.accounts[7].rate=s.accounts[8].rate=s.accounts[9].rate=100;s.accounts[0].amount=1000;
    s.statistics.pollution=1000;d.selectedPopulationPercent=0x12345678;d.selectedSupportAverageB=80;d.selectedSupportAverageA=0x87654321;
    s.treasury=-99;unsigned seed=1;
    if(c==1)census.population=0;
    else if(c==2){d.cohorts={};census.population=1;}
    else if(c>=3&&c<=6){const unsigned slots[]={0,19,4,10};d.cohorts={};d.cohorts[slots[c-3]]={600,30000,36000};census.population=600;}
    else if(c==7)for(auto& cohort:d.cohorts)cohort.supportTotalB=0;
    else if(c==8)for(auto& cohort:d.cohorts)cohort.supportTotalB=cohort.population*200;
    else if(c==9)for(auto& cohort:d.cohorts)cohort.supportTotalA=0;
    else if(c>=10&&c<=15){const unsigned values[]={0x100,0x200,0x400,0x20,0x40,0x760};s.settings.policies=values[c-10];}
    else if(c>=16&&c<=21){const unsigned values[]={0,1,10000,100000,0x80000000u,0xffffffffu};s.statistics.pollution=values[c-16];}
    else if(c>=22&&c<=26){const unsigned values[]={1,10,100,1000,0xffffffffu};p.increase=values[c-22];}
    else if(c>=27&&c<=31){const unsigned values[]={1,10,100,500,1000};p.decrease=values[c-27];}
    else if(c==32)p.increase=p.decrease=100;
    else if(c==33){p.increase=500;p.decrease=100;}
    else if(c==34){p.increase=100;p.decrease=500;}
    else if(c>=35&&c<=42)seed=c-35;
    else if(c>=43&&c<=46){const unsigned values[]={1,59,60,61};const auto n=values[c-43];for(auto& cohort:d.cohorts)cohort={n,n*17,n*65};census.population=n*20;}
    else if(c==47)s.buildingTileCounts[0xd1]=s.buildingTileCounts[0xd6]=s.buildingTileCounts[0xd9]=0;
    else if(c==48)s.accounts[7].rate=s.accounts[8].rate=s.accounts[9].rate=0;
    else if(c==49){s.buildingTileCounts[0xd1]=s.buildingTileCounts[0xd6]=-9;s.buildingTileCounts[0xd9]=-16;s.accounts[7].rate=s.accounts[8].rate=s.accounts[9].rate=-100;}
    else if(c==50){s.buildingTileCounts[0xd1]=s.buildingTileCounts[0xd9]=-32768;s.buildingTileCounts[0xd6]=32767;}
    else if(c==51){s.accounts[7].rate=INT_MIN;s.accounts[8].rate=INT_MAX;s.accounts[9].rate=-1;}
    else if(c==52){s.settings.policies=0x40;s.accounts[0].amount=INT_MIN;}
    else if(c==53){s.settings.policies=0x760;s.accounts[0].amount=INT_MAX;s.accounts[7].rate=s.accounts[8].rate=s.accounts[9].rate=INT_MAX;}
    else if(c==54)for(auto& cohort:d.cohorts)cohort.supportTotalA=0xffffffffu;
    else if(c==55)for(auto& cohort:d.cohorts)cohort.supportTotalB=0xffffffffu;
    else if(c==56)p.increase=p.decrease=0xffffffffu;
    else if(c==57){census.population=0;s.settings.policies=0xffffffffu;p.increase=0x12345678;p.decrease=0x87654321;}
    else if(c==58){census.population=0xffffffffu;census.scanTotals[7]=0;}
    else if(c==59){census.population=0xffffffffu;census.scanTotals[7]=1;}
    else if(c==60){census.population=1;census.scanTotals[7]=0x33333333;}
    else if(c==61){for(auto& cohort:d.cohorts)cohort={0,0xffffffffu,0xffffffffu};census.population=0xffffffffu;census.scanTotals[7]=1;}
    else if(c==62){seed=0xf01bf641;s.settings.policies=0x760;p.increase=123;p.decrease=456;}
    else if(c==63){d.selectedPopulationPercent=d.selectedSupportAverageA=d.selectedSupportAverageB=0xffffffffu;s.settings.policies=0xffffffffu;s.buildingTileCounts[0xd1]=s.buildingTileCounts[0xd6]=s.buildingTileCounts[0xd9]=0;s.accounts[7].rate=s.accounts[8].rate=s.accounts[9].rate=-1;}
    else if(c==64){d.cohorts={};census.population=1;p.decrease=1;}
    return seed;
}
unsigned Fingerprint(const SimulationState& s,const Random& r)
{
    unsigned h=2166136261u;const auto add=[&](unsigned v){for(unsigned i=0;i<4;++i){h=(h^(v&255))*16777619u;v>>=8;}};
    for(const auto& c:s.demographics.cohorts)add(c.population);
    for(const auto& c:s.demographics.cohorts)add(c.supportTotalA);
    for(const auto& c:s.demographics.cohorts)add(c.supportTotalB);
    add(s.census.period?s.census.period->increase:0);add(s.census.period?s.census.period->decrease:0);
    add(s.demographics.selectedPopulationPercent);add(s.demographics.selectedSupportAverageB);add(s.demographics.selectedSupportAverageA);add(r.State().crt);return h;
}
int NativeCases()
{
    // Captured original264-byte outputs, independent of this implementation.
    const unsigned expected[]={0x1CFDAB10u,0xC0982ADCu,0xD89EEDAEu,0x36E2623Au,0x0DFBDF7Bu,0x7F6D5722u,0x7910DDD2u,0x9EDBC3BAu,0x6E8BED4Cu,0x1CE3A34Fu,
        0xE1B094FDu,0x0E0901C7u,0x0E0901C7u,0x0E0901C7u,0x1CFDAB10u,0xF0F77C99u,0x1CFDAB10u,0x1CFDAB10u,0x08F6C39Fu,0xC7A63807u,
        0xC7A63807u,0xC7A63807u,0x731C5CA1u,0x2149F8E1u,0x9B766920u,0x7042AA30u,0xC32B76ACu,0x1E1E89C3u,0x07430871u,0x39C39C68u,
        0x5CFB28FFu,0x12970811u,0xAE75F8E4u,0xA29A432Fu,0xF95F2DC2u,0xDC1B4378u,0x1CFDAB10u,0x54F8DDD5u,0x9FD538A4u,0x20B05D30u,
        0x1AD75F0Du,0xB4E3DA29u,0x8F3F284Bu,0x9F60EF28u,0xA077979Cu,0x48E44EB6u,0x977E61A6u,0x72BB7BEAu,0x72BB7BEAu,0x1CFDAB10u,
        0x1CFDAB10u,0xAADCC72Cu,0x1CFDAB10u,0x080AEC05u,0x9C05B1AFu,0x9055642Du,0x3832F2A7u,0x1E06D6A4u,0u,0u,
        0u,0x4B7EF7DEu,0x88DF10CCu,0xE78D11E6u,0u};
    for(unsigned c=0;c<65;++c){
        auto s=std::make_unique<SimulationState>();const auto seed=Fixture(*s,c);Random r({0x12345678,seed,0x4567});
        const auto before=Fingerprint(*s,r);const auto population=s->census.population,policy=s->settings.policies;
        const auto counts=s->buildingTileCounts;const auto amount=s->accounts[0].amount;std::string error;
        const bool ok=UpdateCohortPopulation(*s,r,error);
        if(c==58||c==59||c==60||c==64){CHECK(!ok);CHECK(!error.empty());CHECK(Fingerprint(*s,r)==before);}
        else {CHECK(ok);CHECK(error.empty());if(Fingerprint(*s,r)!=expected[c]){std::fprintf(stderr,"case%u: %08X != %08X\n",c,Fingerprint(*s,r),expected[c]);return 1;}}
        CHECK(s->treasury==-99);CHECK(s->census.population==population);CHECK(s->settings.policies==policy);CHECK(s->buildingTileCounts==counts);CHECK(s->accounts[0].amount==amount);
        CHECK(r.State().game==0x12345678);CHECK(r.State().feedback==0x4567);
    }
    return 0;
}
int RejectedInputs()
{
    auto s=std::make_unique<SimulationState>();Random r({1,Fixture(*s,0),2});std::string error;s->census.period.reset();
    const auto before=Fingerprint(*s,r);CHECK(!UpdateCohortPopulation(*s,r,error));CHECK(!error.empty());CHECK(Fingerprint(*s,r)==before);
    Fixture(*s,0);const auto hash=Fingerprint(*s,r);const auto old=std::fegetround();CHECK(std::fesetround(FE_UPWARD)==0);
    const bool ok=UpdateCohortPopulation(*s,r,error);CHECK(std::fesetround(old)==0);CHECK(!ok);CHECK(!error.empty());CHECK(Fingerprint(*s,r)==hash);return 0;
}
}
int main(){return NativeCases()||RejectedInputs();}
