#pragma once
#include <cstdint>
#include <string>
namespace sc2k::sim {
struct CityModel;
class SimulationState;
// Native00435488: one XBLD byte and incremental raw16 count updates. Invalid
// signed16 coordinates are a no-op before any replacement-index check. Zone7
// classifies the full replacement word; other zones require count index0..255.
// A rejected unverified count index leaves city/counts unchanged.
bool ReplaceBuildingTile(CityModel& city,SimulationState& state,std::int16_t x,
                         std::int16_t y,std::int16_t replacement,std::string& error);
}
