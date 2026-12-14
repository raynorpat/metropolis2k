#pragma once
#include "sim/Milestones.h"
#include "sim/Phase22Tail.h"
namespace sc2k::sim {
struct Phase22Effects
{
    MilestoneEffects milestone; // All milestone requests precede terminal invocations.
    Phase22TailEffects terminal;
};
// Complete numeric0040EE54..0040F059. The special-area answer is resolved
// explicitly before invocation. This does not choose UI policy, suspend a
// session or publish requests. The caller consumes effects once after commit.
// Failure preserves every owner/effect. Success includes both ordered ending
// callbacks when scenario completion/failure is followed by bankruptcy.
bool UpdatePhase22(CityModel& city,SimulationState& state,Random& random,
    std::uint32_t answer,const NoticeInsertionInputs& notices,
    ScenarioProgression& scenario,TerminalRuntime& runtime,
    Phase22Effects& effects,std::string& error);
}
