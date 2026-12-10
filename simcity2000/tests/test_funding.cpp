#include "sim/Funding.h"

#include <climits>
#include <cstdio>

// Expected values captured from original conversion instructions by
// tools/probe_win32_funding.py, before the native coverage call.
int main()
{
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
