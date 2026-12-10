#pragma once

#include <cstdint>

namespace sc2k::sim {

class SimulationState;

// Coverage inputs only: no accounting accrual, cash settlement or map mutation.
// Rates are native accounting words; no guessed 0..100 clamping is applied.
std::int16_t PoliceStrength(std::int32_t rate, std::int16_t modifier, bool powered);
std::int16_t FireStrength(std::int32_t rate, bool powered);

// Read the current selected account rate on every evaluation; no cached strength.
std::int16_t PoliceStrength(const SimulationState& state, bool powered);
std::int16_t FireStrength(const SimulationState& state, bool powered);

} // namespace sc2k::sim
