#include "sim/Phase22Tail.h"
#include "sim/SimulationState.h"

namespace sc2k::sim {
namespace {
std::int32_t Signed(std::uint32_t v)
{
    return v<0x80000000u?static_cast<std::int32_t>(v):-1-static_cast<std::int32_t>(0xffffffffu-v);
}
}
Phase22TailEffects UpdatePhase22Tail(const SimulationState& state,
    ScenarioProgression& scenario,TerminalRuntime& runtime) noexcept
{
    Phase22TailEffects output;
    const auto terminal=[&](std::int16_t code){
        auto& call=output.invocations[output.count++];call.code=code;call.effects=ApplyTerminalCallback(runtime,code);
    };
    if(runtime.scenarioActive!=0){
        const auto& g=scenario.goals;
        const auto balance=Signed(static_cast<std::uint32_t>(state.treasury)-state.bondCount);
        bool satisfied=state.census.population>=g.minimumPopulation&&
            state.accounts[0].amount>=g.minimumAccountAmounts[0]&&
            state.accounts[1].amount>=g.minimumAccountAmounts[1]&&
            state.accounts[2].amount>=g.minimumAccountAmounts[2]&&
            balance>=g.minimumBalance&&state.statistics.landValue>=g.minimumLandValue&&
            state.demographics.selectedSupportAverageB>=static_cast<std::uint32_t>(static_cast<std::int32_t>(g.minimumSupportB))&&
            state.demographics.selectedSupportAverageA>=static_cast<std::uint32_t>(static_cast<std::int32_t>(g.minimumSupportA));
        const std::uint32_t statistics[]={state.statistics.pollution,state.statistics.crime,state.statistics.traffic};
        for(unsigned i=0;i<3;++i)if(g.maximumStatistics[i]>0&&statistics[i]>static_cast<std::uint32_t>(g.maximumStatistics[i]))satisfied=false;
        for(unsigned i=0;i<2;++i)if(g.buildingIds[i]!=0&&state.buildingTileCounts[g.buildingIds[i]]<g.minimumBuildingCounts[i])satisfied=false;
        if(satisfied)terminal(1);
        else {scenario.countdown=static_cast<std::uint16_t>(scenario.countdown-1u);if(scenario.countdown==0)terminal(0);}
    }
    // Independent guard: even a preceding success/failure can be followed by
    // bankruptcy in the same original dispatcher call. Equality is not enough.
    if(state.treasury < -100000)terminal(2);
    return output;
}
}
