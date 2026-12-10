#include "sim/Funding.h"
#include "sim/SimulationState.h"
#include "data/CityFile.h"

#include <climits>
#include <cstdio>
#include <filesystem>

#define CHECK(condition) do { if (!(condition)) { \
    std::fprintf(stderr, "FAIL funding:%d: %s\n", __LINE__, #condition); return 1; } } while (0)

namespace {
void Word(sc2k::sim::CityModel& city, std::size_t index, std::uint32_t value)
{
    for (int byte = 3; byte >= 0; --byte) {
        city.misc[index * 4 + byte] = static_cast<std::uint8_t>(value);
        value >>= 8;
    }
}

int LoadedFunding()
{
    sc2k::sim::CityModel city;
    Word(city, 0, 0x122);
    Word(city, 3, 1950);
    Word(city, 1019, 4);
    Word(city, 5, 0xffffff85u); // cash -123
    Word(city, 6, 2);
    Word(city, 388, 10);
    Word(city, 389, 20);
    Word(city, 615, 70); // police account5 rate
    Word(city, 642, 100); // fire account6 rate
    Word(city, 616, 987); // police accrual, not strength
    Word(city, 1039, 0xabcdffffu); // explicit signed16 narrowing to -1
    sc2k::sim::SimulationState state;
    std::string error;
    CHECK(state.Load(city, error));
    CHECK(state.policeStrengthModifier == -1);
    for (int repeat = 0; repeat < 3; ++repeat) {
        CHECK(sc2k::sim::PoliceStrength(state, true) == 140);
        CHECK(sc2k::sim::PoliceStrength(state, false) == 70);
        CHECK(sc2k::sim::FireStrength(state, true) == 250);
        CHECK(sc2k::sim::FireStrength(state, false) == 125);
    }
    CHECK(state.treasury == -123 && state.bondCount == 2 && state.bondInterestRateSum == 30);
    CHECK(state.bondInterestRates[0] == 10 && state.bondInterestRates[1] == 20);
    CHECK(state.accounts[5].rate == 70 && state.accounts[5].accrual == 987);
    CHECK(state.clock.ElapsedSteps() == 0);
    state.accounts[5].rate = 33;
    state.accounts[6].rate = 50;
    CHECK(sc2k::sim::PoliceStrength(state, true) == 66);
    CHECK(sc2k::sim::FireStrength(state, true) == 125);
    Word(city, 1039, 0x8000u);
    Word(city, 6, 51);
    CHECK(!state.Load(city, error));
    CHECK(state.policeStrengthModifier == -1);
    CHECK(sc2k::sim::PoliceStrength(state, true) == 66);
    Word(city, 6, 0);
    for (const auto bits : {0x12347fffu, 0xabcd8000u}) {
        Word(city, 1039, bits);
        CHECK(state.Load(city, error));
        CHECK(state.policeStrengthModifier == (bits == 0x12347fffu ? 32767 : -32768));
    }
    // Native new-city selected rates are 100/100 and modifier0. This is a
    // fixture of those inputs, not an implementation of the new-city initializer.
    Word(city, 6, 0);
    Word(city, 1039, 0);
    Word(city, 615, 100);
    Word(city, 642, 100);
    CHECK(state.Load(city, error));
    CHECK(sc2k::sim::PoliceStrength(state, true) == 250);
    CHECK(sc2k::sim::FireStrength(state, true) == 250);
    return 0;
}

int DemoFunding()
{
#ifdef SC2K_DEMO_DIR
    const auto path = std::filesystem::path(SC2K_DEMO_DIR) / "DEMOCITY.SC2";
    if (!std::filesystem::exists(path)) {
        std::printf("SKIP: demo funding (city absent)\n");
        return 0;
    }
    const auto loaded = sc2k::data::CityFile::Load(path);
    CHECK(loaded.ok);
    sc2k::sim::SimulationState state;
    std::string error;
    CHECK(state.Load(loaded.city, error));
    CHECK(state.policeStrengthModifier == 0);
    CHECK(sc2k::sim::PoliceStrength(state, true) == 175);
    CHECK(sc2k::sim::PoliceStrength(state, false) == 87);
    CHECK(sc2k::sim::FireStrength(state, true) == 250);
    CHECK(sc2k::sim::FireStrength(state, false) == 125);
    CHECK(state.treasury == 967006 && state.bondCount == 0);
#else
    std::printf("SKIP: demo funding (SC2K_DEMO_DIR not configured)\n");
#endif
    return 0;
}
} // namespace

// Expected values captured from original conversion instructions by
// tools/probe_win32_funding.py, before the native coverage call.
int main()
{
    if (LoadedFunding() || DemoFunding()) return 1;
    struct Case { int rate; short modifier; short powered; short unpowered; };
    const Case cases[] = {
        {0, 0, 0, 0}, {1, 0, 2, 1}, {33, 0, 82, 41},
        {50, 0, 125, 62}, {70, 0, 175, 87}, {100, 0, 250, 125},
        {-1, 0, -2, -1}, {INT_MAX, 0, -3, -1}, {INT_MIN, 0, 0, 0},
        {70, -5, 0, 0}, {70, -4, 35, 17},
        {70, 32767, -32628, -16314}, {100, 32767, 200, 100},
    };
    for (const auto& value : cases) {
        // Repeated calls cannot accumulate or settle expense: all inputs are values.
        for (int repeat = 0; repeat < 2; ++repeat) {
            if (sc2k::sim::PoliceStrength(value.rate, value.modifier, true) != value.powered ||
                sc2k::sim::PoliceStrength(value.rate, value.modifier, false) != value.unpowered) {
                std::fprintf(stderr, "FAIL police rate=%d modifier=%d\n", value.rate, value.modifier);
                return 1;
            }
            if (value.modifier == 0 &&
                (sc2k::sim::FireStrength(value.rate, true) != value.powered ||
                 sc2k::sim::FireStrength(value.rate, false) != value.unpowered)) {
                std::fprintf(stderr, "FAIL fire rate=%d\n", value.rate);
                return 1;
            }
        }
    }
    std::printf("native funding conversions passed\n");
    return 0;
}
