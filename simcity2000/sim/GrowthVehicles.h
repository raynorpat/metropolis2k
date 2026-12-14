#pragma once
#include "sim/EntityTransport.h"
namespace sc2k::sim {
class SimulationState;
// Native signed normal-count quota: ED/4 or F8/9. Other IDs have none.
std::optional<std::int16_t> GrowthVehicleQuota(const SimulationState& state,std::uint8_t building);
// Complete selected zone0 ED/F8 paths of00429D26 through the next tile.
// Owns the initial Feedback(128) and powered-only Feedback(4); a full scan
// must not pre-draw either. Real neighbor callbacks own their additional draws.
// Nonzero zones/IDs<1D skip. Other zone0 IDs reject: their maintenance is separate.
// Errors roll back parent draws plus actual child-owned maps/counters/streams.
bool UpdateGrowthVehicleTile(CityModel& city,const SimulationState& state,
    EntityCreationRuntime& vehicles,Random& random,std::int16_t x,std::int16_t y,
    const EntityTransportTables* tables,std::string& error);
}
