#pragma once
#include "sim/SimulationSession.h"

namespace sc2k::sim {
// Operates on the session's private candidate. Discard on any rejection.
EditResult ApplyTerrainEdit(CityModel&,SimulationState&,Random&,DirtyRedrawRuntime&,
    const NeighbourNameRecords&,const std::vector<MarkerSpriteMetrics>&,EditRequest);
}
