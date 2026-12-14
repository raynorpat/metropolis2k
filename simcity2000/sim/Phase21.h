#pragma once
#include "sim/MonthlyCallback.h"

namespace sc2k::sim {
struct Phase21Environment
{
    MonthlyCallbackEnvironment callback;
    unsigned month; // Native month0..11 from the same live clock snapshot.
};
// Actual dispatcher0040EE40 order: complete00458959,00459429,0040F3DC.
// All three calls share RNG/state, including advisories' old graph heads and
// history's new demographic summaries. Publishes city/state/RNG/effects only
// after all three succeed. Environment/notice inputs are supplied explicitly.
bool UpdatePhase21(CityModel& city,SimulationState& state,Random& random,
    const Phase21Environment& environment,const AdvisoryInputs& notices,
    UnlockEffects& effects,std::string& error);
}
