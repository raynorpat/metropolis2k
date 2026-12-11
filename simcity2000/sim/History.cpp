#include "sim/History.h"
#include "sim/SimulationState.h"
#include <algorithm>
#include <memory>
#include <utility>

namespace sc2k::sim {
namespace {
std::int32_t Signed(std::uint32_t value)
{
    return value<=0x7fffffffu ? static_cast<std::int32_t>(value) :
        -1-static_cast<std::int32_t>(0xffffffffu-value);
}
int SignedShort(std::uint16_t value) {return value<32768 ? int(value) : int(value)-65536;}
}
bool UpdateGraphHistory(SimulationState& state,unsigned month,std::int16_t elapsedYear,std::string& error)
{
    if(month>11) {error="History month must be0..11";return false;}
    if(!state.census.period || !state.utilities || !state.graphMaxima) {
        error="History requires census totals, utility state and graph maxima";return false;
    }
    const auto inventory=static_cast<std::uint32_t>(state.accounts[10].amount)+
        static_cast<std::uint32_t>(state.accounts[11].amount)+static_cast<std::uint32_t>(state.accounts[12].amount)+1u;
    const auto active=static_cast<std::uint32_t>(SignedShort(state.utilities->activeTiles)/4+1);
    const auto occupied=state.census.scanTotals[0]+state.census.scanTotals[7]+1u;
    if(inventory==0 || active==0 || occupied==0) {
        error="History native divisor is zero";return false;
    }
    auto candidate=std::make_unique<SimulationState>(state);
    auto& graph=candidate->graphHistory;auto& maxima=*candidate->graphMaxima;
    for(auto& row:graph) for(int i=11;i>0;--i) row[i]=row[i-1];
    int facilityTiles=0;
    for(int id=0xfb;id<=0xfe;++id) facilityTiles+=candidate->buildingTileCounts[id];
    const auto facilities=facilityTiles/16;
    const std::uint32_t bonus=facilities>140 ? static_cast<std::uint32_t>((facilities-140)*20000) : 0;
    const auto supplement=candidate->feedback.native004B20C4+bonus;
    graph[0][0]=Signed(candidate->census.scanTotals[0]*10u+supplement);
    for(int sector=0;sector<3;++sector) {
        const int divisor=sector==0 ? 2 : 4;
        graph[sector+1][0]=Signed(candidate->census.period->sectorUnits[sector]*10u+
            static_cast<std::uint32_t>(Signed(supplement)/divisor));
    }
    const auto populationMaximum=std::max(maxima[0],graph[0][0]);
    for(int i=0;i<4;++i) maxima[i]=populationMaximum;
    graph[4][0]=Signed(candidate->statistics.traffic/inventory);
    graph[5][0]=Signed(candidate->statistics.pollution/active);
    graph[6][0]=Signed(candidate->statistics.landValue/active);
    graph[7][0]=Signed(candidate->statistics.crime/active);
    std::int32_t scoreMaximum=0;
    for(int i=4;i<8;++i) scoreMaximum=std::max({scoreMaximum,maxima[i],graph[i][0]});
    for(int i=4;i<8;++i) maxima[i]=scoreMaximum;
    graph[8][0]=Signed(100u-candidate->utilities->powerMetric);
    graph[9][0]=Signed(100u-candidate->utilities->waterMetric);
    graph[10][0]=Signed(candidate->demographics.selectedSupportAverageB);
    graph[11][0]=Signed(candidate->demographics.selectedSupportAverageA);
    candidate->support.native004B31F8=(candidate->census.scanTotals[7]*100u)/occupied;
    graph[12][0]=Signed(candidate->support.native004B31F8);
    graph[13][0]=Signed(candidate->regionalDemand.quantityB);
    graph[14][0]=Signed(candidate->regionalDemand.quantityA);
    graph[15][0]=SignedShort(candidate->regionalDemand.controlA);
    for(int i=8;i<16;++i) maxima[i]=std::max(maxima[i],graph[i][0]);
    maxima[13]=std::max(maxima[13],maxima[14]);
    if(month==0 || month==6) for(auto& row:graph) {
        for(int i=31;i>12;--i) row[i]=row[i-1];row[12]=row[0];
    }
    if(month==0 && elapsedYear%5==0) for(auto& row:graph) {
        for(int i=51;i>32;--i) row[i]=row[i-1];row[32]=row[0];
    }
    state=std::move(*candidate);error.clear();return true;
}
}
