#include "sim/Demographics.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include <cstdio>
#include <memory>
#include <string>

#define CHECK(c) do {if(!(c)){std::fprintf(stderr,"FAIL demographics:%d: %s\n",__LINE__,#c);return 1;}}while(0)
namespace {
using namespace sc2k::sim;
struct Context {std::int16_t base=1950,elapsed=34;unsigned crt=1;std::uint16_t feedback=1;unsigned disabled=0,suppressed=0;};
Context Fixture(SimulationState& s,unsigned c)
{
    Context context;s.census.period.emplace();s.census.period->sectorUnits={123,456,500};s.census.population=3330;s.census.scanTotals[7]=7;
    s.regionalDemand.quantityA=s.regionalDemand.quantityB=10000;s.regionalDemand.controlA=1;
    const unsigned a[]={10000,20000,0,5000001},b[]={3000,5000,98765,3500001};
    for(unsigned j=0;j<4;++j){s.regionalDemand.neighbours[j].quantityA=a[j];s.regionalDemand.neighbours[j].quantityB=b[j];s.regionalDemand.neighbours[j].quantityC=0xdeadbeef;s.regionalDemand.neighbours[j].kind=123;}
    for(unsigned j=0;j<11;++j)s.industries[j]={static_cast<std::int16_t>(25+j*3),7,11+j*3};
    for(unsigned j=0;j<20;++j){const auto n=100+j*7;s.demographics.cohorts[j]={n,n*(50+j),n*(30+j*3)};}
    s.buildingTileCounts[0xd1]=s.buildingTileCounts[0xd6]=9;s.buildingTileCounts[0xd9]=16;
    s.accounts[7].rate=s.accounts[8].rate=s.accounts[9].rate=100;s.accounts[0].amount=1000;s.statistics.pollution=1000;
    s.demographics.selectedPopulationPercent=0x12345678;s.demographics.selectedSupportAverageA=80;s.demographics.selectedSupportAverageB=0x87654321;
    s.feedback.pollutionIndustryModifier=0x7ace;s.feedback.industryPeakModifier=0x1357;s.treasury=-99;s.regionalDemand.previousSectorTotal=987654;
    for(unsigned j=0;j<9;++j){auto& n=s.messages.notices[j];n.words={static_cast<std::uint16_t>(100+j),static_cast<std::uint16_t>((8-j)*3)};n.bytes={static_cast<std::uint8_t>(50+j),0,1,2};}
    // Synthetic input overrides materialized from the whole-function probe,
    // before executing the original binary; no production calculations here.
    switch(c){
    case 1:
        context.crt=19;
        s.regionalDemand.quantityA=10133;
        s.regionalDemand.quantityB=1900000;
        s.regionalDemand.controlA=2;
        s.regionalDemand.controlB=3;
        s.settings.policies=524288;
        s.regionalDemand.neighbours[0].quantityA=1;
        s.regionalDemand.neighbours[0].quantityB=1;
        s.regionalDemand.neighbours[1].quantityA=999;
        s.regionalDemand.neighbours[1].quantityB=3499999;
        s.regionalDemand.neighbours[2].quantityA=5000000;
        s.regionalDemand.neighbours[2].quantityB=3500000;
        break;
    case 2:
        context.crt=43;
        s.census.period->increase=1;
        break;
    case 3:
        context.crt=9;
        s.regionalDemand.controlA=0;
        s.demographics.selectedSupportAverageA=101;
        break;
    case 4:
        context.crt=9;
        s.regionalDemand.controlA=65535;
        s.demographics.selectedSupportAverageA=131;
        break;
    case 5:
        context.crt=9;
        s.regionalDemand.quantityA=4294967295u;
        s.regionalDemand.quantityB=4294967295u;
        s.regionalDemand.controlB=3;
        s.census.period->increase=500;
        s.census.period->decrease=100;
        s.settings.policies=524288;
        s.demographics.selectedSupportAverageA=131;
        break;
    case 6:
        context.crt=9;
        s.census.period->increase=100;
        s.census.period->decrease=500;
        s.settings.policies=524288;
        s.demographics.selectedSupportAverageA=101;
        s.regionalDemand.neighbours[0].quantityA=4294967295u;
        s.regionalDemand.neighbours[0].quantityB=4294967295u;
        s.regionalDemand.neighbours[1].quantityA=4294967295u;
        s.regionalDemand.neighbours[1].quantityB=4294967295u;
        s.regionalDemand.neighbours[2].quantityA=4294967295u;
        s.regionalDemand.neighbours[2].quantityB=4294967295u;
        s.regionalDemand.neighbours[3].quantityA=4294967295u;
        s.regionalDemand.neighbours[3].quantityB=4294967295u;
        break;
    case 7:
        context.crt=9;
        s.census.period->sectorUnits[2]=0;
        s.demographics.cohorts[0].supportTotalA=4294967295u;
        s.demographics.cohorts[1].supportTotalA=4294967295u;
        s.demographics.cohorts[2].supportTotalA=4294967295u;
        s.demographics.cohorts[3].supportTotalA=4294967295u;
        s.demographics.cohorts[4].supportTotalA=4294967295u;
        s.demographics.cohorts[5].supportTotalA=4294967295u;
        s.demographics.cohorts[6].supportTotalA=4294967295u;
        s.demographics.cohorts[7].supportTotalA=4294967295u;
        s.demographics.cohorts[8].supportTotalA=4294967295u;
        s.demographics.cohorts[9].supportTotalA=4294967295u;
        s.demographics.cohorts[10].supportTotalA=4294967295u;
        s.demographics.cohorts[11].supportTotalA=4294967295u;
        s.demographics.cohorts[12].supportTotalA=4294967295u;
        s.demographics.cohorts[13].supportTotalA=4294967295u;
        s.demographics.cohorts[14].supportTotalA=4294967295u;
        s.demographics.cohorts[15].supportTotalA=4294967295u;
        s.demographics.cohorts[16].supportTotalA=4294967295u;
        s.demographics.cohorts[17].supportTotalA=4294967295u;
        s.demographics.cohorts[18].supportTotalA=4294967295u;
        s.demographics.cohorts[19].supportTotalA=4294967295u;
        s.industries[0].quantity=4294967295u;
        s.industries[1].quantity=4294967295u;
        s.industries[2].quantity=4294967295u;
        s.industries[3].quantity=4294967295u;
        s.industries[4].quantity=4294967295u;
        s.industries[5].quantity=4294967295u;
        s.industries[6].quantity=4294967295u;
        s.industries[7].quantity=4294967295u;
        s.industries[8].quantity=4294967295u;
        s.industries[9].quantity=4294967295u;
        s.industries[10].quantity=4294967295u;
        s.regionalDemand.neighbours[0].quantityA=1;
        s.regionalDemand.neighbours[0].quantityB=0;
        s.regionalDemand.neighbours[1].quantityA=1;
        s.regionalDemand.neighbours[1].quantityB=0;
        s.regionalDemand.neighbours[2].quantityA=1;
        s.regionalDemand.neighbours[2].quantityB=0;
        s.regionalDemand.neighbours[3].quantityA=1;
        s.regionalDemand.neighbours[3].quantityB=0;
        break;
    case 8:
        context.crt=19;
        s.regionalDemand.quantityB=0;
        s.regionalDemand.controlA=2;
        s.census.period->sectorUnits[2]=4294967294u;
        s.demographics.cohorts[0].supportTotalB=4294967295u;
        s.demographics.cohorts[1].supportTotalB=4294967295u;
        s.demographics.cohorts[2].supportTotalB=4294967295u;
        s.demographics.cohorts[3].supportTotalB=4294967295u;
        s.demographics.cohorts[4].supportTotalB=4294967295u;
        s.demographics.cohorts[5].supportTotalB=4294967295u;
        s.demographics.cohorts[6].supportTotalB=4294967295u;
        s.demographics.cohorts[7].supportTotalB=4294967295u;
        s.demographics.cohorts[8].supportTotalB=4294967295u;
        s.demographics.cohorts[9].supportTotalB=4294967295u;
        s.demographics.cohorts[10].supportTotalB=4294967295u;
        s.demographics.cohorts[11].supportTotalB=4294967295u;
        s.demographics.cohorts[12].supportTotalB=4294967295u;
        s.demographics.cohorts[13].supportTotalB=4294967295u;
        s.demographics.cohorts[14].supportTotalB=4294967295u;
        s.demographics.cohorts[15].supportTotalB=4294967295u;
        s.demographics.cohorts[16].supportTotalB=4294967295u;
        s.demographics.cohorts[17].supportTotalB=4294967295u;
        s.demographics.cohorts[18].supportTotalB=4294967295u;
        s.demographics.cohorts[19].supportTotalB=4294967295u;
        s.industries[0].quantity=0;
        s.industries[1].quantity=0;
        s.industries[2].quantity=0;
        s.industries[3].quantity=0;
        s.industries[4].quantity=0;
        s.industries[5].quantity=0;
        s.industries[6].quantity=0;
        s.industries[7].quantity=0;
        s.industries[8].quantity=0;
        s.industries[9].quantity=0;
        s.industries[10].quantity=0;
        break;
    case 9:
        context.crt=19;
        context.feedback=0;
        s.regionalDemand.quantityB=0;
        s.census.population=1;
        s.demographics.cohorts[0].population=0;
        s.demographics.cohorts[1].population=0;
        s.demographics.cohorts[2].population=0;
        s.demographics.cohorts[3].population=0;
        s.demographics.cohorts[4].population=0;
        s.demographics.cohorts[5].population=0;
        s.demographics.cohorts[6].population=0;
        s.demographics.cohorts[7].population=0;
        s.demographics.cohorts[8].population=0;
        s.demographics.cohorts[9].population=0;
        s.demographics.cohorts[10].population=0;
        s.demographics.cohorts[11].population=0;
        s.demographics.cohorts[12].population=0;
        s.demographics.cohorts[13].population=0;
        s.demographics.cohorts[14].population=0;
        s.demographics.cohorts[15].population=0;
        s.demographics.cohorts[16].population=0;
        s.demographics.cohorts[17].population=0;
        s.demographics.cohorts[18].population=0;
        s.demographics.cohorts[19].population=0;
        s.demographics.cohorts[0].supportTotalA=0;
        s.demographics.cohorts[1].supportTotalA=0;
        s.demographics.cohorts[2].supportTotalA=0;
        s.demographics.cohorts[3].supportTotalA=0;
        s.demographics.cohorts[4].supportTotalA=0;
        s.demographics.cohorts[5].supportTotalA=0;
        s.demographics.cohorts[6].supportTotalA=0;
        s.demographics.cohorts[7].supportTotalA=0;
        s.demographics.cohorts[8].supportTotalA=0;
        s.demographics.cohorts[9].supportTotalA=0;
        s.demographics.cohorts[10].supportTotalA=0;
        s.demographics.cohorts[11].supportTotalA=0;
        s.demographics.cohorts[12].supportTotalA=0;
        s.demographics.cohorts[13].supportTotalA=0;
        s.demographics.cohorts[14].supportTotalA=0;
        s.demographics.cohorts[15].supportTotalA=0;
        s.demographics.cohorts[16].supportTotalA=0;
        s.demographics.cohorts[17].supportTotalA=0;
        s.demographics.cohorts[18].supportTotalA=0;
        s.demographics.cohorts[19].supportTotalA=0;
        s.demographics.cohorts[0].supportTotalB=0;
        s.demographics.cohorts[1].supportTotalB=0;
        s.demographics.cohorts[2].supportTotalB=0;
        s.demographics.cohorts[3].supportTotalB=0;
        s.demographics.cohorts[4].supportTotalB=0;
        s.demographics.cohorts[5].supportTotalB=0;
        s.demographics.cohorts[6].supportTotalB=0;
        s.demographics.cohorts[7].supportTotalB=0;
        s.demographics.cohorts[8].supportTotalB=0;
        s.demographics.cohorts[9].supportTotalB=0;
        s.demographics.cohorts[10].supportTotalB=0;
        s.demographics.cohorts[11].supportTotalB=0;
        s.demographics.cohorts[12].supportTotalB=0;
        s.demographics.cohorts[13].supportTotalB=0;
        s.demographics.cohorts[14].supportTotalB=0;
        s.demographics.cohorts[15].supportTotalB=0;
        s.demographics.cohorts[16].supportTotalB=0;
        s.demographics.cohorts[17].supportTotalB=0;
        s.demographics.cohorts[18].supportTotalB=0;
        s.demographics.cohorts[19].supportTotalB=0;
        s.industries[0].smoothedDemand=0;
        s.industries[1].smoothedDemand=0;
        s.industries[2].smoothedDemand=0;
        s.industries[3].smoothedDemand=0;
        s.industries[4].smoothedDemand=0;
        s.industries[5].smoothedDemand=0;
        s.industries[6].smoothedDemand=0;
        s.industries[7].smoothedDemand=0;
        s.industries[8].smoothedDemand=0;
        s.industries[9].smoothedDemand=0;
        s.industries[10].smoothedDemand=0;
        s.industries[0].taxRatePercent=0;
        s.industries[1].taxRatePercent=0;
        s.industries[2].taxRatePercent=0;
        s.industries[3].taxRatePercent=0;
        s.industries[4].taxRatePercent=0;
        s.industries[5].taxRatePercent=0;
        s.industries[6].taxRatePercent=0;
        s.industries[7].taxRatePercent=0;
        s.industries[8].taxRatePercent=0;
        s.industries[9].taxRatePercent=0;
        s.industries[10].taxRatePercent=0;
        break;
    case 10:
        context.crt=4028364353u;
        context.feedback=4660;
        context.disabled=1;
        s.census.period->increase=123;
        s.census.period->decrease=456;
        s.settings.policies=1888;
        break;
    case 11:
        context.crt=9;
        context.feedback=4660;
        context.suppressed=1;
        s.census.period->increase=4294967295u;
        s.settings.policies=4294967295u;
        s.demographics.selectedPopulationPercent=4294967295u;
        s.demographics.selectedSupportAverageA=4294967295u;
        s.demographics.selectedSupportAverageB=4294967295u;
        s.buildingTileCounts[209]=0;
        s.buildingTileCounts[214]=0;
        s.buildingTileCounts[217]=0;
        s.accounts[7].rate=-1;
        s.accounts[8].rate=-1;
        s.accounts[9].rate=-1;
        break;
    case 12:
        context.base=2100;
        context.elapsed=0;
        s.regionalDemand.quantityA=5000001;
        s.regionalDemand.quantityB=3500001;
        s.regionalDemand.controlB=1;
        s.census.population=0;
        break;
    case 13:
        context.base=1900;
        context.elapsed=-49;
        s.regionalDemand.quantityA=5000001;
        s.regionalDemand.quantityB=3499999;
        s.regionalDemand.controlB=1;
        s.census.population=0;
        s.census.period->increase=305419896;
        s.census.period->decrease=2271560481u;
        s.settings.policies=4294967295u;
        break;
    case 14:
        context.crt=18;
        s.regionalDemand.quantityA=10126;
        s.regionalDemand.quantityB=1800000;
        s.regionalDemand.controlA=2;
        s.regionalDemand.controlB=2;
        s.demographics.selectedSupportAverageA=131;
        s.industries[0].smoothedDemand=32767;
        s.industries[1].smoothedDemand=32767;
        s.industries[2].smoothedDemand=32767;
        s.industries[3].smoothedDemand=32767;
        s.industries[4].smoothedDemand=32767;
        s.industries[5].smoothedDemand=32767;
        s.industries[6].smoothedDemand=32767;
        s.industries[7].smoothedDemand=32767;
        s.industries[8].smoothedDemand=32767;
        s.industries[9].smoothedDemand=32767;
        s.industries[10].smoothedDemand=32767;
        s.industries[0].taxRatePercent=-32768;
        s.industries[1].taxRatePercent=-32768;
        s.industries[2].taxRatePercent=-32768;
        s.industries[3].taxRatePercent=-32768;
        s.industries[4].taxRatePercent=-32768;
        s.industries[5].taxRatePercent=-32768;
        s.industries[6].taxRatePercent=-32768;
        s.industries[7].taxRatePercent=-32768;
        s.industries[8].taxRatePercent=-32768;
        s.industries[9].taxRatePercent=-32768;
        s.industries[10].taxRatePercent=-32768;
        s.regionalDemand.neighbours[0].quantityA=1;
        s.regionalDemand.neighbours[0].quantityB=1;
        s.regionalDemand.neighbours[1].quantityA=999;
        s.regionalDemand.neighbours[1].quantityB=3499999;
        s.regionalDemand.neighbours[2].quantityA=5000000;
        s.regionalDemand.neighbours[2].quantityB=3500000;
        s.accounts[7].rate=-2147483648;
        s.accounts[8].rate=2147483647;
        s.accounts[9].rate=-1;
        break;
    case 15:
        context.crt=31;
        s.regionalDemand.quantityA=10217;
        s.regionalDemand.quantityB=3100000;
        s.regionalDemand.controlA=2;
        s.regionalDemand.controlB=3;
        s.settings.policies=1888;
        s.accounts[0].amount=2147483647;
        s.industries[0].smoothedDemand=-32768;
        s.industries[1].smoothedDemand=-32768;
        s.industries[2].smoothedDemand=-32768;
        s.industries[3].smoothedDemand=-32768;
        s.industries[4].smoothedDemand=-32768;
        s.industries[5].smoothedDemand=-32768;
        s.industries[6].smoothedDemand=-32768;
        s.industries[7].smoothedDemand=-32768;
        s.industries[8].smoothedDemand=-32768;
        s.industries[9].smoothedDemand=-32768;
        s.industries[10].smoothedDemand=-32768;
        s.industries[0].taxRatePercent=32767;
        s.industries[1].taxRatePercent=32767;
        s.industries[2].taxRatePercent=32767;
        s.industries[3].taxRatePercent=32767;
        s.industries[4].taxRatePercent=32767;
        s.industries[5].taxRatePercent=32767;
        s.industries[6].taxRatePercent=32767;
        s.industries[7].taxRatePercent=32767;
        s.industries[8].taxRatePercent=32767;
        s.industries[9].taxRatePercent=32767;
        s.industries[10].taxRatePercent=32767;
        s.regionalDemand.neighbours[0].quantityA=1;
        s.regionalDemand.neighbours[0].quantityB=1;
        s.regionalDemand.neighbours[1].quantityA=999;
        s.regionalDemand.neighbours[1].quantityB=3499999;
        s.regionalDemand.neighbours[2].quantityA=5000000;
        s.regionalDemand.neighbours[2].quantityB=3500000;
        s.accounts[7].rate=2147483647;
        s.accounts[8].rate=2147483647;
        s.accounts[9].rate=2147483647;
        break;
    case 16:
        context.crt=0;
        s.regionalDemand.quantityB=0;
        s.regionalDemand.controlA=2;
        s.demographics.cohorts[0].supportTotalB=0;
        s.demographics.cohorts[1].supportTotalB=0;
        s.demographics.cohorts[2].supportTotalB=0;
        s.demographics.cohorts[3].supportTotalB=0;
        s.demographics.cohorts[4].supportTotalB=0;
        s.demographics.cohorts[5].supportTotalB=0;
        s.demographics.cohorts[6].supportTotalB=0;
        s.demographics.cohorts[7].supportTotalB=0;
        s.demographics.cohorts[8].supportTotalB=0;
        s.demographics.cohorts[9].supportTotalB=0;
        s.demographics.cohorts[10].supportTotalB=0;
        s.demographics.cohorts[11].supportTotalB=0;
        s.demographics.cohorts[12].supportTotalB=0;
        s.demographics.cohorts[13].supportTotalB=0;
        s.demographics.cohorts[14].supportTotalB=0;
        s.demographics.cohorts[15].supportTotalB=0;
        s.demographics.cohorts[16].supportTotalB=0;
        s.demographics.cohorts[17].supportTotalB=0;
        s.demographics.cohorts[18].supportTotalB=0;
        s.demographics.cohorts[19].supportTotalB=0;
        s.industries[0].quantity=4294967295u;
        s.industries[1].quantity=1;
        s.industries[2].quantity=0;
        s.industries[3].quantity=0;
        s.industries[4].quantity=0;
        s.industries[5].quantity=0;
        s.industries[6].quantity=0;
        s.industries[7].quantity=0;
        s.industries[8].quantity=0;
        s.industries[9].quantity=0;
        s.industries[10].quantity=0;
        s.regionalDemand.neighbours[0].quantityA=1;
        s.regionalDemand.neighbours[0].quantityB=1;
        s.regionalDemand.neighbours[1].quantityA=999;
        s.regionalDemand.neighbours[1].quantityB=3499999;
        s.regionalDemand.neighbours[2].quantityA=5000000;
        s.regionalDemand.neighbours[2].quantityB=3500000;
        break;
    case 17:
        context.base=32767;
        context.elapsed=32767;
        context.crt=12;
        s.regionalDemand.quantityA=10084;
        s.regionalDemand.quantityB=1200000;
        s.regionalDemand.controlA=2;
        s.demographics.cohorts[0].supportTotalB=20000;
        s.demographics.cohorts[1].supportTotalB=21400;
        s.demographics.cohorts[2].supportTotalB=22800;
        s.demographics.cohorts[3].supportTotalB=24200;
        s.demographics.cohorts[4].supportTotalB=25600;
        s.demographics.cohorts[5].supportTotalB=27000;
        s.demographics.cohorts[6].supportTotalB=28400;
        s.demographics.cohorts[7].supportTotalB=29800;
        s.demographics.cohorts[8].supportTotalB=31200;
        s.demographics.cohorts[9].supportTotalB=32600;
        s.demographics.cohorts[10].supportTotalB=34000;
        s.demographics.cohorts[11].supportTotalB=35400;
        s.demographics.cohorts[12].supportTotalB=36800;
        s.demographics.cohorts[13].supportTotalB=38200;
        s.demographics.cohorts[14].supportTotalB=39600;
        s.demographics.cohorts[15].supportTotalB=41000;
        s.demographics.cohorts[16].supportTotalB=42400;
        s.demographics.cohorts[17].supportTotalB=43800;
        s.demographics.cohorts[18].supportTotalB=45200;
        s.demographics.cohorts[19].supportTotalB=46600;
        s.regionalDemand.neighbours[0].quantityA=1;
        s.regionalDemand.neighbours[0].quantityB=1;
        s.regionalDemand.neighbours[1].quantityA=999;
        s.regionalDemand.neighbours[1].quantityB=3499999;
        s.regionalDemand.neighbours[2].quantityA=5000000;
        s.regionalDemand.neighbours[2].quantityB=3500000;
        break;
    case 18:
        context.base=1900;
        context.elapsed=200;
        context.crt=28;
        s.regionalDemand.quantityA=10196;
        s.regionalDemand.quantityB=2800000;
        s.regionalDemand.controlA=2;
        s.census.population=4294967295u;
        s.census.scanTotals[7]=1;
        s.demographics.cohorts[0].population=0;
        s.demographics.cohorts[1].population=0;
        s.demographics.cohorts[2].population=0;
        s.demographics.cohorts[3].population=0;
        s.demographics.cohorts[4].population=0;
        s.demographics.cohorts[5].population=0;
        s.demographics.cohorts[6].population=0;
        s.demographics.cohorts[7].population=0;
        s.demographics.cohorts[8].population=0;
        s.demographics.cohorts[9].population=0;
        s.demographics.cohorts[10].population=0;
        s.demographics.cohorts[11].population=0;
        s.demographics.cohorts[12].population=0;
        s.demographics.cohorts[13].population=0;
        s.demographics.cohorts[14].population=0;
        s.demographics.cohorts[15].population=0;
        s.demographics.cohorts[16].population=0;
        s.demographics.cohorts[17].population=0;
        s.demographics.cohorts[18].population=0;
        s.demographics.cohorts[19].population=0;
        s.demographics.cohorts[0].supportTotalA=4294967295u;
        s.demographics.cohorts[1].supportTotalA=4294967295u;
        s.demographics.cohorts[2].supportTotalA=4294967295u;
        s.demographics.cohorts[3].supportTotalA=4294967295u;
        s.demographics.cohorts[4].supportTotalA=4294967295u;
        s.demographics.cohorts[5].supportTotalA=4294967295u;
        s.demographics.cohorts[6].supportTotalA=4294967295u;
        s.demographics.cohorts[7].supportTotalA=4294967295u;
        s.demographics.cohorts[8].supportTotalA=4294967295u;
        s.demographics.cohorts[9].supportTotalA=4294967295u;
        s.demographics.cohorts[10].supportTotalA=4294967295u;
        s.demographics.cohorts[11].supportTotalA=4294967295u;
        s.demographics.cohorts[12].supportTotalA=4294967295u;
        s.demographics.cohorts[13].supportTotalA=4294967295u;
        s.demographics.cohorts[14].supportTotalA=4294967295u;
        s.demographics.cohorts[15].supportTotalA=4294967295u;
        s.demographics.cohorts[16].supportTotalA=4294967295u;
        s.demographics.cohorts[17].supportTotalA=4294967295u;
        s.demographics.cohorts[18].supportTotalA=4294967295u;
        s.demographics.cohorts[19].supportTotalA=4294967295u;
        s.demographics.cohorts[0].supportTotalB=4294967295u;
        s.demographics.cohorts[1].supportTotalB=4294967295u;
        s.demographics.cohorts[2].supportTotalB=4294967295u;
        s.demographics.cohorts[3].supportTotalB=4294967295u;
        s.demographics.cohorts[4].supportTotalB=4294967295u;
        s.demographics.cohorts[5].supportTotalB=4294967295u;
        s.demographics.cohorts[6].supportTotalB=4294967295u;
        s.demographics.cohorts[7].supportTotalB=4294967295u;
        s.demographics.cohorts[8].supportTotalB=4294967295u;
        s.demographics.cohorts[9].supportTotalB=4294967295u;
        s.demographics.cohorts[10].supportTotalB=4294967295u;
        s.demographics.cohorts[11].supportTotalB=4294967295u;
        s.demographics.cohorts[12].supportTotalB=4294967295u;
        s.demographics.cohorts[13].supportTotalB=4294967295u;
        s.demographics.cohorts[14].supportTotalB=4294967295u;
        s.demographics.cohorts[15].supportTotalB=4294967295u;
        s.demographics.cohorts[16].supportTotalB=4294967295u;
        s.demographics.cohorts[17].supportTotalB=4294967295u;
        s.demographics.cohorts[18].supportTotalB=4294967295u;
        s.demographics.cohorts[19].supportTotalB=4294967295u;
        s.regionalDemand.neighbours[0].quantityA=1;
        s.regionalDemand.neighbours[0].quantityB=1;
        s.regionalDemand.neighbours[1].quantityA=999;
        s.regionalDemand.neighbours[1].quantityB=3499999;
        s.regionalDemand.neighbours[2].quantityA=5000000;
        s.regionalDemand.neighbours[2].quantityB=3500000;
        break;
    case 19:
        context.crt=19;
        s.regionalDemand.quantityA=10133;
        s.regionalDemand.quantityB=1900000;
        s.regionalDemand.controlA=2;
        s.regionalDemand.controlB=3;
        s.census.period->decrease=10;
        s.regionalDemand.neighbours[0].quantityA=1;
        s.regionalDemand.neighbours[0].quantityB=1;
        s.regionalDemand.neighbours[1].quantityA=999;
        s.regionalDemand.neighbours[1].quantityB=3499999;
        s.regionalDemand.neighbours[2].quantityA=5000000;
        s.regionalDemand.neighbours[2].quantityB=3500000;
        break;
    case 20:
        context.crt=19;
        s.regionalDemand.quantityA=10133;
        s.regionalDemand.quantityB=1900000;
        s.regionalDemand.controlA=2;
        s.regionalDemand.controlB=3;
        s.census.period->decrease=1000;
        s.regionalDemand.neighbours[0].quantityA=1;
        s.regionalDemand.neighbours[0].quantityB=1;
        s.regionalDemand.neighbours[1].quantityA=999;
        s.regionalDemand.neighbours[1].quantityB=3499999;
        s.regionalDemand.neighbours[2].quantityA=5000000;
        s.regionalDemand.neighbours[2].quantityB=3500000;
        break;
    case 21:
        context.crt=43;
        s.census.period->increase=1;
        s.settings.policies=526176;
        s.demographics.selectedSupportAverageA=131;
        break;
    case 22:
        context.crt=19;
        s.regionalDemand.quantityA=10133;
        s.regionalDemand.quantityB=1900000;
        s.regionalDemand.controlA=2;
        s.regionalDemand.controlB=3;
        s.census.period->increase=4294967295u;
        s.census.period->decrease=4294967295u;
        s.settings.policies=524288;
        s.demographics.selectedSupportAverageA=101;
        s.regionalDemand.neighbours[0].quantityA=1;
        s.regionalDemand.neighbours[0].quantityB=1;
        s.regionalDemand.neighbours[1].quantityA=999;
        s.regionalDemand.neighbours[1].quantityB=3499999;
        s.regionalDemand.neighbours[2].quantityA=5000000;
        s.regionalDemand.neighbours[2].quantityB=3500000;
        break;
    case 23:
        s.census.population=1;
        s.census.period->decrease=1;
        s.demographics.cohorts[0].population=0;
        s.demographics.cohorts[1].population=0;
        s.demographics.cohorts[2].population=0;
        s.demographics.cohorts[3].population=0;
        s.demographics.cohorts[4].population=0;
        s.demographics.cohorts[5].population=0;
        s.demographics.cohorts[6].population=0;
        s.demographics.cohorts[7].population=0;
        s.demographics.cohorts[8].population=0;
        s.demographics.cohorts[9].population=0;
        s.demographics.cohorts[10].population=0;
        s.demographics.cohorts[11].population=0;
        s.demographics.cohorts[12].population=0;
        s.demographics.cohorts[13].population=0;
        s.demographics.cohorts[14].population=0;
        s.demographics.cohorts[15].population=0;
        s.demographics.cohorts[16].population=0;
        s.demographics.cohorts[17].population=0;
        s.demographics.cohorts[18].population=0;
        s.demographics.cohorts[19].population=0;
        s.demographics.cohorts[0].supportTotalA=0;
        s.demographics.cohorts[1].supportTotalA=0;
        s.demographics.cohorts[2].supportTotalA=0;
        s.demographics.cohorts[3].supportTotalA=0;
        s.demographics.cohorts[4].supportTotalA=0;
        s.demographics.cohorts[5].supportTotalA=0;
        s.demographics.cohorts[6].supportTotalA=0;
        s.demographics.cohorts[7].supportTotalA=0;
        s.demographics.cohorts[8].supportTotalA=0;
        s.demographics.cohorts[9].supportTotalA=0;
        s.demographics.cohorts[10].supportTotalA=0;
        s.demographics.cohorts[11].supportTotalA=0;
        s.demographics.cohorts[12].supportTotalA=0;
        s.demographics.cohorts[13].supportTotalA=0;
        s.demographics.cohorts[14].supportTotalA=0;
        s.demographics.cohorts[15].supportTotalA=0;
        s.demographics.cohorts[16].supportTotalA=0;
        s.demographics.cohorts[17].supportTotalA=0;
        s.demographics.cohorts[18].supportTotalA=0;
        s.demographics.cohorts[19].supportTotalA=0;
        s.demographics.cohorts[0].supportTotalB=0;
        s.demographics.cohorts[1].supportTotalB=0;
        s.demographics.cohorts[2].supportTotalB=0;
        s.demographics.cohorts[3].supportTotalB=0;
        s.demographics.cohorts[4].supportTotalB=0;
        s.demographics.cohorts[5].supportTotalB=0;
        s.demographics.cohorts[6].supportTotalB=0;
        s.demographics.cohorts[7].supportTotalB=0;
        s.demographics.cohorts[8].supportTotalB=0;
        s.demographics.cohorts[9].supportTotalB=0;
        s.demographics.cohorts[10].supportTotalB=0;
        s.demographics.cohorts[11].supportTotalB=0;
        s.demographics.cohorts[12].supportTotalB=0;
        s.demographics.cohorts[13].supportTotalB=0;
        s.demographics.cohorts[14].supportTotalB=0;
        s.demographics.cohorts[15].supportTotalB=0;
        s.demographics.cohorts[16].supportTotalB=0;
        s.demographics.cohorts[17].supportTotalB=0;
        s.demographics.cohorts[18].supportTotalB=0;
        s.demographics.cohorts[19].supportTotalB=0;
        break;
    case 24:
        context.crt=19;
        s.regionalDemand.controlA=0;
        break;
    case 25:
        context.crt=19;
        s.regionalDemand.controlA=65535;
        break;
    case 26:
        s.census.period->sectorUnits[2]=4294967295u;
        break;
    case 27:
        s.census.population=4294967295u;
        s.census.scanTotals[7]=0;
        break;
    case 28:
        s.census.population=4294967295u;
        s.census.scanTotals[7]=1;
        break;
    case 29:
        s.census.population=1;
        s.census.scanTotals[7]=858993459;
        break;
    }
    return context;
}
RegionalNoticeInputs Inputs(const Context& c)
{
    NoticePriorities priorities{};for(unsigned j=0;j<80;++j)priorities[j]=static_cast<std::int16_t>(int((j*3)%17)-8);
    return RegionalNoticeInputs{priorities,c.disabled,c.suppressed};
}
unsigned Fingerprint(const SimulationState& s,const Random& r)
{
    unsigned h=2166136261u;const auto add=[&](unsigned v,unsigned n){while(n--){h=(h^(v&255))*16777619u;v>>=8;}};
    const auto& region=s.regionalDemand;add(region.quantityA,4);add(region.quantityB,4);add(region.controlA,2);add(region.controlB,2);
    for(const auto& n:region.neighbours)add(n.quantityA,4);for(const auto& n:region.neighbours)add(n.quantityB,4);
    for(const auto& n:s.messages.notices){for(auto w:n.words)add(w,2);for(auto b:n.bytes)add(b,1);}
    for(const auto& i:s.industries)add(i.smoothedDemand,2);for(const auto& i:s.industries)add(i.taxRatePercent,2);for(const auto& i:s.industries)add(i.quantity,4);
    add(s.feedback.pollutionIndustryModifier,2);add(s.feedback.industryPeakModifier,2);
    for(const auto& c:s.demographics.cohorts)add(c.population,4);for(const auto& c:s.demographics.cohorts)add(c.supportTotalA,4);for(const auto& c:s.demographics.cohorts)add(c.supportTotalB,4);
    add(s.census.period->increase,4);add(s.census.period->decrease,4);add(s.demographics.selectedPopulationPercent,4);add(s.demographics.selectedSupportAverageA,4);add(s.demographics.selectedSupportAverageB,4);
    add(r.State().crt,4);add(r.State().feedback,4);return h;
}
int NativeCases()
{
#ifdef SC2K_DEMO_DIR
    // Independent native476-byte outputs, including cross-kernel shared state.
    const unsigned expected[]={0x992DD7A7u,0x5C230518u,0xFBC8753Cu,0xD57F15B1u,0x93468DB5u,0xDAA22020u,
        0xC8CA325Du,0x5BFC7DEAu,0x69FAA3CCu,0x4AA85C49u,0xEADC47CEu,0x06DAE956u,
        0x9C17712Eu,0x6B1B9361u,0xA760950Eu,0x2DEA9BB2u,0x5E08BCEAu,0xDA84BE65u,
        0x3E47A5D3u,0x4E9FCF27u,0x98CB34BAu,0xBF0E495Fu,0xEDAD0BB2u,0u,
        0u,0u,0u,0u,0u,0u};
    for(unsigned c=0;c<30;++c){
        auto s=std::make_unique<SimulationState>();const auto context=Fixture(*s,c);Random r({0x12345678,context.crt,context.feedback});
        const auto before=Fingerprint(*s,r),population=s->census.population;std::string error;
        const bool ok=UpdateDemographicState(*s,r,context.base,context.elapsed,Inputs(context),error);
        if(c>=23){CHECK(!ok);CHECK(!error.empty());CHECK(Fingerprint(*s,r)==before);}
        else {CHECK(ok);CHECK(error.empty());if(Fingerprint(*s,r)!=expected[c]){std::fprintf(stderr,"case%u: %08X != %08X\n",c,Fingerprint(*s,r),expected[c]);return 1;}}
        CHECK(s->treasury==-99);CHECK(s->census.population==population);CHECK(s->regionalDemand.previousSectorTotal==987654);CHECK(r.State().game==0x12345678);
        for(const auto& n:s->regionalDemand.neighbours){CHECK(n.quantityC==0xdeadbeef);CHECK(n.kind==123);}
    }
#else
    auto s=std::make_unique<SimulationState>();const auto context=Fixture(*s,0);Random r({1,context.crt,context.feedback});const auto before=Fingerprint(*s,r);std::string error;
    CHECK(!UpdateDemographicState(*s,r,context.base,context.elapsed,Inputs(context),error));CHECK(!error.empty());CHECK(Fingerprint(*s,r)==before);
#endif
    return 0;
}
int FailedLaterStage()
{
    auto s=std::make_unique<SimulationState>();const auto c=Fixture(*s,1);Random r({1,c.crt,c.feedback});const auto before=Fingerprint(*s,r);std::string error;
    CHECK(!UpdateDemographicState(*s,r,0,0,Inputs(c),error));CHECK(!error.empty());CHECK(Fingerprint(*s,r)==before);
    const RegionalNoticeInputs absent{std::nullopt,0,0};
    CHECK(!UpdateDemographicState(*s,r,c.base,c.elapsed,absent,error));CHECK(!error.empty());CHECK(Fingerprint(*s,r)==before);return 0;
}
}
int main(){return NativeCases()||FailedLaterStage();}
