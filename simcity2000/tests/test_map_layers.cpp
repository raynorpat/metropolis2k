#include "sim/CityModel.h"
#include "sim/MapLayers.h"

#include <climits>
#include <cstdio>

#define CHECK(condition) do { if (!(condition)) { \
    std::fprintf(stderr, "FAIL layers:%d: %s\n", __LINE__, #condition); return 1; } } while (0)

int main()
{
    const struct { int x, y; std::size_t offset; } cases[] = {
        {0, 0, 0}, {0, 127, 127}, {127, 0, 16256}, {127, 127, 16383},
        {5, 17, 657}, {17, 5, 2181}, {63, 64, 8128}, {64, 63, 8255},
    };
    sc2k::sim::CityModel city;
    std::uint8_t value = 1;
    for (const auto& item : cases) city.xzon[item.offset] = value++;
    value = 1;
    for (const auto& item : cases) {
        const auto index = sc2k::sim::TileIndex(item.x, item.y);
        CHECK(index && *index == item.offset);
        CHECK(city.xzon[*index] == value++);
    }
    for (int outside : {-1, 128, INT_MIN, INT_MAX}) {
        CHECK(!sc2k::sim::TileIndex(outside, 0));
        CHECK(!sc2k::sim::TileIndex(0, outside));
    }
    std::printf("tile-plane coordinate tests passed\n");
    return 0;
}
