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
    const auto signedProduct = product <= 0x7fffffffu ? static_cast<std::int32_t>(product)
        : -1 - static_cast<std::int32_t>(std::numeric_limits<std::uint32_t>::max() - product);
    auto strength = signedProduct / 2;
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
} // namespace sc2k::sim
