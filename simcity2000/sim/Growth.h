#pragma once
#include <cstdint>
namespace sc2k::sim {
struct CityModel;
// Complete native0042B083, called before traffic search by00429D26. Tests
// XBIT40 at the center and gated orthogonal neighbours, without RNG/mutation.
// Retains asymmetric negative-neighbour gates (x/y>=2) and signed coordinates;
// this is not a generic adjacency predicate or a completed growth pass.
bool HasGrowthPowerAccess(const CityModel& city,std::int16_t x,std::int16_t y);
// Complete00448D3D with the24 code-initialized00448BAA offsets. No center
// check, traffic search, RNG or mutation. Offset addition narrows to signed16.
bool HasNearbyGrowthTransport(const CityModel& city,std::int16_t x,std::int16_t y);
}
