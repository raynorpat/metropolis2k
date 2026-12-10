#include "sim/SimulationClock.h"

#include <climits>
#include <stdexcept>

namespace sc2k::sim {
namespace {

std::uint32_t Word(const CityModel& city, std::size_t index)
{
    std::uint32_t value = 0;
    for (std::size_t byte = 0; byte < 4; ++byte)
        value = (value << 8) | city.misc[index * 4 + byte];
    return value;
}

bool ValidSpeed(std::uint32_t speed)
{
    return speed >= 1 && speed <= 5;
}

} // namespace

bool SimulationClock::Load(const CityModel& city, std::string& error)
{
    // Original MISC reader 0042812B: big-endian words 0, 3, 4, 1019.
    const auto year = Word(city, 3);
    const auto steps = Word(city, 4);
    const auto speed = Word(city, 1019);
    if (Word(city, 0) != 0x122)
        error = "MISC: unsupported simulation version (expected 0x122)";
    else if (year > SHRT_MAX)
        error = "MISC: base year is outside the nonnegative signed-16 range";
    else if (steps > INT_MAX)
        error = "MISC: elapsed steps are outside the nonnegative signed-32 range";
    else if (!ValidSpeed(speed))
        error = "MISC: simulation speed must be 1..5";
    else {
        baseYear_ = year;
        steps_ = steps;
        speed_ = static_cast<Speed>(speed);
        heartbeatPhase_ = 0;
        pending_ = false;
        error.clear();
        return true;
    }
    return false;
}

void SimulationClock::SetSpeed(Speed speed)
{
    if (!ValidSpeed(static_cast<std::uint32_t>(speed)))
        throw std::invalid_argument("simulation speed must be 1..5");
    speed_ = speed;
}

void SimulationClock::Heartbeat()
{
    // Original timer 00407D41: a coalescing flag, not a queue of missed steps.
    heartbeatPhase_ = (heartbeatPhase_ + 1) % 8;
    unsigned divisor = 1;
    if (speed_ == Speed::Pause) divisor = 8;
    else if (speed_ == Speed::Turtle) divisor = 4;
    else if (speed_ == Speed::Llama) divisor = 2;
    if (heartbeatPhase_ % divisor == 0) pending_ = true;
}

bool SimulationClock::TryStep()
{
    // Original app dispatcher 004763A6 skips pause and retains speed-5 work.
    if (speed_ == Speed::Pause || !pending_ || steps_ == INT_MAX) return false;
    ++steps_;
    if (speed_ != Speed::Swallow) pending_ = false;
    return true;
}

} // namespace sc2k::sim
