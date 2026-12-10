#pragma once

#include <cstdint>
#include <array>
#include <optional>

namespace sc2k::sim {

class SimulationState;

// Coverage inputs only: no accounting accrual, cash settlement or map mutation.
// Rates are native accounting words; no guessed 0..100 clamping is applied.
std::int16_t PoliceStrength(std::int32_t rate, std::int16_t modifier, bool powered);
std::int16_t FireStrength(std::int32_t rate, bool powered);

// Read the current selected account rate on every evaluation; no cached strength.
std::int16_t PoliceStrength(const SimulationState& state, bool powered);
std::int16_t FireStrength(const SimulationState& state, bool powered);

// Native demographic coefficients in account7/8/9 order. Counts are signed16
// tile totals for building IDs D1/D6/D9, not pre-divided facility counts.
// These precede policy/demographic updates and have no established people unit.
std::array<std::int32_t, 3> DemographicCoefficients(
    const std::array<std::int16_t, 3>& countsD1D6D9,
    const std::array<std::int32_t, 3>& rates7To9);
std::array<std::int32_t, 3> DemographicCoefficients(
    const SimulationState& state, const std::array<std::int16_t, 3>& countsD1D6D9);

enum class MaintenanceRule { Ordinary, EvenCoordinates, WeatherSensitive };
enum class MaintenanceDecision { Preserve, DrawRequired, AllowDecline };

// After the scan's tile/feedback eligibility gate. No random stream or tile is
// changed here. On DrawRequired the caller must draw once from CRT and reevaluate.
// Native accounts10/13/14/15 use Ordinary,11 EvenCoordinates,12 WeatherSensitive.
MaintenanceDecision MaintenanceFunding(std::int32_t rate, MaintenanceRule rule,
    std::int16_t x, std::int16_t y, std::uint8_t weather,
    std::optional<std::uint16_t> draw = std::nullopt);

} // namespace sc2k::sim
