#pragma once
#include <cstdint>
#include <string>
namespace sc2k::sim {
struct CityModel;
class Random;
// Complete selected zone0 FB..FE paths of00429D26 through next tile. Owns
// one Feedback(128), regardless of its result. Only eligible XMIC byte1 changes.
// XTXT/XMIC/coarse maps are required lazily; errors preserve city and streams.
// Nonzero zones/IDs<1D skip before draws. Other zone0 IDs reject, since their
// maintenance belongs to other scan branches. No Game/CRT, redraw or scheduling.
bool UpdateGrowthMetadataTile(CityModel& city,Random& random,
    std::int16_t x,std::int16_t y,std::string& error);
}
