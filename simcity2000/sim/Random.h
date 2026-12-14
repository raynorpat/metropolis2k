#pragma once

#include <cstdint>

namespace sc2k::sim {

struct RandomState
{
    std::uint32_t game = 1;
    std::uint32_t crt = 1;
    std::uint16_t feedback = 1;
};

// Original streams are independent. Explicit state avoids the host CRT and
// permits replay without sharing globals between cities or tests.
class Random
{
public:
    explicit Random(RandomState state = {}) : state_(state) {}
    RandomState State() const { return state_; }
    std::uint16_t Game(unsigned bound);
    std::uint16_t Crt();
    std::uint16_t Feedback(unsigned bound);

private:
    RandomState state_;
};

} // namespace sc2k::sim
