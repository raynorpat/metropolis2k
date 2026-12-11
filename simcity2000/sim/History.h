#pragma once
#include <cstdint>
#include <string>
namespace sc2k::sim {
class SimulationState;
// Complete native0040F3DC. Context uses month0..11 and native signed16 elapsed
// year (not calendar year). Rejects missing owners/zero divisors before mutation.
bool UpdateGraphHistory(SimulationState& state,unsigned month,std::int16_t elapsedYear,std::string& error);
}
