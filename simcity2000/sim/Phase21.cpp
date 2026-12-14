#include "sim/Phase21.h"
#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include "sim/Demographics.h"
#include "sim/History.h"
#include <memory>
#include <utility>

namespace sc2k::sim {
bool UpdatePhase21(CityModel& city,SimulationState& state,Random& random,
    const Phase21Environment& environment,const AdvisoryInputs& notices,
    UnlockEffects& effects,std::string& error)
{
    auto nextCity=std::make_unique<CityModel>(city);
    auto nextState=std::make_unique<SimulationState>(state);
    Random next(random.State());UnlockEffects nextEffects;
    if(!UpdateMonthlyCallback(*nextCity,*nextState,next,environment.callback,notices,nextEffects,error)||
       !UpdateDemographicState(*nextState,next,environment.callback.baseYear,
                               environment.callback.elapsedYears,notices.insertion,error)||
       !UpdateGraphHistory(*nextState,environment.month,environment.callback.elapsedYears,error))return false;
    city=std::move(*nextCity);state=std::move(*nextState);random=next;effects=nextEffects;
    error.clear();return true;
}
}
