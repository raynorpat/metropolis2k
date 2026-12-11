#include "sim/SimulationSchedule.h"
#include "sim/SimulationState.h"
#include "sim/Power.h"
#include "sim/Water.h"
#include "sim/Statistics.h"
#include "sim/Traffic.h"

namespace sc2k::sim {
const char* PhaseEntry(unsigned phase)
{
    if (phase>=3 && phase<=18) return "00429D26";
    switch (phase) {
    case 0:return "004091CB";
    case 1:return "00458117";
    case 2:return "0045AD35";
    case 19:return "00449DD0";
    case 20:return "00454F2E";
    case 21:return "00458959";
    case 22:return "0040EE54"; // Conditional milestone/scenario/failure case, not a function entry.
    case 23:return "00497662";
    case 24:return "00407FB7";
    default:return "invalid phase";
    }
}

bool ExecuteSimulationPhase(unsigned phase, CityModel& city, SimulationState& state,
    StatisticsScratch& scratch,Random& random, std::string& error)
{
    if(phase==21||phase==22||phase==23||phase==24){error="Simulation phase"+std::to_string(phase)+" requires an explicit runtime environment";return false;}
    if (phase!=1 && phase!=2 && phase!=19 && phase!=20) {
        error="Simulation phase "+std::to_string(phase)+" ("+PhaseEntry(phase)+") is not implemented";
        return false;
    }
    if (!state.utilities) {
        error="Simulation utilities have not been initialized";
        return false;
    }
    if (phase==2) return RefreshStatistics(city,state,scratch,error);
    if (phase==19) return DecayTraffic(city,state,error);
    if (phase==1) {
        const auto power=RebuildPower(city,state,random,error);
        if (!power) return false;
        state.utilities->powerCapacity=power->unboostedCapacity;
        state.utilities->powerMetric=power->loadMetricPercent;
    } else {
        const auto water=RebuildWater(city,state);
        state.utilities->waterSupply=water.rawSupply;
        state.utilities->waterMetric=water.nativeMetric;
        state.feedback.waterCapacityPredicate=water.capacityPredicate;
    }
    error.clear();return true;
}
bool ExecuteSimulationPhase(unsigned phase,CityModel& city,SimulationState& state,
    StatisticsScratch& scratch,Random& random,const Phase21Environment& environment,
    const AdvisoryInputs& notices,UnlockEffects& effects,std::string& error)
{
    if(phase==21)return UpdatePhase21(city,state,random,environment,notices,effects,error);
    if(!ExecuteSimulationPhase(phase,city,state,scratch,random,error))return false;
    effects={};return true;
}
} // namespace sc2k::sim
