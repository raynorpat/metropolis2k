#include "sim/Traffic.h"
#include "sim/CityModel.h"
#include "sim/SimulationState.h"
namespace sc2k::sim {
bool DecayTraffic(CityModel& city,SimulationState& state,std::string& error)
{
    if(!city.xtrf) {error="Traffic decay requires XTRF";return false;}
    auto next=*city.xtrf;std::uint32_t total=0;
    for(auto& value:next) {value=static_cast<std::uint8_t>(value-(value>>2));total+=value;}
    city.xtrf=next;state.statistics.traffic=total;error.clear();return true;
}
}
