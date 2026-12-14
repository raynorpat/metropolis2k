#include "render/MapRenderer.h"
#include <cstdio>
#include <memory>

#define CHECK(c) do { if (!(c)) { std::fprintf(stderr, "UndergroundMap line %d: %s\n", __LINE__, #c); return 1; } } while (0)

int main()
{
    using namespace sc2k;
    using namespace render;
    auto city = std::make_unique<sim::CityModel>();
    city->xter.fill(1);
    city->xter[0] = 0;
    data::PaletteResult palette;
    palette.ok = true;
    Dib dib;
    CHECK(dib.Create(128,128,palette));
    data::SpriteBankResult bank;
    bank.ok = true;
    // Match probe_win32_underground.py. Neighboring slopes are transparent.
    for (int id : {529,562,597,805,806,809,819,820,834,835,848,849,850,851,852,
                   853,854,886,950,965,966,967}) {
        data::Sprite sprite;
        sprite.id = id;
        sprite.width = 16;
        sprite.height = id == 805 ? 5 : 1;
        sprite.pixels.assign(16*sprite.height, static_cast<unsigned char>(id - 500));
        sprite.mask.assign(sprite.pixels.size(), 0);
        if (id != 806 && id != 809) sprite.mask[0] = 1;
        if (id == 819) sprite.mask[1] = 1;
        bank.sprites.push_back(sprite);
    }
    Viewport v{Zoom::Medium,40,60};
    v.underground = true;
    const auto draw = [&] {
        auto result = MapRenderer::Render(*city,dib,{},bank,v);
        if (!result) std::fprintf(stderr, "%s\n", result.error.c_str());
        return result;
    };
    const auto at = [&](int y, int id, int x = 40) {
        return dib.Pixels()[y*dib.Stride()+x] == static_cast<unsigned char>(id - 500);
    };
    CHECK(draw() && at(55,805)); // absent optional plane
    auto& plane = city->xund.emplace();
    struct Case { int und, flags, id; };
    for (Case c : {Case{1,0,819}, {1,32,851}, {0,48,967}, {16,32,834}, {16,48,950},
                   {30,0,848}, {31,16,849}, {31,48,965}, {32,0,850}, {32,48,966}, {35,0,853}}) {
        plane[0] = c.und;
        city->xbit[0] = c.flags;
        CHECK(draw() && at(55,c.id));
        if (c.und == 1 && c.flags == 32) CHECK(at(55,819,41));
    }
    plane[0] = 0;
    city->altm[0] = 1 << 10;
    CHECK(draw() && at(59,562) && at(55,805));
    city->altm[0] = 3 << 10;
    CHECK(draw() && at(71,852) && at(55,805));
    city->altm[0] = 0;
    city->xzon[0] = 0x81;
    city->xbld[0] = 112;
    CHECK(draw() && at(55,854));
    city->xbld[0] = 29;
    city->xbit[0] = 128;
    CHECK(draw() && at(59,529) && at(52,886));
    city->xbld[0] = 97;
    city->xbit[0] = 2;
    CHECK(draw() && at(63,597,55));
    city->xbld[0] = city->xbit[0] = 0;
    plane[0] = 31;
    v.turns = 1;
    v.originX = 40 + 127*8;
    v.originY = 60 - 127*4;
    CHECK(draw() && at(55,850) && plane[0] == 31);
    v.turns = 0;
    v.originX = 40;
    v.originY = 60;
    CHECK(MapRenderer::Project(0,0,3 | (8<<5),16,v).y == 42);
    city->altm[21*128+11] = 2 << 5;
    const auto hit = MapRenderer::Pick(*city,v,128,176);
    CHECK(hit && hit->x == 20 && hit->y == 10);
    plane[0] = 255;
    CHECK(!draw());
    plane[0] = 0;
    city->xter[0] = 31;
    CHECK(!draw()); // Reserved soil slot has no sprite in the supplied banks.
    return 0;
}
