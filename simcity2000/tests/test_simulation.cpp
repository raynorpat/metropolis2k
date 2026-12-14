#include "data/CityFile.h"
#include "sim/SimulationClock.h"
#include "sim/Random.h"

#include <climits>
#include <cstdio>
#include <string>
#include <stdexcept>

#define CHECK(condition) do { if (!(condition)) { \
    std::fprintf(stderr, "FAIL simulation:%d: %s\n", __LINE__, #condition); return 1; } } while (0)

namespace {

void Word(sc2k::sim::CityModel& city, std::size_t index, std::uint32_t value)
{
    for (int byte = 3; byte >= 0; --byte) {
        city.misc[index * 4 + byte] = static_cast<std::uint8_t>(value);
        value >>= 8;
    }
}

int ClockTests()
{
    using sc2k::sim::SimulationClock;
    using sc2k::sim::Speed;
    sc2k::sim::CityModel city;
    Word(city, 0, 0x122);
    Word(city, 3, 1950);
    Word(city, 4, 299);
    Word(city, 1019, 4);
    sc2k::sim::HeartbeatRuntime heartbeat;SimulationClock clock(heartbeat);
    std::string error;
    CHECK(clock.Load(city, error));
    CHECK(error.empty());
    CHECK(clock.Year() == 1950 && clock.Month() == 11 && clock.Phase() == 24);
    CHECK(clock.Season() == 0);
    CHECK(!clock.TryStep());

    try {
        clock.SetSpeed(static_cast<Speed>(0));
        CHECK(false);
    } catch (const std::invalid_argument&) {}
    CHECK(clock.CurrentSpeed() == Speed::Cheetah);
    clock.Heartbeat();
    CHECK(clock.TryStep());
    CHECK(clock.Year() == 1951 && clock.Month() == 0 && clock.Phase() == 0);
    CHECK(!clock.TryStep());

    // Timer beats coalesce into one pending step; speed changes retain phase.
    clock.SetSpeed(Speed::Turtle);
    clock.Heartbeat(); // beat 2
    clock.Heartbeat(); // beat 3
    CHECK(!clock.TryStep());
    clock.Heartbeat(); // beat 4
    clock.SetSpeed(Speed::Pause);
    CHECK(!clock.TryStep());
    clock.SetSpeed(Speed::Llama);
    CHECK(clock.TryStep());
    clock.Heartbeat(); // beat 5
    CHECK(!clock.TryStep());
    clock.Heartbeat(); // beat 6
    clock.Heartbeat(); // beat 7; must retain pending work
    CHECK(clock.TryStep());
    CHECK(!clock.TryStep());

    // A pause does not advance the calendar, including a pending eighth beat.
    const auto stopped = clock.ElapsedSteps();
    clock.SetSpeed(Speed::Pause);
    for (int i = 0; i < 24; ++i) {
        clock.Heartbeat();
        CHECK(!clock.TryStep());
    }
    CHECK(clock.ElapsedSteps() == stopped);
    clock.SetSpeed(Speed::Swallow);
    CHECK(clock.TryStep());
    CHECK(clock.TryStep()); // original idle loop leaves speed 5 due
    for (int i = 0; i < 3000; ++i) CHECK(clock.TryStep());
    CHECK(clock.ElapsedSteps() == stopped + 3002);

    // Failed loads preserve all clock state, including pending Swallow work.
    for (const auto invalid : {0u, 6u, 0xffffu}) {
        Word(city, 1019, invalid);
        CHECK(!clock.Load(city, error));
        CHECK(!error.empty());
        CHECK(clock.CurrentSpeed() == Speed::Swallow);
        CHECK(clock.TryStep());
    }
    Word(city, 1019, 3);
    Word(city, 4, 0x80000000u);
    CHECK(!clock.Load(city, error));
    Word(city, 4, 0);
    Word(city, 3, 0xffff);
    CHECK(!clock.Load(city, error));
    Word(city, 3, 1950);
    Word(city, 0, 0x123);
    CHECK(!clock.Load(city, error));
    Word(city, 0, 0x122);
    Word(city, 4, INT_MAX);
    CHECK(clock.Load(city, error));
    clock.Heartbeat();
    clock.Heartbeat();
    CHECK(!clock.TryStep());
    CHECK(clock.ElapsedSteps() == INT_MAX);

    // A full year, using the original month/season sequence as a fixed oracle.
    Word(city, 4, 0);
    Word(city, 1019, 5);
    CHECK(clock.Load(city, error));
    CHECK(!clock.TryStep()); // transient due flag was cleared by load
    clock.Heartbeat();
    const unsigned seasons[] = {0, 0, 1, 1, 1, 2, 2, 2, 3, 3, 3, 0};
    for (unsigned month = 0; month < 12; ++month) {
        CHECK(clock.Month() == month && clock.Year() == 1950);
        CHECK(clock.Season() == seasons[month]);
        for (unsigned phase = 1; phase <= 24; ++phase) {
            CHECK(clock.TryStep());
            CHECK(clock.Phase() == phase && clock.Month() == month);
        }
        CHECK(clock.TryStep());
        CHECK(clock.Phase() == 0);
    }
    CHECK(clock.Year() == 1951 && clock.Month() == 0);

    // Starting phase and all ordinary-game speed rates over eight beats.
    const unsigned dueCounts[] = {0, 2, 4, 8, 8};
    for (unsigned speed = 1; speed <= 5; ++speed) {
        Word(city, 1019, speed);
        CHECK(clock.Load(city, error));
        unsigned count = 0;
        for (int beat = 0; beat < 8; ++beat) {
            clock.Heartbeat();
            if (clock.TryStep()) ++count;
        }
        CHECK(count == dueCounts[speed - 1]);
    }
    Word(city, 1019, 4);
    CHECK(clock.Load(city, error));
    for (int beat = 0; beat < 20; ++beat) clock.Heartbeat();
    CHECK(clock.TryStep());
    CHECK(!clock.TryStep()); // coalesces even multiple due beats

    // Pause raises pending work on beat 8, not on each paused beat. Inspect
    // through resume because TryStep itself must always block during pause.
    Word(city, 1019, 1);
    CHECK(clock.Load(city, error));
    for (int beat = 0; beat < 7; ++beat) clock.Heartbeat();
    clock.SetSpeed(Speed::Cheetah);
    CHECK(!clock.TryStep());
    Word(city, 1019, 1);
    CHECK(clock.Load(city, error));
    for (int beat = 0; beat < 8; ++beat) clock.Heartbeat();
    clock.SetSpeed(Speed::Cheetah);
    CHECK(clock.TryStep());
#ifdef SC2K_DEMO_DIR
    const auto demo = sc2k::data::CityFile::Load(SC2K_DEMO_DIR "/DEMOCITY.SC2");
    CHECK(demo.ok);
    CHECK(clock.Load(demo.city, error));
    CHECK(clock.ElapsedSteps() == 9610);
    CHECK(clock.Year() == 1982 && clock.Month() == 0 && clock.Phase() == 10);
    CHECK(clock.CurrentSpeed() == Speed::Cheetah);
    for (int i = 0; i < 15; ++i) {
        clock.Heartbeat();
        CHECK(clock.TryStep());
    }
    CHECK(clock.Year() == 1982 && clock.Month() == 1 && clock.Phase() == 0);
#endif
    return 0;
}

int RandomTests()
{
    using sc2k::sim::Random;
    // Fixed outputs from original x86 under Unicorn 2.1.4, not a second C++
    // implementation. CRT's TLS accessor alone is replaced with a data pointer.
    Random random({1, 1, 0x8000});
    const unsigned game[] = {16838, 5758, 10113, 17515, 31051, 5627, 23010, 7419};
    const unsigned crt[] = {41, 18467, 6334, 26500, 19169, 15724, 11478, 29358};
    const unsigned feedback[] = {7157, 14314, 28628, 24489, 9382, 21183, 9599, 20745};
    for (int i = 0; i < 8; ++i) {
        CHECK(random.Game(32767) == game[i]);
        CHECK(random.Crt() == crt[i]);
        CHECK(random.Feedback(32767) == feedback[i]);
    }
    Random resumed(random.State());
    for (int i = 0; i < 1000; ++i) {
        CHECK(random.Game(7) == resumed.Game(7));
        CHECK(random.Crt() == resumed.Crt());
        CHECK(random.Feedback(4) == resumed.Feedback(4));
    }
    Random wrapped({0xffffffffu, 0xffffffffu, 0xffff});
    const unsigned gameWrap[] = {15929, 4409, 9862, 26718, 8713, 28226, 9080, 32063};
    const unsigned crtWrap[] = {35, 29739, 3374, 11141, 31308, 7870, 5253, 2445};
    const unsigned feedbackWrap[] = {25612, 21476, 15412, 25491, 18215, 5562, 12423, 24846};
    for (int i = 0; i < 8; ++i) {
        CHECK(wrapped.Game(32767) == gameWrap[i]);
        CHECK(wrapped.Crt() == crtWrap[i]);
        CHECK(wrapped.Feedback(32767) == feedbackWrap[i]);
    }
    Random zeroFeedback({0x80000000u, 1, 0});
    CHECK(zeroFeedback.Game(32767) == 0);
    CHECK(zeroFeedback.Game(32767) == 21468);
    for (int i = 0; i < 50; ++i) CHECK(zeroFeedback.Feedback(7) == 0);

    // Invalid requests must not consume any stream state.
    Random validOnly({1, 1, 1});
    Random invalidThenValid({1, 1, 1});
    for (const unsigned bound : {0u, 32768u, 65535u}) {
        try { invalidThenValid.Game(bound); CHECK(false); }
        catch (const std::invalid_argument&) {}
        try { invalidThenValid.Feedback(bound); CHECK(false); }
        catch (const std::invalid_argument&) {}
    }
    CHECK(invalidThenValid.Game(7) == validOnly.Game(7));
    CHECK(invalidThenValid.Feedback(7) == validOnly.Feedback(7));
    CHECK(invalidThenValid.Crt() == validOnly.Crt());
    const auto before = validOnly.State();
    CHECK(validOnly.Game(1) == 0);
    CHECK(validOnly.Feedback(1) == 0);
    CHECK(validOnly.State().game != before.game);
    CHECK(validOnly.State().feedback != before.feedback);
    CHECK(validOnly.State().crt == before.crt);
    return 0;
}
} // namespace

int main()
{
    return ClockTests() + RandomTests();
}
