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
    Word(city, 669, 0); // account7 rate
    Word(city, 696, 33); // account8 rate
    Word(city, 723, 100); // account9 rate
    for (unsigned account = 10; account < 16; ++account)
        Word(city, 479 + account * 27 + 1, 33);
    Word(city, 804, 50); // account12 distinguishes weather-adjusted threshold
    Word(city, 25, 0xabcd0019u); // native low byte25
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
        const std::array<std::int32_t, 3> expected{0, 14, 100};
        CHECK(sc2k::sim::DemographicCoefficients(state, {18, 27, 32}) == expected);
        for (unsigned account = 10; account < 16; ++account) {
            const auto rule = account == 11 ? sc2k::sim::MaintenanceRule::EvenCoordinates
                : account == 12 ? sc2k::sim::MaintenanceRule::WeatherSensitive
                : sc2k::sim::MaintenanceRule::Ordinary;
            CHECK(sc2k::sim::MaintenanceFunding(state.accounts[account].rate, rule, 0, 0, state.weather.supportB)
                == sc2k::sim::MaintenanceDecision::DrawRequired);
            CHECK(sc2k::sim::MaintenanceFunding(state.accounts[account].rate, rule, 0, 0, state.weather.supportB, 41)
                == sc2k::sim::MaintenanceDecision::AllowDecline);
        }
    }
    CHECK(state.treasury == -123 && state.bondCount == 2 && state.bondInterestRateSum == 30);
    CHECK(state.bondInterestRates[0] == 10 && state.bondInterestRates[1] == 20);
    CHECK(state.accounts[5].rate == 70 && state.accounts[5].accrual == 987);
    CHECK(state.accounts[7].rate == 0 && state.accounts[8].rate == 33 && state.accounts[9].rate == 100);
    CHECK(state.controls.rememberedSpeed == 4); // Funding metadata has no pacing clock to advance.
    state.accounts[5].rate = 33;
    state.accounts[6].rate = 50;
    CHECK(sc2k::sim::PoliceStrength(state, true) == 66);
    CHECK(sc2k::sim::FireStrength(state, true) == 125);
    state.accounts[7].rate = 100;
    const std::array<std::int32_t, 3> changed{50, 14, 100};
    CHECK(sc2k::sim::DemographicCoefficients(state, {18, 27, 32}) == changed);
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
    for (unsigned account = 10; account < 16; ++account) {
        CHECK(state.accounts[account].rate == 100);
        CHECK(sc2k::sim::MaintenanceFunding(state.accounts[account].rate,
            sc2k::sim::MaintenanceRule::Ordinary, 0, 0, 0)
            == sc2k::sim::MaintenanceDecision::Preserve);
    }
    CHECK(state.treasury == 967006 && state.bondCount == 0);
#else
    std::printf("SKIP: demo funding (SC2K_DEMO_DIR not configured)\n");
#endif
    return 0;
}

int DemographicReferences()
{
    struct Case {
        std::array<std::int16_t, 3> counts;
        std::array<std::int32_t, 3> rates;
        std::array<std::int32_t, 3> expected;
    };
    // Literal outputs from original block00459BCF..00459C68, not C++ formula copies.
    const Case cases[] = {
        {{0, 0, 0}, {100, 100, 100}, {0, 0, 0}},
        {{8, 8, 15}, {100, 100, 100}, {0, 0, 0}},
        {{9, 9, 16}, {0, 0, 0}, {0, 0, 0}},
        {{9, 9, 16}, {33, 33, 33}, {8, 4, 16}},
        {{9, 9, 16}, {100, 100, 100}, {25, 15, 50}},
        {{18, 27, 32}, {33, 33, 33}, {16, 14, 33}},
        {{18, 27, 32}, {0, 33, 100}, {0, 14, 100}},
        {{-1, -9, -16}, {100, 100, 100}, {0, -15, -50}},
        {{-32768, 32767, 32767}, {33, 33, 33}, {-30030, 18018, 33775}},
        {{-32768, 32767, 32767}, {INT_MIN, INT_MAX, -1}, {0, -546, -1023}},
        {{9, 9, 16}, {INT_MIN, INT_MAX, -1}, {-21474836, 21474836, 0}},
        {{18, 27, 32}, {INT_MIN, INT_MAX, -1}, {0, 21474836, -1}},
    };
    for (const auto& value : cases)
        CHECK(sc2k::sim::DemographicCoefficients(value.counts, value.rates) == value.expected);
    return 0;
}

