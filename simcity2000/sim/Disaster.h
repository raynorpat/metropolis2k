#pragma once
#include "sim/EventSelection.h"
#include <array>
#include <vector>

namespace sc2k::sim {
enum class Disaster : std::uint16_t {
    Fire=1, Flood=2, Riot=3, Earthquake=6, Tornado=7, Monster=8, Hurricane=16, AirCrash=18
};
struct DisasterStart {
    std::uint16_t type=0;
    std::array<EventSelectionRuntime,3> targets{};
    unsigned count=0;
};
struct DisasterRuntime {
    DisasterStart start;
    unsigned floodTicks=0, hurricaneTicks=0, damage=0, scans=0;
    std::optional<std::uint32_t> nextMotion;
    std::array<std::uint8_t,3> riotMarkers{};
    std::optional<EventSelectionRuntime> fireCentre;
    std::array<unsigned,3> capacity{}, cursor{};
    std::array<std::array<int,39>,3> deployed{};
    std::array<bool,3> warned{};
    // Coalesced one-shot requests from the latest completed emergency frame.
    std::vector<int> sounds;
    unsigned Mask() const { return (capacity[0]?1:0)|(capacity[1]?2:0)|(capacity[2]?4:0); }
};

// Large incidents repeat the same site searches at independently drawn origins.
std::optional<EventSelectionRuntime> FindFloodSite(const CityModel&,EventSelectionRuntime,Random&);
std::optional<EventSelectionRuntime> FindRiotSite(const CityModel&,EventSelectionRuntime,const DisasterStart& used);
bool QueueDisaster(SimulationState&,Random&,EventSelectionRuntime&,Disaster,EventSelectionRuntime centre);
// Live idle boundary following a committed simulation step. Effect execution
// is separate. Rejected targets consume the request but retain the active event.
bool RouteDisaster(CityModel&,SimulationState&,Random&,EventSelectionRuntime&,DisasterRuntime&);
void ClearDispatch(CityModel&);
void InitializeDispatch(CityModel&,const SimulationState&,DisasterRuntime&);
void RestoreDispatch(const CityModel&,const SimulationState&,DisasterRuntime&);
enum class DispatchStatus { Placed, Unavailable, InvalidTarget, RepeatedWarning, Busy };
DispatchStatus DispatchUnit(CityModel&,DisasterRuntime&,unsigned service,int x,int y);
}
