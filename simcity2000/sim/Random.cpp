#include "sim/Random.h"

#include <stdexcept>

namespace sc2k::sim {
namespace {
void CheckBound(unsigned bound)
{
    if (bound == 0 || bound > 32767)
        throw std::invalid_argument("random bound must be 1..32767");
}
} // namespace

std::uint16_t Random::Game(unsigned bound)
{
    CheckBound(bound);
    // 0046F4DD. Unsigned arithmetic intentionally wraps at 32 bits.
    state_.game = state_.game * 0x41c64e6du + 0x3039u;
    return static_cast<std::uint16_t>(((state_.game >> 16) & 0x7fff) % bound);
}

std::uint16_t Random::Crt()
{
    // 00479D15. Do not call the host CRT's rand: its state is unrelated.
    state_.crt = state_.crt * 0x343fdu + 0x269ec3u;
    return static_cast<std::uint16_t>((state_.crt >> 16) & 0x7fff);
}

std::uint16_t Random::Feedback(unsigned bound)
{
    CheckBound(bound);
    // 0046F51F; bounds 2, 4 and 16 also reproduce the original bit helpers.
    const auto shifted = static_cast<std::uint16_t>(state_.feedback << 1);
    state_.feedback = static_cast<std::uint16_t>(
        shifted ^ ((state_.feedback & 0x8000) ? 0x1bf5 : 0));
    return static_cast<std::uint16_t>(state_.feedback % bound);
}
} // namespace sc2k::sim
