#include "ui/ToolLayout.h"
#include <cstdio>
#include <set>
#include <utility>

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "ToolHitTest line %d: %s\n", __LINE__, #x); return 1; } } while (0)

int main()
{
    using namespace sc2k::ui;
    auto city = ToolLayout::City();
    auto map = ToolLayout::MapDialog();
    CHECK(city.Count() == 34 && map.Count() == 10);
    CHECK(city.Hit(3, 11) == -1 && city.Hit(3, 12) == 0 && city.Hit(31, 40) == 0);
    CHECK(city.Hit(32, 12) == 1 && city.Hit(61, 12) == -1);
    CHECK(city.Hit(3, 41) == -1 && city.Hit(3, 42) == 3);
    CHECK(city.Hit(2, 12) == -1 && city.Hit(90, 44) == -1);
    CHECK(city.Hit(89, 74) == 8 && city.Hit(12, 162) == 15);
    CHECK(city.Hit(4, 275) == 23 && city.Hit(33, 249) == 25);
    CHECK(city.Hit(58, 370) == -1 && city.Hit(60, 370) == 33);
    CHECK(city.Hit(60, 389) == -1 && city.Hit(-1, 2) == -1);
    CHECK(city.InGrip(0, 11) && !city.InGrip(0, 12) && !map.InGrip(0, 0));
    CHECK(!city.Enabled(2) && !city.Enabled(5) && !city.Enabled(19));
    CHECK(city.Hit(61, 12) == -1 && city.SetEnabled(2, true) && city.Hit(61, 12) == 2);
    CHECK(city.SetSeparator(2, true) && city.Hit(61, 12) == -1);
    CHECK(!city.SetEnabled(-1, true) && !map.SetSeparator(10, true));
    CHECK(map.Hit(29, 24) == 0 && map.Hit(30, 24) == 1 && map.Hit(5, 25) == 2);
    CHECK(map.Hit(30, 85) == -1 && map.Hit(20, 110) == 9 && map.Hit(45, 128) == -1);
    std::set<std::pair<int, int>> sentinels;
    for (auto layout : {ToolLayout::City(), map}) {
        for (int i = 0; i < layout.Count(); ++i) {
            auto r = layout.Bounds(i);
            CHECK(layout.SetEnabled(i, true));
            CHECK(layout.Hit(r.left, r.top) == i);
            CHECK(layout.Hit(r.right - 1, r.bottom - 1) == i);
            CHECK(layout.Hit(r.right, r.bottom - 1) != i && layout.Hit(r.left, r.bottom) != i);
            auto key = layout.MenuItem(i);
            if (key.sentinel) sentinels.emplace(key.menu, key.position);
        }
    }
    CHECK(sentinels.size() == 8);
    for (int i : {15,16,17}) CHECK(sentinels.count({136,i}));
    for (int i : {2,3,6,7,9}) CHECK(sentinels.count({185,i}));
    CHECK(city.MenuItem(18).menu == 0 && map.MenuItem(10).menu == 0);
    return 0;
}
