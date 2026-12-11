#pragma once
#include "sim/Advisories.h"
#include "sim/Availability.h"
#include <cstdint>
#include <string>

namespace sc2k::sim {
struct CityModel;
class SimulationState;
class Random;
struct MonthlyCallbackEnvironment
{
    std::int16_t liveSpeed;
    std::uint32_t playbackState;
    std::int16_t baseYear,elapsedYears,season;
};
// Complete original00458959, including opening music RNG and numeric UI effects.
// Environment snapshots come from the live clock/playback owner. Advisory
// resource/option inputs are explicit. Commits city, state, RNG and effects
// together. The dispatcher subsequently runs demographics and graph history;
// this callback alone does not complete phase21 or perform annual finance.
bool UpdateMonthlyCallback(CityModel& city,SimulationState& state,Random& random,
    const MonthlyCallbackEnvironment& environment,const AdvisoryInputs& notices,
    UnlockEffects& effects,std::string& error);
}
