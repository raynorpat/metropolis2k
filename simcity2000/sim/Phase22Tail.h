#pragma once
#include "sim/Terminal.h"
#include <array>
#include <cstdint>
namespace sc2k::sim {
class SimulationState;
struct ScenarioGoals
{
    std::uint32_t minimumPopulation=0;
    std::array<std::int32_t,3> minimumAccountAmounts{};
    std::int32_t minimumBalance=0; // Signed low32(treasury - raw bond count).
    std::uint32_t minimumLandValue=0;
    std::int16_t minimumSupportB=0,minimumSupportA=0; // Sign-extended, then unsigned comparison.
    std::array<std::int32_t,3> maximumStatistics{}; // Pollution/crime/traffic; only positive caps apply.
    std::array<std::uint8_t,2> buildingIds{}; // Zero disables that criterion.
    std::array<std::int16_t,2> minimumBuildingCounts{};
};
struct ScenarioProgression
{
    std::uint16_t countdown=0; // Native004B551C, explicit word wrap on failure.
    ScenarioGoals goals;
};
struct TerminalInvocation
{
    std::int16_t code=0;
    TerminalEffects effects;
};
struct Phase22TailEffects
{
    std::array<TerminalInvocation,2> invocations{};
    unsigned count=0; // Scenario result first, independent bankruptcy result second.
};
// Complete numeric0040EEF9..0040F059 plus ending callbacks. Goal inputs are
// explicit runtime owners; this does not decode scenario files or choose UI
// policy. Simulation data/goals are read-only. Only countdown and terminal
// runtime change. The enclosing step must stage these owners and consume the
// returned requests once after commit; this alone does not enable phase22.
Phase22TailEffects UpdatePhase22Tail(const SimulationState& state,
    ScenarioProgression& scenario,TerminalRuntime& runtime) noexcept;
}
