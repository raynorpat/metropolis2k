#pragma once
#include "sim/Disaster.h"
#include <functional>

namespace sc2k::sim {
// Operates on the session's private candidate. Discard it on failure.
using RaiseTerrain=std::function<bool(int,int)>;
bool UpdateDisasterEffects(CityModel&,SimulationState&,Random&,EventSelectionRuntime&,
    DisasterRuntime&,bool launch,bool motion,bool scan,std::string& error,const RaiseTerrain& raise={});
bool HasDisasterMotion(const CityModel&);
bool DisasterMotionDue(DisasterRuntime&,std::uint32_t now);
}
