#include "sim/Phase22.h"
namespace sc2k::sim {
bool UpdatePhase22(CityModel& city,SimulationState& state,Random& random,
    std::uint32_t answer,const NoticeInsertionInputs& notices,
    ScenarioProgression& scenario,TerminalRuntime& runtime,
    Phase22Effects& effects,std::string& error)
{
    Phase22Effects output;
    // Milestone progression stages all fallible work. The remaining tail is
    // noexcept and has no allocations, table requirements or failure branch.
    if(!UpdateMilestoneProgression(city,state,random,answer,notices,output.milestone,error))return false;
    output.terminal=UpdatePhase22Tail(state,scenario,runtime);
    effects=output;error.clear();return true;
}
}
