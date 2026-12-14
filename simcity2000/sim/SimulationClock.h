#pragma once

#include "sim/CityModel.h"
#include "sim/HeartbeatRuntime.h"
#include <cstdint>
#include <optional>
#include <string>

namespace sc2k::sim {

enum class Speed { Pause = 1, Turtle, Llama, Cheetah, Swallow };

// Opaque validated city-load data, not an arbitrary time setter. Preparing it
// does not mutate a live runtime; callers publish after all load work succeeds.
class ClockInitialization
{
public:
    ClockInitialization(const ClockInitialization&)=default;
    ClockInitialization& operator=(const ClockInitialization&)=default;
private:
    friend class SimulationClock;
    ClockInitialization(unsigned year,std::uint32_t steps,Speed speed):baseYear_(year),steps_(steps),speed_(speed){}
    unsigned baseYear_;
    std::uint32_t steps_;
    Speed speed_;
};

// Gameplay clock only. The caller supplies original 200 ms timer beats and
// dispatches city passes after TryStep; no wall clock or MFC dependency.
class SimulationClock
{
public:
    static constexpr unsigned kHeartbeatMilliseconds = 200;

    // Stable external owner must outlive the clock and every timer invocation.
    // The clock retains calendar state only; no speed/tick/pending copies exist.
    explicit SimulationClock(HeartbeatRuntime& runtime) noexcept:runtime_(runtime){}
    SimulationClock(const SimulationClock&)=delete;
    SimulationClock& operator=(const SimulationClock&)=delete;
    SimulationClock(SimulationClock&&)=delete;
    SimulationClock& operator=(SimulationClock&&)=delete;

    bool Load(const CityModel& city, std::string& error);
    static std::optional<ClockInitialization> PrepareLoad(const CityModel& city,std::string& error);
    void CommitLoad(const ClockInitialization& initialization) noexcept;
    void Reset() noexcept;
    void SetSpeed(Speed speed);
    Speed CurrentSpeed() const { return static_cast<Speed>(runtime_.speed); }
    // Pacing-only legacy path: increments the shared tick and applies the same
    // numeric flags/tail as HeartbeatInvocation. Does not run countdown or any
    // external callbacks. Use one path per supplied beat, never both.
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
    HeartbeatRuntime& runtime_;
};

} // namespace sc2k::sim
