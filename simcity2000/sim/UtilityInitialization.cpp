#include "sim/UtilityInitialization.h"
#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include "sim/MapLayers.h"
#include "sim/Power.h"
#include "sim/Water.h"
#include "sim/TerrainSupport.h"
#include "sim/Random.h"

#include <memory>
#include <utility>

namespace sc2k::sim {
bool InitializeUtilityState(CityModel& city, SimulationState& state,
    StatisticsScratch& scratch, Random& random, std::string& error)
{
    if (state.bondCount>state.bondInterestRates.size()) {
        error="Initial utilities: bond count exceeds retained records";
        return false;
    }
    auto candidateCity=std::make_unique<CityModel>(city);
    auto candidateState=std::make_unique<SimulationState>(state);
    auto candidateScratch=std::make_unique<StatisticsScratch>(scratch);
    Random candidateRandom(random.State());
    UtilityState utilities;
    for (std::size_t i=0;i<city.xbld.size();++i) {
        const auto tile=city.xbld[i];
        if (city.xtxt && (*city.xtxt)[i]==0xfa &&
            ((tile>=0x1d && tile<0x2c) || (tile>=0x3f && tile<0x47) ||
             tile==0x4b || tile==0x4c || (tile>=0x5d && tile<0x61)))
            ++utilities.markedTransportTiles;
    }
    // utilities' native004B11A0/11A4/1200 counters reset before service rebuilds.
    const auto power=RebuildPower(*candidateCity,*candidateState,candidateRandom,error);
    if (!power) return false;
    utilities.powerCapacity=power->unboostedCapacity;
    utilities.powerMetric=power->loadMetricPercent;
    const auto water=RebuildWater(*candidateCity,*candidateState);
    utilities.waterSupply=water.rawSupply;utilities.waterMetric=water.nativeMetric;
    candidateState->feedback.waterCapacityPredicate=water.capacityPredicate;
    utilities.activeTiles=AccumulateTerrainSupport(*candidateCity,*candidateScratch);
    candidateState->bondInterestRateSum=0;
    for (std::size_t i=0;i<candidateState->bondCount;++i)
        candidateState->bondInterestRateSum+=candidateState->bondInterestRates[i];
    // Native004D0540/004B1FA8 reset after terrain. The validated bond sum fits int32.
    candidateState->utilities=utilities;
    city.xbit=candidateCity->xbit;
    state=std::move(*candidateState);
    scratch=std::move(*candidateScratch);
    random=candidateRandom;
    error.clear();
    return true;
}
} // namespace sc2k::sim
