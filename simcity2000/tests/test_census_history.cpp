#include "sim/Population.h"
#include "sim/Traffic.h"
#include "sim/History.h"
#include "sim/SimulationState.h"
#include "sim/CityModel.h"
#include <cstdio>
#include <climits>
#include <memory>
#include <string>

#define CHECK(c) do {if(!(c)){std::fprintf(stderr,"FAIL census/history:%d: %s\n",__LINE__,#c);return 1;}}while(0)
namespace {
using namespace sc2k::sim;
std::int32_t Signed(std::uint32_t v) {return v<=INT_MAX ? static_cast<std::int32_t>(v) : -1-static_cast<std::int32_t>(0xffffffffu-v);}
struct Hash {
    std::uint32_t value=2166136261u;
    void Byte(unsigned v){value=(value^(v&255u))*16777619u;}
    void Word(std::uint32_t v){for(int n=0;n<4;++n){Byte(v);v>>=8;}}
};
void CensusFixture(SimulationState& state,int v)
{
    auto& c=state.census;c.scanTotals[0]=0xdeadbeef;
    if(v==1 || v==2) {c.scanTotals={999,1,2,3,4,5,6,7};c.population=v==1 ? 123 : 1000;c.populationAccumulator=456;}
    else if(v>=3 && v<=9) {c.scanTotals[v-2]=10000;c.population=77;c.populationAccumulator=0xfffffff0;}
    else if(v==10) {c.scanTotals.fill(0xffffffff);c.population=4000000000u;c.populationAccumulator=0xffffffff;}
    else if(v==11) {c.scanTotals={0,0x80000000,0x80000000,0,0,0,0,0};c.population=0x80000000;}
    else if(v==12) {c.scanTotals={0,0x1999999a,0,0,0,0,0,0};c.population=3;c.populationAccumulator=0xfffffffd;}
    else if(v==13) {for(unsigned i=0;i<8;++i)c.scanTotals[i]=i*0x1234567u+0x456;c.population=0xdeadbeef;c.populationAccumulator=0xabcdef01;}
}
unsigned CensusHash(const SimulationState& state)
{
    Hash h;for(auto v:state.census.scanTotals)h.Word(v);
    h.Word(state.census.population);h.Word(state.census.populationAccumulator);
    h.Word(state.census.period->decrease);h.Word(state.census.period->increase);
    for(auto v:state.census.period->sectorUnits)h.Word(v);return h.value;
}
int CensusCases()
{
    const unsigned expected[]={0xf1fc1875u,0x4131dc56u,0x2744fc96u,0xba919ec4u,0xf4b2ee54u,0xade41a94u,0x2c706224u,0xc151b664u,0x4db4df74u,0x10505c7eu,0xbc5b4564u,0xb0b92cf5u,0xdccfac8eu,0x6ae77f50u}; // Literal original observations; fault slots are checked separately.
    for(int v=0;v<14;++v) {
        SimulationState state;CensusFixture(state,v);state.treasury=-999;
        CHECK(!state.census.period);FinalizeCensus(state);
        CHECK(CensusHash(state)==expected[v]);CHECK(state.treasury==-999);
        if(v==1) {FinalizeCensus(state);CHECK(CensusHash(state)==0x46bd8c7cu);}
    }
    return 0;
}
void TrafficFixture(CityModel& city,int v)
{
    city.xtrf.emplace();
    if(v==0) for(unsigned i=0;i<4096;++i)(*city.xtrf)[i]=static_cast<std::uint8_t>(i);
    else if(v==2) city.xtrf->fill(255);
    else if(v==3) {
        const unsigned points[][2]={{0,1},{63,2},{4032,3},{4095,4},{67,5},{129,254}};
        for(const auto& p:points)(*city.xtrf)[p[0]]=static_cast<std::uint8_t>(p[1]);
    }
}
unsigned TrafficHash(const CityModel& city,const SimulationState& state)
{
    Hash h;h.Word(state.statistics.traffic);for(auto v:*city.xtrf)h.Byte(v);return h.value;
}
int TrafficCases()
{
    const unsigned expected[]={0xa45c0843u,0x9b5d3515u,0xb2fc7829u,0x3bd52b91u};
    for(int v=0;v<4;++v) {
        auto city=std::make_unique<CityModel>();SimulationState state;TrafficFixture(*city,v);std::string error;
        const auto flags=city->xbit;state.statistics.pollution=123;
        CHECK(DecayTraffic(*city,state,error) && error.empty());CHECK(TrafficHash(*city,state)==expected[v]);
        CHECK(city->xbit==flags && state.statistics.pollution==123);
        if(v==0){CHECK(DecayTraffic(*city,state,error));CHECK(TrafficHash(*city,state)==0xefc2d077u);}
        const auto total=state.statistics.traffic;city->xtrf.reset();
        CHECK(!DecayTraffic(*city,state,error) && !error.empty());CHECK(state.statistics.traffic==total);
    }
    return 0;
}
struct Context {unsigned month=1;std::int16_t year=34;};
Context HistoryFixture(SimulationState& s,int v)
{
    for(int row=0;row<16;++row)for(int sample=0;sample<52;++sample)
        s.graphHistory[row][sample]=(row*10000+sample*73+v*11)*(sample%2 ? 1 : -1);
    s.graphMaxima.emplace();for(int i=0;i<16;++i)(*s.graphMaxima)[i]=i*1000-500;
    s.census.scanTotals={100,1,2,3,4,5,6,5};s.census.period.emplace();s.census.period->sectorUnits={10,20,30};
    s.accounts[10].amount=1;s.accounts[11].amount=2;s.accounts[12].amount=3;
    s.statistics.traffic=12345;s.statistics.pollution=400;s.statistics.landValue=500;s.statistics.crime=600;
    s.feedback.native004B20C4=17;s.utilities.emplace();s.utilities->powerMetric=13;s.utilities->waterMetric=74;
    s.demographics.selectedSupportAverageB=60;s.demographics.selectedSupportAverageA=80;
    s.regionalDemand.quantityB=234567;s.regionalDemand.quantityA=123456;s.regionalDemand.controlA=3;
    s.utilities->activeTiles=12;s.support.native004B31F8=0xdeadbeef;Context c;
    if(v==1)c={0,35};else if(v==2)c={6,35};else if(v==3)c={0,34};else if(v==4)c={0,-5};
    else if(v==5)c={6,0};else if(v==6)c={0,0};
    else if(v==7)s.utilities->activeTiles=0xffff;
    else if(v==8){s.utilities->activeTiles=0xfff8;s.statistics.pollution=0xffffffff;}
    else if(v==9)s.utilities->activeTiles=0xfffc;
    else if(v==10){s.accounts[10].amount=-1;s.accounts[11].amount=s.accounts[12].amount=0;}
    else if(v==11){s.census.scanTotals[0]=0xffffffff;s.census.scanTotals[7]=0;}
    else if(v==12){s.utilities->powerMetric=0xffffffff;s.utilities->waterMetric=200;s.demographics.selectedSupportAverageB=s.demographics.selectedSupportAverageA=0xffffffff;s.regionalDemand.controlA=0xffff;}
    else if(v==13 || v==14){for(int id=0xfb;id<=0xfe;++id)s.buildingTileCounts[id]=v==13 ? 32767 : -32768;if(v==13)s.feedback.native004B20C4=0xf0000000;}
    else if(v==15 || v==16)s.buildingTileCounts[0xfb]=v==15 ? 2240 : 2256;
    else if(v==17){s.graphMaxima->fill(INT_MIN);s.statistics.traffic=s.statistics.pollution=s.statistics.landValue=s.statistics.crime=0xffffffff;}
    else if(v==18)s.regionalDemand.controlA=0x8000;
    else if(v==19){for(unsigned i=0;i<832;++i)s.graphHistory[i/52][i%52]=Signed(i*0x1234567u+0x80000000u);}
    else if(v==20)s.feedback.native004B20C4=0xffffffed;
    else if(v==21){s.accounts[10].amount=INT_MAX;s.accounts[11].amount=s.accounts[12].amount=0;s.statistics.traffic=0xffffffff;}
    else if(v==22){s.utilities->activeTiles=0x8000;s.statistics.pollution=s.statistics.landValue=s.statistics.crime=0xffffffff;}
    else if(v==23){s.accounts[10].amount=s.accounts[11].amount=INT_MAX;s.accounts[12].amount=2;s.statistics.traffic=0xffffffff;}
    else if(v==24){s.regionalDemand.quantityB=100;s.regionalDemand.quantityA=7654321;}
    else if(v==25){for(int i=4;i<8;++i)(*s.graphMaxima)[i]=INT_MIN;for(int i=10;i<13;++i)s.accounts[i].amount=0;s.statistics.traffic=s.statistics.pollution=s.statistics.landValue=s.statistics.crime=0xffffffff;s.utilities->activeTiles=0;}
    return c;
}
unsigned HistoryHash(const SimulationState& state)
{
    Hash h;for(const auto& row:state.graphHistory)for(auto v:row)h.Word(static_cast<unsigned>(v));
    for(auto v:*state.graphMaxima)h.Word(static_cast<unsigned>(v));h.Word(state.support.native004B31F8);return h.value;
}
int HistoryCases()
{
    const unsigned expected[]={0xf14eb10au,0x10a951d4u,0xc56c1edfu,0x08089130u,0x9d545f5eu,0xb51ad015u,0x5d8e9ff9u,0xb9af5d86u,0xe0e1f647u,0x0u,0x0u,0x0u,0x04c456c5u,0xbbfe9620u,0xebcf5062u,0x82c91840u,0x64e22956u,0xd82e56e1u,0x1b2d1e50u,0x3ab1f201u,0xfd4b26a8u,0xe8908738u,0x2ee99d17u,0xadec301bu,0x3df1a98eu,0x8116712fu};
    for(int v=0;v<26;++v) {
        SimulationState state;const auto context=HistoryFixture(state,v);std::string error;
        const auto before=HistoryHash(state);state.treasury=-123;
        if(v==9 || v==10 || v==11){CHECK(!UpdateGraphHistory(state,context.month,context.year,error));CHECK(!error.empty() && HistoryHash(state)==before);}
        else{CHECK(UpdateGraphHistory(state,context.month,context.year,error) && error.empty());CHECK(HistoryHash(state)==expected[v]);}
        CHECK(state.treasury==-123);
    }
    SimulationState state;HistoryFixture(state,0);std::string error;
    const auto before=HistoryHash(state);
    CHECK(!UpdateGraphHistory(state,12,34,error));CHECK(HistoryHash(state)==before);
    state.census.period.reset();CHECK(!UpdateGraphHistory(state,1,34,error));CHECK(HistoryHash(state)==before);
    return 0;
}
}
int main(int argc,char** argv)
{
    if(argc!=2)return 2;const std::string kind=argv[1];
    if(kind=="census")return CensusCases();if(kind=="traffic")return TrafficCases();if(kind=="history")return HistoryCases();return 2;
}
