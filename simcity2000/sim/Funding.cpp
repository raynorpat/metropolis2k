#include "sim/Funding.h"
#include "sim/SimulationState.h"

#include <limits>

namespace sc2k::sim {
std::int16_t PoliceStrength(const SimulationState& state, bool powered)
{
    return PoliceStrength(state.accounts[5].rate, state.policeStrengthModifier, powered);
}

std::int16_t FireStrength(const SimulationState& state, bool powered)
{
    return FireStrength(state.accounts[6].rate, powered);
}
namespace {
std::int32_t SignedWord(std::uint32_t value)
{
    return value <= 0x7fffffffu ? static_cast<std::int32_t>(value)
        : -1 - static_cast<std::int32_t>(std::numeric_limits<std::uint32_t>::max() - value);
}

std::int16_t Narrow(std::int32_t value)
{
    const auto low = static_cast<std::uint16_t>(value);
    return low <= 0x7fffu ? static_cast<std::int16_t>(low)
        : static_cast<std::int16_t>(-1 - static_cast<std::int32_t>(0xffffu - low));
}

std::int16_t Strength(std::int32_t rate, std::int32_t factor, bool powered)
{
    // Native IMUL keeps low32 bits before signed division. Unsigned arithmetic
    // reproduces that wrap without C++ signed-overflow undefined behavior.
    const auto product = static_cast<std::uint32_t>(rate) * static_cast<std::uint32_t>(factor);
    auto strength = SignedWord(product) / 2;
    // Native unpowered path sign-extends AX before its second division. Powered
    // path narrows only when the signed16 coverage argument is consumed.
    if (!powered)
        strength = Narrow(strength) / 2;
    return Narrow(strength);
}
} // namespace

std::int16_t PoliceStrength(std::int32_t rate, std::int16_t modifier, bool powered)
{
    return Strength(rate, static_cast<std::int32_t>(modifier) + 5, powered);
}

std::int16_t FireStrength(std::int32_t rate, bool powered)
{
    return Strength(rate, 5, powered);
}

std::array<std::int32_t, 3> DemographicCoefficients(
    const std::array<std::int16_t, 3>& countsD1D6D9,
    const std::array<std::int32_t, 3>& rates7To9)
{
    constexpr std::array<std::int32_t, 3> footprint{9, 9, 16};
    constexpr std::array<std::uint32_t, 3> factor{25, 15, 50};
    std::array<std::int32_t, 3> result{};
    for (std::size_t i = 0; i < result.size(); ++i) {
        // Divide the signed tile count first, preserving incomplete footprints.
        // Native low32 multiplication precedes the final signed /100.
        const auto buildings = countsD1D6D9[i] / footprint[i];
        const auto product = static_cast<std::uint32_t>(buildings)
            * static_cast<std::uint32_t>(rates7To9[i]) * factor[i];
        result[i] = SignedWord(product) / 100;
    }
    return result;
}

std::array<std::int32_t, 3> DemographicCoefficients(
    const SimulationState& state, const std::array<std::int16_t, 3>& countsD1D6D9)
{
    return DemographicCoefficients(countsD1D6D9,
        {state.accounts[7].rate, state.accounts[8].rate, state.accounts[9].rate});
}

MaintenanceDecision MaintenanceFunding(std::int32_t rate, MaintenanceRule rule,
    std::int16_t x, std::int16_t y, std::uint8_t weather,
    std::optional<std::uint16_t> draw)
{
    if (rule == MaintenanceRule::EvenCoordinates &&
        ((static_cast<std::uint16_t>(x) & 1u) || (static_cast<std::uint16_t>(y) & 1u)))
        return MaintenanceDecision::Preserve;
    const auto selected = Narrow(rate);
    if (selected == 100)
        return MaintenanceDecision::Preserve;
    if (!draw)
        return MaintenanceDecision::DrawRequired;
    const bool weatherSensitive = rule == MaintenanceRule::WeatherSensitive;
    const auto threshold = static_cast<int>(*draw % (weatherSensitive ? 50u : 100u))
        + (weatherSensitive ? weather : 0);
    return threshold < selected ? MaintenanceDecision::Preserve : MaintenanceDecision::AllowDecline;
}
} // namespace sc2k::sim
