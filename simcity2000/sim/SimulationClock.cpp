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
    const auto initialization=PrepareLoad(city,error);
    if(!initialization)return false;
    CommitLoad(*initialization);return true;
}

std::optional<ClockInitialization> SimulationClock::PrepareLoad(const CityModel& city,std::string& error)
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
        error.clear();
        return ClockInitialization(year,steps,static_cast<Speed>(speed));
    }
    return std::nullopt;
}

void SimulationClock::CommitLoad(const ClockInitialization& initialization) noexcept
{
    baseYear_=initialization.baseYear_;steps_=initialization.steps_;
    runtime_.speed=static_cast<std::uint16_t>(initialization.speed_);runtime_.ticks=0;runtime_.pending=0;
}

void SimulationClock::Reset() noexcept
{
    baseYear_=1950;steps_=0;runtime_.speed=static_cast<std::uint16_t>(Speed::Llama);runtime_.ticks=0;runtime_.pending=0;
}

void SimulationClock::SetSpeed(Speed speed)
{
    if (!ValidSpeed(static_cast<std::uint32_t>(speed)))
        throw std::invalid_argument("simulation speed must be 1..5");
    runtime_.speed=static_cast<std::uint16_t>(speed);
}

void SimulationClock::Heartbeat()
{
    ++runtime_.ticks;
    UpdateHeartbeatTickFlags(runtime_);
    UpdateHeartbeatPacing(runtime_,runtime_.appMode);
}

bool SimulationClock::TryStep()
{
    // Original app dispatcher 004763A6 skips pause and retains speed-5 work.
    if (runtime_.speed == static_cast<unsigned>(Speed::Pause) || runtime_.pending==0 || steps_ == INT_MAX) return false;
    ++steps_;
    if (runtime_.speed != static_cast<unsigned>(Speed::Swallow)) runtime_.pending=0;
    return true;
}

} // namespace sc2k::sim
