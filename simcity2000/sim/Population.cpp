#include "sim/Population.h"
#include "sim/SimulationState.h"

namespace sc2k::sim {
void FinalizeCensus(SimulationState& state)
{
    auto& census=state.census;
    std::uint32_t total=0;
    for(unsigned i=1;i<=6;++i) total+=census.scanTotals[i];
    const auto population=total*10u;
    CensusPeriod period;
    if(population<census.population) period.decrease=census.population-population;
    else period.increase=population-census.population;
    for(unsigned i=0;i<3;++i) period.sectorUnits[i]=census.scanTotals[1+i*2]+census.scanTotals[2+i*2];
    census.scanTotals[0]=total;census.population=population;
    census.populationAccumulator+=population;census.period=period;
}
}
