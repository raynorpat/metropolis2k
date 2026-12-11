#include "sim/Phase24.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include <memory>
#include <utility>
namespace sc2k::sim {
bool UpdatePhase24(const CityModel& city,SimulationState& state,Random& random,
    EventSelectionRuntime& runtime,std::int32_t elapsedSteps,
    const std::optional<CityAdviceTables>& adviceTables,const NoticeInsertionInputs& notices,
    const std::optional<EventDivisors>& divisors,Phase24Effects& effects,std::string& error)
{
    auto candidate=std::make_unique<SimulationState>(state);
    Random next(random.State());auto location=runtime;Phase24Effects output;
    output.events={{Phase24EventKind::RefreshToolbar,0},
        {Phase24EventKind::RefreshPanel,0xf6},{Phase24EventKind::RefreshPanel,0x9d}};
    if(!UpdateCityAdvice(*candidate,next,adviceTables,notices,output.advice,error))return false;
    output.events.push_back({Phase24EventKind::SetAdvice,0});
    output.status={candidate->treasury,candidate->events.active,candidate->events.last,candidate->weather.condition};
    output.events.push_back({Phase24EventKind::RefreshStatus,0});
    if(!UpdateEventSelection(city,*candidate,next,location,elapsedSteps,divisors,output.selection,error))return false;
    state.messages=std::move(candidate->messages);state.events.pending=candidate->events.pending;
    random=next;runtime=location;effects=std::move(output);error.clear();return true;
}
}
