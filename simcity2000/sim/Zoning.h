#pragma once
#include "sim/CityModel.h"

namespace sc2k::sim {
class SimulationState;
struct ZoneDrag {
    int zone; // Low XZON nibble. Zero removes zoning.
    int x,y,endX,endY;
    bool moved=false; // Also true when the pointer returned to its anchor.
};
bool ZoneEligible(const CityModel&,int x,int y);
// Missing for an invalid choice, anchor or endpoint. Zero is a valid empty drag.
std::optional<int> ZonePrice(const CityModel&,ZoneDrag);
// Only for a priced, admitted session candidate.
bool WriteZone(CityModel&,SimulationState&,ZoneDrag);
}