int MaintenanceReferences()
{
    using sc2k::sim::MaintenanceFunding;
    using Rule = sc2k::sim::MaintenanceRule;
    using Decision = sc2k::sim::MaintenanceDecision;
    // Original seed1 yields CRT draw41. These expected decisions are native
    // maintenance-reference cases; no scan eligibility or mutation is simulated.
    CHECK(MaintenanceFunding(33, Rule::Ordinary, 0, 0, 0) == Decision::DrawRequired);
    CHECK(MaintenanceFunding(33, Rule::Ordinary, 0, 0, 0, 41) == Decision::AllowDecline);
    CHECK(MaintenanceFunding(50, Rule::Ordinary, 0, 0, 0, 41) == Decision::Preserve);
    CHECK(MaintenanceFunding(41, Rule::Ordinary, 0, 0, 0, 41) == Decision::AllowDecline);
    CHECK(MaintenanceFunding(1, Rule::Ordinary, 0, 0, 0, 0) == Decision::Preserve);
    CHECK(MaintenanceFunding(0, Rule::Ordinary, 0, 0, 0, 0) == Decision::AllowDecline);
    CHECK(MaintenanceFunding(1, Rule::Ordinary, 0, 0, 0, 100) == Decision::Preserve);
    CHECK(MaintenanceFunding(50, Rule::Ordinary, 0, 0, 0, 99) == Decision::AllowDecline);
    CHECK(MaintenanceFunding(50, Rule::WeatherSensitive, 0, 0, 0, 99) == Decision::Preserve);
    CHECK(MaintenanceFunding(0, Rule::Ordinary, 0, 0, 0, 41) == Decision::AllowDecline);
    CHECK(MaintenanceFunding(101, Rule::Ordinary, 0, 0, 0) == Decision::DrawRequired);
    CHECK(MaintenanceFunding(101, Rule::Ordinary, 0, 0, 0, 41) == Decision::Preserve);
    CHECK(MaintenanceFunding(100, Rule::Ordinary, 0, 0, 0) == Decision::Preserve);
    CHECK(MaintenanceFunding(0x12340064, Rule::WeatherSensitive, 0, 0, 255) == Decision::Preserve);
    CHECK(MaintenanceFunding(0x10000, Rule::Ordinary, 0, 0, 0, 41) == Decision::AllowDecline);
    CHECK(MaintenanceFunding(0x8000, Rule::Ordinary, 0, 0, 0, 41) == Decision::AllowDecline);
    CHECK(MaintenanceFunding(0x7fff, Rule::Ordinary, 0, 0, 0, 41) == Decision::Preserve);
    CHECK(MaintenanceFunding(0, Rule::EvenCoordinates, 1, 0, 0) == Decision::Preserve);
    CHECK(MaintenanceFunding(0, Rule::EvenCoordinates, 0, 1, 0) == Decision::Preserve);
    CHECK(MaintenanceFunding(0, Rule::EvenCoordinates, 1, 1, 0) == Decision::Preserve);
    CHECK(MaintenanceFunding(0, Rule::EvenCoordinates, 0, 0, 0) == Decision::DrawRequired);
    CHECK(MaintenanceFunding(50, Rule::WeatherSensitive, 0, 0, 0, 41) == Decision::Preserve);
    CHECK(MaintenanceFunding(50, Rule::WeatherSensitive, 0, 0, 25, 41) == Decision::AllowDecline);
    CHECK(MaintenanceFunding(66, Rule::WeatherSensitive, 0, 0, 25, 41) == Decision::AllowDecline);
    CHECK(MaintenanceFunding(99, Rule::WeatherSensitive, 0, 0, 255, 41) == Decision::AllowDecline);
    return 0;
}
} // namespace

// Expected values captured from original conversion instructions by
// tools/probe_win32_funding.py, before the native coverage call.
int main()
{
    if (DemographicReferences() || LoadedFunding() || DemoFunding() || MaintenanceReferences()) return 1;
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
