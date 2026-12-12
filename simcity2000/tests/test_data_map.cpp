#include "render/DataMap.h"
#include "render/MapRenderer.h"
#include <cstdio>
#include <memory>

#define CHECK(c) do { if (!(c)) { std::fprintf(stderr, "DataMap line %d: %s\n", __LINE__, #c); return 1; } } while (0)

int main()
{
    using namespace sc2k;
    using namespace render;
    auto city = std::make_unique<sim::CityModel>();
    CHECK(!DataSprite(*city,DataLayer::Traffic,73,26));
    CHECK(!DataSprite(*city,DataLayer::Power,-1,0));
    CHECK(!DataSprite(*city,DataLayer::Water,127,128));
    constexpr int half = 36*64+13, quarter = 18*32+6, tile = 73*128+26;
    auto& growth = city->xrog.emplace();
    auto& flags = city->xbit[tile];
    std::uint8_t* cells[] = {&city->xtrf.emplace()[half], &city->xpop.emplace()[quarter],
        &growth[quarter], &city->xcrm.emplace()[half], &city->xplc.emplace()[quarter],
        &city->xplt.emplace()[half], &city->xval.emplace()[half], &city->xfir.emplace()[quarter],
        &flags, &flags, &growth[quarter]};
    // Compare all byte inputs with the isolated 0042F86C draws.
    unsigned digest = 2166136261u;
    for (int i = 0; i < 11; ++i) {
        const auto layer = static_cast<DataLayer>(i+1);
        const auto legend = Legend(layer);
        CHECK(legend.count == (i < 8 ? 9 : 3));
        for (int value = 0; value < 256; ++value) {
            *cells[i] = static_cast<std::uint8_t>(value);
            auto sprite = DataSprite(*city,layer,73,26);
            CHECK(sprite);
            digest = (digest ^ *sprite) * 16777619u;
        }
        *cells[i] = 0;
    }
    CHECK(digest == 0xa02e55c0u);
    const auto levels = Legend(DataLayer::Crime);
    CHECK(levels.bands[0].last == 15 && levels.bands[1].last == 31 && levels.bands[8].last == 255);
    const auto trend = Legend(DataLayer::GrowthTrend);
    CHECK(trend.bands[0].last == 124 && trend.bands[1].last == 130);
    city->xtrf->back() = 255;
    city->xfir->back() = 16;
    CHECK(DataSprite(*city,DataLayer::Traffic,126,127) == 475);
    CHECK(DataSprite(*city,DataLayer::Fire,127,124) == 468);
    CHECK(DataSprite(*city,DataLayer::Fire,123,127) == 256);

    data::PaletteResult palette;
    palette.ok = true;
    Dib dib;
    CHECK(dib.Create(128,128,palette));
    data::SpriteBankResult bank;
    bank.ok = true;
    for (int id : {756,757,770,975}) {
        data::Sprite s;
        s.id = id;
        s.width = 1;
        s.height = id == 756 ? 3 : 1;
        s.mask.assign(s.height,1);
        s.pixels.assign(s.height,static_cast<unsigned char>(id));
        bank.sprites.push_back(s);
    }
    Viewport vp{Zoom::Medium,40-(73-26)*8,60-(73+26)*4};
    vp.dataLayer = DataLayer::Traffic;
    vp.underground = true;
    (*city->xtrf)[half] = 255;
    city->xbld[tile] = 200;
    city->xzon[tile] = 128;
    auto check = [&](int y,int id) {
        return MapRenderer::Render(*city,dib,{},bank,vp) &&
            dib.Pixels()[y*dib.Stride()+40] == static_cast<unsigned char>(id);
    };
    CHECK(check(57,975)); // flat terrain height determines top
    CHECK(dib.Pixels()[1] == 7); // underground brush survives the overlay
    vp.underground = false;
    vp.background = 42;
    CHECK(check(57,975) && dib.Pixels()[1] == 42);
    vp.underground = true;
    city->xter[tile] = 1;
    CHECK(check(59,757));
    city->xter[tile] = 16;
    city->altm[tile] = 2 << 5;
    CHECK(check(47,770));
    city->xter[tile] = city->altm[tile] = 0;
    vp.turns = 1;
    vp.originX = 40-(26-54)*8;
    vp.originY = 60-(26+54)*4;
    CHECK(check(57,975));
    return 0;
}
