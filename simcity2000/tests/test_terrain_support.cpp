#include "sim/CityModel.h"
#include "sim/MapLayers.h"
#include "sim/TerrainSupport.h"

#include <cstdio>

#define CHECK(condition) do { if (!(condition)) { \
    std::fprintf(stderr, "FAIL terrain:%d: %s\n", __LINE__, #condition); return 1; } } while (0)

int main()
{
    using namespace sc2k::sim;
    CityModel empty;
    StatisticsScratch::Storage zero{};
    StatisticsScratch baseline(zero);
    CHECK(AccumulateTerrainSupport(empty,baseline) == 0);
    CHECK(baseline.Read(ScratchView::Primary32,0,0) == 64);
    CHECK(baseline.Read(ScratchView::Secondary32,0,0) == 0);
    const std::uint32_t expected[] = {0x76ad97cdu,0xe033bc03u,0x8217aee3u,0x2ba4f187u};
    for (int variant = 0; variant < 4; ++variant) {
        CityModel city;
        StatisticsScratch::Storage seed;
        for (int x = 0; x < 128; ++x) {
            for (int y = 0; y < 128; ++y) {
                const auto index = static_cast<std::size_t>(x * 128 + y);
                if (variant) {
                    city.xbld[index] = static_cast<std::uint8_t>(x*13+y*7+variant);
                    city.xzon[index] = static_cast<std::uint8_t>(x*11+y*23+variant*3);
                    city.xbit[index] = static_cast<std::uint8_t>(x*37+y*53+variant*19);
                    city.xter[index] = static_cast<std::uint8_t>(x*17+y*19+variant*29);
                }
                const auto bits = static_cast<std::uint16_t>(index*73+variant);
                seed[index] = variant == 0 ? 0 : variant == 1 ? 32760 : variant == 2 ? -32760 :
                    static_cast<std::int16_t>(bits < 32768 ? static_cast<int>(bits) : static_cast<int>(bits)-65536);
            }
        }
        const auto oldBuilding = city.xbld, oldZone = city.xzon, oldTerrain = city.xter, oldFlags = city.xbit;
        StatisticsScratch scratch(seed);
        const auto count = AccumulateTerrainSupport(city,scratch);
        CHECK(city.xbld == oldBuilding && city.xzon == oldZone && city.xter == oldTerrain);
        for (std::size_t i = 0; i < city.xbit.size(); ++i)
            CHECK((city.xbit[i] & 0xf7) == (oldFlags[i] & 0xf7));
        std::uint32_t hash = 2166136261u;
        const auto byte = [&](unsigned value) { hash = (hash ^ (value & 255u)) * 16777619u; };
        const auto word = [&](unsigned value) { byte(value); byte(value >> 8); };
        word(count);
        for (int x = 0; x < 128; ++x)
            for (int y = 0; y < 128; ++y)
                word(static_cast<std::uint16_t>(*scratch.Read(ScratchView::Full128,x,y)));
        for (auto value : city.xbit) byte(value);
        CHECK(hash == expected[variant]);
    }
    std::printf("terrain support native references passed\n");
    return 0;
}
