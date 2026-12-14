#include "ui/MapNavigation.h"
#include <climits>
#include <cstdio>
#include <memory>

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "MapPicking line %d: %s\n", __LINE__, #x); return 1; } } while (0)

int main()
{
    using namespace sc2k;
    // Recorded by tools/probe_win32_picking.py against 00437EA4.
    constexpr unsigned native[] = {0x75eabafc, 0x3694dd9b, 0xc49ed22a};
    for (int z = 0; z < 3; ++z) {
        const int s = 1 << z;
        const render::Viewport vp{static_cast<render::Zoom>(z), 123, -37};
        auto city = std::make_unique<sim::CityModel>();
        auto hit = [&](int dx, int dy) {
            auto tile = render::MapRenderer::Pick(*city, vp, 123 + dx, -37 + dy);
            return tile ? tile->x + 256 * tile->y : 0xffff;
        };
        CHECK(hit(4*s, -2*s) == (z ? 0 : 0x100));
        CHECK(hit(4*s, 506*s) == (z ? 0x7f7f : 0xffff));
        CHECK(hit(-400*s, 250*s) == 0x720d && hit(408*s, 250*s) == 0x0d72);
        CHECK(hit(0, -50*s) == 0xffff && hit(0, 540*s) == 0xffff);
        constexpr int front = 21*128 + 11;
        city->xbld[front] = 200;
        city->xter[front] = 7;
        CHECK(hit(44*s, 58*s) == (z ? 0x0a14 : 0x0b14));
        city->altm[front] = 1;
        CHECK(hit(44*s, 58*s) == 0x0b15);
        city->xter[front] = 33;
        city->altm[front] = 2 << 5;
        CHECK(hit(44*s, 58*s) == 0x0b15);
        for (int x = 0; x < 128; ++x)
            for (int y = 0; y < 128; ++y)
                city->altm[x*128+y] = 0xfc00 | (7*x + 3*y) % 32 | ((x + y*5) % 11 == 0 ? 31 << 5 : 0);
        unsigned digest = 2166136261u;
        for (int x = -490; x <= 490; x += 31)
            for (int y = -40; y < 540; y += 13)
                digest = (digest ^ hit(x*s + 1, y*s - 1)) * 16777619u;
        if (digest != native[z]) std::fprintf(stderr, "zoom %d digest %08x\n", z, digest);
        CHECK(digest == native[z]);
    }
    auto city = std::make_unique<sim::CityModel>();
    ui::MapNavigation nav;
    CHECK(!nav.Pick(*city, 0, 0));
    nav.Resize(800, 600);
    CHECK(!nav.Pick(*city, -1, 0) && !nav.Pick(*city, 800, 300));
    CHECK(!nav.Pick(*city, 400, 600) && !nav.Pick(*city, 400, -1));
    const auto a = nav.Pick(*city, 400, 300);
    nav.Resize(0, 0);
    CHECK(!nav.Pick(*city, 400, 300));
    nav.Resize(800, 600);
    nav.Pan(-25, 35);
    const auto b = nav.Pick(*city, 375, 335);
    CHECK(a && b && a->x == b->x && a->y == b->y);
    nav.Pan(INT_MIN, INT_MAX);
    CHECK(!nav.Pick(*city, 400, 300));
    return 0;
}
