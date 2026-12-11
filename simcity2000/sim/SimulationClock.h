#pragma once

#include "sim/CityModel.h"
#include <cstdint>
#include <string>

namespace sc2k::sim {

enum class Speed { Pause = 1, Turtle, Llama, Cheetah, Swallow };

// Gameplay clock only. The caller supplies original 200 ms timer beats and
// dispatches city passes after TryStep; no wall clock or MFC dependency.
class SimulationClock
{
public:
    static constexpr unsigned kHeartbeatMilliseconds = 200;

    bool Load(const CityModel& city, std::string& error);
    void SetSpeed(Speed speed);
    Speed CurrentSpeed() const { return speed_; }
    void Heartbeat();
    bool TryStep();

    std::uint32_t ElapsedSteps() const { return steps_; }
    unsigned Phase() const { return steps_ % 25; }
    unsigned Month() const { return steps_ / 25 % 12; } // January = 0
    unsigned Year() const { return baseYear_ + steps_ / 300; }
    unsigned Season() const { return ((Month() + 1) % 12) / 3; }

private:
    friend class SimulationSession;
    // Session rollback restores completed time, never live pacing inputs.
    void RestoreTime(std::uint32_t checkpoint) { steps_ = checkpoint; }
    unsigned baseYear_ = 1950;
    std::uint32_t steps_ = 0;
    Speed speed_ = Speed::Llama;
    unsigned heartbeatPhase_ = 0;
    bool pending_ = false;
};

} // namespace sc2k::sim
