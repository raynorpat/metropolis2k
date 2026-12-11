#include "sim/MonthlyCallback.h"
#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include "sim/SimulationCallbacks.h"
#include "sim/Demand.h"
#include "sim/TerrainEvolution.h"
#include "sim/Weather.h"
#include <memory>
#include <utility>

namespace sc2k::sim {
bool UpdateMonthlyCallback(CityModel& city,SimulationState& state,Random& random,
    const MonthlyCallbackEnvironment& environment,const AdvisoryInputs& notices,
    UnlockEffects& effects,std::string& error)
{
    auto nextCity=std::make_unique<CityModel>(city);
    auto nextState=std::make_unique<SimulationState>(state);
    Random next(random.State());UnlockEffects nextEffects;
    Phase21MusicCallback(next,environment.liveSpeed,environment.playbackState);
    if(!FinalizeCensusAndDemand(*nextState,error)||
       !UpdateTerrainTiles(*nextCity,*nextState,next,error)||
       !UpdateAdvisories(*nextState,next,notices,error)||
       !UpdateScheduledUnlocks(*nextState,next,environment.baseYear,environment.elapsedYears,
                              notices.insertion,nextEffects,error)||
       !UpdateWeather(nextState->weather,next,environment.season,error))return false;
    city=std::move(*nextCity);state=std::move(*nextState);random=next;effects=nextEffects;
    error.clear();return true;
}
}
