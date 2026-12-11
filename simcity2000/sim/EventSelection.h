#pragma once
#include "sim/OriginalTables.h"
#include <string>
namespace sc2k::sim {
struct CityModel;
class SimulationState;
class Random;
struct EventSelectionRuntime
{
    std::int32_t x=0,y=0; // Native004B3658/5C, independent of saved viewport.
};
struct EventSelectionEffects
{
    std::uint32_t crtDraws=0,feedbackDraws=0;
    std::optional<std::uint16_t> queued; // Only a newly written pending event.
};
// Original004626DD tail after status refresh, through004629FD. Selects pending
// events and locations; it does not execute disaster physics. Elapsed steps
// are native signed32, difficulty is a signed interpretation of its saved word.
// Missing tables/XPLT fail only when reached. Pollution selection with no accepted
// cell reads uninitialized native coordinates and is explicitly rejected.
// Pending event, location, all random streams and effects publish atomically.
bool UpdateEventSelection(const CityModel& city,SimulationState& state,Random& random,
    EventSelectionRuntime& runtime,std::int32_t elapsedSteps,const std::optional<EventDivisors>& divisors,
    EventSelectionEffects& effects,std::string& error);
}
