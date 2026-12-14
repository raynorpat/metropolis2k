#pragma once
#include "sim/CityAdvice.h"
#include "sim/EventSelection.h"
#include <vector>
namespace sc2k::sim {
enum class Phase24EventKind : std::uint8_t {
    RefreshToolbar, RefreshPanel, SetAdvice, RefreshStatus
};
struct Phase24Event
{
    Phase24EventKind kind=Phase24EventKind::RefreshToolbar;
    std::uint16_t value=0; // Raw selector for RefreshPanel.
};
struct Phase24StatusSnapshot
{
    std::int32_t treasury=0;
    std::uint32_t activeEvent=0;
    std::uint16_t eventType=0;
    std::uint8_t weather=0;
};
struct Phase24Effects
{
    CityAdviceEffects advice;
    Phase24StatusSnapshot status; // Simulation inputs at the status step, before event selection.
    EventSelectionEffects selection;
    std::vector<Phase24Event> events;
};
// Original phase24 ordering, with UI work returned as ordered intents. The
// adapter supplies its own stock controls, tool strings, keyboard/app state and
// resources. RefreshStatus uses this snapshot and advice, not a later city.
// Deferred F6 paint can alter live statistics mode for a later attempt.
// Advice notices, pending event, location, random streams and effects commit
// together; city and unrelated simulation fields are read-only.
bool UpdatePhase24(const CityModel& city,SimulationState& state,Random& random,
    EventSelectionRuntime& runtime,std::int32_t elapsedSteps,
    const std::optional<CityAdviceTables>& adviceTables,const NoticeInsertionInputs& notices,
    const std::optional<EventDivisors>& divisors,Phase24Effects& effects,std::string& error);
}
