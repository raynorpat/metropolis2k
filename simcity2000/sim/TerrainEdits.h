#pragma once
#include "sim/SimulationSession.h"

namespace sc2k::sim {
bool RepairNetwork(CityModel&,SimulationState&,int x,int y,bool below,std::string& error);
// Operates on the session's private candidate. Discard on any rejection.
EditResult ApplyTerrainEdit(CityModel&,SimulationState&,Random&,DirtyRedrawRuntime&,
    const NeighbourNameRecords&,const std::vector<MarkerSpriteMetrics>&,EditRequest);
}
