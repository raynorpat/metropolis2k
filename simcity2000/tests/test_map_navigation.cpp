#include "ui/MapNavigation.h"
#include <climits>
#include <cstdio>

#define CHECK(condition) do { if (!(condition)) { \
    std::fprintf(stderr, "FAIL navigation:%d: %s\n", __LINE__, #condition); return 1; } } while (0)

int RunMapNavigationTests()
{
    sc2k::ui::MapNavigation n;
    n.Resize(800, 600);
    CHECK(n.Viewport().background == 130); // Original PALETTERGB(55,23,0).
    CHECK(n.Viewport().zoom == sc2k::render::Zoom::Medium);
    CHECK(n.Viewport().originX == 392 && n.Viewport().originY == -188);
    n.Pan(30, -20);
    CHECK(n.Viewport().originX == 422 && n.Viewport().originY == -208);
    n.Resize(1000, 800);
    CHECK(n.Viewport().originX == 522 && n.Viewport().originY == -108);
    // Zoom about a screen point, then reverse it without moving that point.
    n.Zoom(1, 400, 300);
    CHECK(n.Viewport().zoom == sc2k::render::Zoom::Large);
    CHECK(n.Viewport().originX == 644 && n.Viewport().originY == -516);
    n.Zoom(1, 400, 300);
    CHECK(n.Viewport().originX == 644);
    n.Zoom(-1, 400, 300);
    CHECK(n.Viewport().originX == 522 && n.Viewport().originY == -108);
    n.Zoom(-1, 400, 300);
    CHECK(n.Viewport().zoom == sc2k::render::Zoom::Small);
    n.Zoom(-1, 0, 0);
    CHECK(n.Viewport().zoom == sc2k::render::Zoom::Small);
    // Minimize events must not recenter or discard navigation.
    const auto before = n.Viewport();
    n.Resize(0, 0);
    CHECK(n.Viewport().originX == before.originX && n.Viewport().originY == before.originY);
    n.Reset();
    CHECK(n.Viewport().originX == 496 && n.Viewport().originY == 156);
    n.Pan(INT_MAX, INT_MIN);
    CHECK(n.Viewport().originX == INT_MAX);
    n.Pan(INT_MAX, INT_MIN);
    CHECK(n.Viewport().originY == INT_MIN);
    n.Zoom(1, INT_MIN, INT_MAX);
    CHECK(n.Viewport().originX == INT_MAX && n.Viewport().originY == INT_MIN);
    return 0;
}
