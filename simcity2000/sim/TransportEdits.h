#pragma once
#include "sim/CityModel.h"
#include <optional>
#include <vector>

namespace sc2k::sim {
class SimulationState;
enum class TransportTool { Road, Rail, Subway, Tunnel, Link, PowerLine, Pipe, Highway, Ramp };
struct TransportDrag {
    TransportTool tool;
    int x,y,endX,endY;
    int bridgeType=-1;
};
struct TransportRoute {
    std::vector<int> tiles;
    int charge=0;
    int direction=0;
    bool bridge=false;
    int bridgeType=-1;
    bool reinforced=false;
};
// Shared by the active-view preview and the session's release-time quote.
std::optional<TransportRoute> PlanTransport(const CityModel&,const SimulationState&,TransportDrag);
// Only for a private session candidate and a route planned against that snapshot.
bool WriteTransport(CityModel&,SimulationState&,TransportTool,const TransportRoute&);
}
