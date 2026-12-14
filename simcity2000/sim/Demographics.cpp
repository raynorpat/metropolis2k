#include "sim/Demographics.h"
#include "sim/Industry.h"
#include "sim/Cohorts.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include <memory>
#include <utility>

namespace sc2k::sim {
bool UpdateDemographicState(SimulationState& state,Random& random,
    std::int16_t baseYear,std::int16_t elapsedYears,const RegionalNoticeInputs& notices,std::string& error)
{
    auto candidate=std::make_unique<SimulationState>(state);Random next(random.State());
    if(!UpdateRegionalState(*candidate,next,notices,error)||
       !UpdateIndustryState(*candidate,next,baseYear,elapsedYears,error)||
       !UpdateCohortPopulation(*candidate,next,error))return false;
    state=std::move(*candidate);random=next;error.clear();return true;
}
}
