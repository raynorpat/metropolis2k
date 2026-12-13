#pragma once
#include "sim/CityModel.h"
#include <optional>
#include <vector>

namespace sc2k::sim {
class SimulationState;
class Random;
enum class FacilityKind { Coal, Hydro, Oil, Gas, Nuclear, Wind, Solar, Microwave, Fusion,
                         Pump, Tower, Treatment, Desalination,
                         Mayor, CityHall, Statue, Dome, Plymouth, Forest, Darco, Launch,
                         Bus, RailDepot, SubwayStation, School, College, Library, Museum,
                         Police, Fire, Hospital, Prison, SmallPark, BigPark, Zoo, Stadium, Marina };
struct FacilitySite { FacilityKind kind; int x,y; };
struct FacilitySpec {
    const char* name;
    int id, size, cost;
    int group, choice;
};
std::optional<FacilityKind> FacilityChoice(int group,int choice);
const FacilitySpec* FacilityOption(const SimulationState&,FacilityKind);
std::optional<std::vector<int>> FacilityFootprint(const CityModel&,const SimulationState&,FacilitySite);
// Only invoked on a private session candidate.
enum class FacilityPlacement { Placed, Blocked, Opposed };
FacilityPlacement PlaceFacility(CityModel&,SimulationState&,Random&,FacilitySite,unsigned year,bool australian);
}
