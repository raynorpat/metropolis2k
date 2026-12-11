#pragma once

#include <string>
#include "sim/Phase21.h"

namespace sc2k::sim {
struct CityModel;
class SimulationState;
class Random;
class StatisticsScratch;

// Native first root for diagnostics. Compound phases retain their full future gate.
const char* PhaseEntry(unsigned phase);
// Only recovered, implemented phases may succeed. No substitute/no-op pass path.
// Resumable phase22 and transactional phase23 dispatch live in SimulationSession; these stateless
// overloads cannot substitute for those runtime owners.
bool ExecuteSimulationPhase(unsigned phase, CityModel& city, SimulationState& state,
    StatisticsScratch& scratch,Random& random, std::string& error);
// Explicit phase21 invocation. Non-phase21 successes clear effects; failures
// leave the caller's effect value unchanged. No implicit playback/notice policy.
bool ExecuteSimulationPhase(unsigned phase,CityModel& city,SimulationState& state,
    StatisticsScratch& scratch,Random& random,const Phase21Environment& environment,
    const AdvisoryInputs& notices,UnlockEffects& effects,std::string& error);
} // namespace sc2k::sim
