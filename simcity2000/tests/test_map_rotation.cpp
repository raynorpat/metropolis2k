#include "render/MapRenderer.h"
#include "ui/MapNavigation.h"
#include <algorithm>
#include <cstdio>
#include <memory>

#define CHECK(c) do { if (!(c)) { std::fprintf(stderr, "MapRotation line %d: %s\n", __LINE__, #c); return 1; } } while (0)

int main()
{
    using namespace sc2k;
    using namespace render;
    auto city = std::make_unique<sim::CityModel>();
    ui::MapNavigation nav;
    nav.Resize(200,200);
    nav.Pan(86,463);
    city->altm[117*128] = 3;
    const auto start = nav.Viewport();
    CHECK(!nav.Pick(*city,100,100));
    for (int turn = 1; turn <= 4; ++turn) nav.SetTurns(*city,turn);
    CHECK(nav.Viewport().originX == start.originX && nav.Viewport().originY == start.originY);
    city->altm[117*128] = 0;
    CHECK(MapRenderer::Project(0,0,3 << 5,30,{Zoom::Medium,0,0,0,1}).y == 127*4);
    // Original 00456F14 sends (60,32) to (32,67). Saved axes already
    // include the MISC orientation, so only additional turns move cells.
    constexpr MapTile display[] = {{60,32},{32,67},{67,95},{95,60}};
    constexpr int i = 60*128+32;
    city->altm[i] = 3 << 5;
    city->xter[i] = 32;
    for (int zoom = 0; zoom < 3; ++zoom) {
        const int s = 1 << zoom;
        for (int turn = 0; turn < 4; ++turn) {
            Viewport vp{static_cast<Zoom>(zoom), 157, -18};
            vp.turns = turn;
            auto p = MapRenderer::Project(60,32,city->altm[i],32,vp);
            const auto [x,y] = display[turn];
            CHECK(p.x == 157 + (x-y)*4*s && p.y == -18 + (x+y)*2*s - 9*s);
            auto hit = MapRenderer::Pick(*city,vp,int(p.x)+4*s,int(p.y)-2*s);
            CHECK(hit && hit->x == 60 && hit->y == 32);
        }
    }
    data::PaletteResult palette;
    palette.ok = true;
    Dib dib;
    CHECK(dib.Create(128,128,palette));
    data::SpriteBankResult bank;
    bank.ok = true;
    for (int id : {256,257,258,259,260,269,270,29,30,81,85,93,94,96,100,106,112}) {
        data::Sprite sprite;
        sprite.id = 500 + id;
        sprite.width = id == 112 ? 32 : id >= 81 && id < 112 ? 2 : 1;
        sprite.height = 1;
        sprite.pixels.assign(sprite.width, static_cast<unsigned char>(id));
        sprite.mask.assign(sprite.width, 1);
        if (id == 112) sprite.pixels.back() = 113;
        else if (sprite.width == 2) sprite.pixels.back() = id + 100;
        bank.sprites.push_back(sprite);
    }
    city->altm[i] = 0;
    city->xter[i] = 1;
    constexpr int slopes[] = {1,4,3,2};
    for (int turn = 0; turn < 4; ++turn) {
        const auto [x,y] = display[turn];
        Viewport vp{Zoom::Medium, 40-(x-y)*8, 60-(x+y)*4, 0, turn};
        CHECK(MapRenderer::Render(*city,dib,{},bank,vp));
        CHECK(dib.Pixels()[59*dib.Stride()+40] == slopes[turn]);
        city->xbld[i] = 29;
        CHECK(MapRenderer::Render(*city,dib,{},bank,vp));
        CHECK(dib.Pixels()[59*dib.Stride()+40] == 29 + turn%2);
        city->xbld[i] = 0;
    }
    city->xter[i] = 0;
    // Native bridge and ramp corrections follow the initial ID permutation.
    struct Direction { int id, bit, leftPixel; };
    for (auto test : {Direction{81,0,181}, {81,2,85}, {93,0,194}, {93,2,96}, {97,0,100}, {106,0,206}}) {
        city->xbld[i] = test.id;
        city->xbit[i] = test.bit;
        city->xzon[i] = 0x10;
        Viewport vp{Zoom::Medium,40-(32-67)*8,60-(32+67)*4,0,1};
        CHECK(MapRenderer::Render(*city,dib,{},bank,vp));
        const int row = test.id >= 97 ? 63 : 59;
        CHECK(dib.Pixels()[row*dib.Stride()+40] == test.leftPixel);
    }
    city->xbit[i] = 0;
    constexpr int markers[] = {128,16,32,64};
    constexpr int corners[] = {i,i-1,i+127,i+128};
    for (int saved = 0; saved < 4; ++saved) {
        city->misc[11] = saved;
        for (int j = 0; j < 4; ++j) {
            city->xbld[corners[j]] = 112;
            city->xzon[corners[j]] = markers[(j+saved)%4];
        }
        for (int turn = 0; turn < 4; ++turn) {
            Viewport vp{Zoom::Medium,0,0,0,turn};
            const int anchor = corners[turn];
            auto p = MapRenderer::Project(anchor/128,anchor%128,0,0,vp);
            vp.originX = 40 - int(p.x);
            vp.originY = 60 - int(p.y);
            CHECK(MapRenderer::Render(*city,dib,{},bank,vp));
            const auto* pixels = dib.Pixels();
            CHECK(pixels[63*dib.Stride()+40] == 112 + (saved+turn)%2);
            CHECK(std::count(pixels,pixels+dib.Stride()*128,113) == 1);
            CHECK(city->misc[11] == saved);
        }
    }
    return 0;
}
