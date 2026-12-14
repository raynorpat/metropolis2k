#pragma once
#include <cstdint>
#include <string>
namespace sc2k::sim {
struct CityModel;
class SimulationState;
class Random;
struct FootprintRemovalInput
{
    std::int16_t x,y; // Original resolved origin; footprint extends +x and -y.
    std::uint8_t size,originalBuilding; // Verified footprint size0..4;0 is an empty loop.
};
struct FootprintRemovalEffects{std::uint32_t crtDraws=0,tiles=0;};
// Original0044B2FE..0044B4AA only, with actual tile writer and metadata cleanup.
// Does not perform the enclosing special-building prefix, explosion animation,
// terrain-connection callbacks, dirty walks or numeric redraw. Caller must
// preserve their original order; this is not the complete removal wrapper.
// City/metadata/counts/counters/random/effects publish together. Optional owners
// are required only on reached accesses; failure preserves all public owners.
bool RemoveFootprintTiles(CityModel& city,SimulationState& state,Random& random,
    FootprintRemovalInput input,FootprintRemovalEffects& effects,std::string& error);
}
