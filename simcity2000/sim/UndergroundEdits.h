#pragma once
#include <cstdint>
#include <string>
namespace sc2k::sim {
struct CityModel;
class SimulationState;
// Complete numeric00435840 for owned coordinates0..127. The native function
// does not guard coordinates; unsafe coordinates reject here, never become a
// native no-op. Requires retained XUND even when zone7 bypasses counting.
// Zone7 skips both count updates. Other zones count old XUND bytes and the full
// signed replacement word for1..15,31,32,34,35. The stored value is its low byte.
// Raw16 MISC1018 count wraps; all other city/state fields remain unchanged.
// Missing ownership preserves both tile and count. No RNG, redraw or callbacks.
bool ReplaceUndergroundTile(CityModel& city,SimulationState& state,std::int16_t x,
    std::int16_t y,std::int16_t replacement,std::string& error);
}
