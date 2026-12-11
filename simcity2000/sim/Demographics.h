#pragma once
#include "sim/Regional.h"
#include <cstdint>
#include <string>
namespace sc2k::sim {
class SimulationState;
class Random;
// Complete native00459429. Calendar values come from the live clock; notice
// availability/suppression inputs remain explicit. Publishes all three kernels
// and both consumed RNG streams together, including failures in later stages.
// This function does not itself complete or enable the full phase21 callback.
bool UpdateDemographicState(SimulationState& state,Random& random,
    std::int16_t baseYear,std::int16_t elapsedYears,const RegionalNoticeInputs& notices,std::string& error);
}
