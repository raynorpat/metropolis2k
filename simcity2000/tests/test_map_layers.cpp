#include "sim/CityModel.h"
#include "sim/MapLayers.h"

#include <climits>
#include <cstdio>

#define CHECK(condition) do { if (!(condition)) { \
    std::fprintf(stderr, "FAIL layers:%d: %s\n", __LINE__, #condition); return 1; } } while (0)

int CoarseCoordinates()
{
    using namespace sc2k::sim;
    const struct { int x, y; std::size_t statistics, coverage; } cases[] = {
        {0,0,0,0}, {127,127,4095,1023}, {0,127,63,31}, {127,0,4032,992},
        {3,4,66,1}, {4,3,129,32}, {63,64,2016,496}, {64,63,2079,527},
    };
    for (const auto& item : cases) {
        CHECK(TileToStatisticsIndex(item.x,item.y) == item.statistics);
        CHECK(TileToCoverageIndex(item.x,item.y) == item.coverage);
    }
    CHECK(StatisticsIndex(5,17) == 337); CHECK(StatisticsIndex(17,5) == 1093);
    CHECK(CoverageIndex(5,17) == 177); CHECK(CoverageIndex(17,5) == 549);
    for (int outside : {INT_MIN,-1,128,INT_MAX}) {
        CHECK(!TileToStatisticsIndex(outside,0)); CHECK(!TileToStatisticsIndex(0,outside));
        CHECK(!TileToCoverageIndex(outside,0)); CHECK(!TileToCoverageIndex(0,outside));
    }
    for (int outside : {INT_MIN,-1,64,128,INT_MAX}) {
        CHECK(!StatisticsIndex(outside,0)); CHECK(!StatisticsIndex(0,outside));
    }
    for (int outside : {INT_MIN,-1,32,64,INT_MAX}) {
        CHECK(!CoverageIndex(outside,0)); CHECK(!CoverageIndex(0,outside));
    }
    std::uint32_t hash = 2166136261u;
    const auto word = [&](std::size_t value) {
        hash = (hash ^ (value & 255u)) * 16777619u;
        hash = (hash ^ ((value >> 8) & 255u)) * 16777619u;
    };
    for (int x = 0; x < 128; ++x) {
        for (int y = 0; y < 128; ++y) {
            const auto statistics = TileToStatisticsIndex(x,y), coverage = TileToCoverageIndex(x,y);
            CHECK(statistics && coverage);
            word(*statistics); word(*coverage);
        }
    }
    CHECK(hash == 0x547129c5u); // Native signed divisions and captured plane strides.
    return 0;
}

int ScratchOwnership()
{
    using namespace sc2k::sim;
    StatisticsScratch::Storage seed;
    for (std::size_t i = 0; i < seed.size(); ++i) seed[i] = static_cast<std::int16_t>(i);
    StatisticsScratch scratch(seed);
    std::uint32_t hash = 2166136261u;
    const struct { ScratchView view; int width; } views[] = {
        {ScratchView::Full128,128}, {ScratchView::Coarse64,64},
        {ScratchView::Primary32,32}, {ScratchView::Secondary32,32},
    };
    for (const auto& item : views) {
        for (int outside : {INT_MIN,-1,item.width,INT_MAX}) {
            CHECK(!scratch.Read(item.view,outside,0)); CHECK(!scratch.Read(item.view,0,outside));
            CHECK(!scratch.Write(item.view,outside,0,-1)); CHECK(!scratch.Write(item.view,0,outside,-1));
        }
    }
    CHECK(!scratch.Read(static_cast<ScratchView>(-1),0,0));
    CHECK(!scratch.Write(static_cast<ScratchView>(-1),0,0,-1));
    for (const auto& item : views) {
        for (int x = 0; x < item.width; ++x) {
            for (int y = 0; y < item.width; ++y) {
                const auto value = scratch.Read(item.view,x,y);
                CHECK(value);
                const auto bits = static_cast<std::uint16_t>(*value);
                hash = (hash ^ (bits & 255u)) * 16777619u;
                hash = (hash ^ (bits >> 8)) * 16777619u;
            }
        }
    }
    CHECK(hash == 0x234ef9c5u); //22528 native allocator-derived view offsets.
    CHECK(scratch.Write(ScratchView::Coarse64,34,5,-32768));
    CHECK(scratch.Read(ScratchView::Secondary32,2,5) == -32768);
    CHECK(scratch.Read(ScratchView::Full128,34,5) == -32768);
    CHECK(scratch.Read(ScratchView::Primary32,2,5) == 261);
    CHECK(scratch.Write(ScratchView::Primary32,7,31,32767));
    CHECK(scratch.Read(ScratchView::Coarse64,7,31) == 32767);
    CHECK(scratch.Read(ScratchView::Secondary32,7,31) == 5023);
    CHECK(scratch.Read(ScratchView::Full128,127,127) == 16383);
    CHECK(seed[34*128+5] == 4357); // Owner does not borrow caller storage.
    return 0;
}

int main()
{
    if (ScratchOwnership() || CoarseCoordinates()) return 1;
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
