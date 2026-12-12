#include "ui/QueryTile.h"
#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include <cstdio>
#include <memory>

#define CHECK(c) do { if (!(c)) { std::fprintf(stderr, "QueryTile line %d: %s\n", __LINE__, #c); return 1; } } while (0)

int main()
{
    using namespace sc2k;
    auto model = std::make_unique<sim::CityModel>();
    auto& city = *model;
    sim::SimulationState state{};
    state.waterLevel = 4;
    sim::BuildingSizes sizes{};
    sizes.fill(1);
    sizes[0xd2-0x70] = 3;
    sizes[0xda-0x70] = 4;
    sizes[0xeb-0x70] = 2;
    sim::CornerMarkers corners{16,32,64,128, 32,64,128,16, 64,128,16,32, 128,16,32,64};
    sim::BuildingCatalog catalog(sizes,corners,std::nullopt);
    auto read = [&](int x, int y) { return ui::QueryTile(city,state,catalog,x,y); };
    CHECK(!read(-1,0) && !read(0,128));
    const auto empty = read(127,127);
    CHECK(empty && !empty->crime && !empty->landValue && empty->nameId == 751);
    constexpr int tile = 74*128+27, half = 37*64+13, quarter = 18*32+6;
    city.xcrm.emplace()[half] = 60;
    city.xplt.emplace()[half] = 179;
    city.xval.emplace()[half] = 255;
    city.xplc.emplace()[quarter] = 23;
    city.xfir.emplace()[quarter] = 55;
    city.xpop.emplace()[quarter] = 37;
    city.xbit[tile] = 0x50;
    city.altm[tile] = 6;
    city.altm[73*128+28] = 6;
    for (int x=73; x<=75; ++x)
        for (int y=26; y<=28; ++y) city.xbld[x*128+y] = 0xd2;
    for (int turn=0; turn<4; ++turn) {
        state.controls.rotation = static_cast<std::uint16_t>(turn);
        int n = 4*turn;
        for (int index : {73*128+26,75*128+26,75*128+28,73*128+28})
            city.xzon[index] = static_cast<std::uint8_t>(corners[n++]);
        for (int x=73; x<=75; ++x)
            for (int y=26; y<=28; ++y) {
                const auto q = read(x,y);
                CHECK(q && q->owner && q->owner->x == 73 && q->owner->y == 28 && q->owner->size == 3);
            }
    }
    auto q = read(74,27);
    CHECK(q && q->powered && q->watered && q->altitude == 250);
    CHECK(q->landValue == 256000 && q->crime == 60 && q->pollution == 179);
    CHECK(q->police == 23 && q->fire == 55 && q->population == 37);
    CHECK(!read(73,28)->powered && read(73,28)->landValue == 1000);
    city.xbld[73*128+26] = 0;
    CHECK(!read(74,27)->owner);
    city.xbld[73*128+26] = 0xd2;
    city.xzon[75*128+28] = 0;
    CHECK(!read(74,27)->owner);
    CHECK(ui::RatingId(0) == 777 && ui::RatingId(1) == 778 && ui::RatingId(59) == 778);
    CHECK(ui::RatingId(60) == 779 && ui::RatingId(119) == 779 && ui::RatingId(120) == 780);
    CHECK(ui::RatingId(179) == 780 && ui::RatingId(180) == 781 && ui::RatingId(255) == 781);
    city.xter[tile] = 1;
    city.xbld[tile] = 29;
    auto& traffic = city.xtrf.emplace();
    traffic[half] = 40;
    traffic[36*64+13] = 80;
    traffic[37*64+14] = 16;
    q = read(74,27);
    CHECK(q->carsPerMinute == 22 && q->altitude == 300 && q->nameId == 599);
    city.xbld[tile] = 0x61;
    CHECK(read(74,27)->carsPerMinute == 44);
    city.xzon[tile] = 2;
    CHECK(!read(74,27)->carsPerMinute);
    city.xbld[tile] = 0;
    city.xter[tile] = 16;
    city.xbit[tile] = 5;
    city.altm[tile] = 2;
    CHECK(read(74,27)->nameId == 753 && read(74,27)->altitude == -150);
    city.xter[tile] = 0;
    CHECK(!read(74,27)->landValue);
    city.xbld[tile] = 0xdc;
    city.altm[tile] = 4;
    city.xbit[tile] = 0x40;
    city.xbit[tile-1] = 4;
    state.weather.supportC = 11;
    CHECK(read(74,27)->monthlyGallons == 35*720);
    // Storage counts the whole footprint once, even when the click is dry.
    state.controls.rotation = 0;
    int corner = 0;
    for (int i : {126*128+126,127*128+126,127*128+127,126*128+127}) {
        city.xbld[i] = 0xeb;
        city.xzon[i] = static_cast<std::uint8_t>(corners[corner++]);
        city.xbit[i] = corner == 4 ? 0 : 0x10;
    }
    q = read(126,127);
    CHECK(q && q->owner && !q->watered && q->storedGallons == 30000);
    CHECK(read(127,126)->storedGallons == 30000 && city.xbit[127*128+126] == 0x10);
    city.xbld.back() = 0;
    CHECK(!read(126,127)->storedGallons);
    for (int i : {0,1,128,129}) city.xbld[i] = 0x49;
    q = read(1,0);
    CHECK(q->owner && q->owner->x == 0 && q->owner->y == 1 && q->owner->size == 2);
    city.xbld[0] = 29;
    CHECK(!read(1,0)->owner);
    traffic[0] = 80;
    CHECK(read(0,0)->carsPerMinute == 20);
    for (int x=0; x<4; ++x)
        for (int y=40; y<44; ++y) city.xbld[x*128+y] = 0xda;
    corner = 0;
    for (int i : {40,3*128+40,3*128+43,43})
        city.xzon[i] = static_cast<std::uint8_t>(corners[corner++]);
    q = read(2,41);
    CHECK(q->owner && q->owner->size == 4 && q->owner->x == 0 && q->owner->y == 43);
    CHECK(!read(0,39)->building);
    return 0;
}
