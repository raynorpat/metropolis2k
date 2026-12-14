#include "ui/PaletteRouting.h"
#include <cstdio>
#include <set>

#define CHECK(c) do { if (!(c)) { std::fprintf(stderr, "PaletteRouting line %d: %s\n", __LINE__, #c); return 1; } } while (0)

int main()
{
    using namespace sc2k::ui;
    PaletteRouting tools;
    CHECK(tools.Selected() == 21 && tools.Cursor(1024) == 1011);
    CHECK(!tools.Press(61,12) && !tools.Press(0,0));
    CHECK(tools.Press(4,12) && tools.Pressed() == 0);
    CHECK(tools.Release(33,12) == -1 && tools.Selected() == 21);
    CHECK(tools.Press(4,12));
    tools.Cancel();
    CHECK(tools.Release(4,12) == -1 && tools.Selected() == 21);
    CHECK(tools.Press(33,12) && tools.Release(33,12) == 1);
    CHECK(tools.Select(1) && tools.Cursor(799) == 3003);
    CHECK(tools.Select(1,32837) && tools.Cursor(800) == 2016);
    CHECK(!tools.Select(1,32838) && tools.Command(1) == 32837);
    CHECK(tools.Select(6) && tools.Cursor(1023) == 2021);
    CHECK(tools.Select(1) && tools.Cursor(1024) == 1016);
    CHECK(tools.Select(16) && tools.Cursor(1280) == 1023);
    CHECK(tools.Select(17) && tools.Selected() == 16);
    CHECK(tools.Select(18) && tools.Selected() == 16);
    CHECK(tools.Select(4,32840) && tools.Underground() == true);
    CHECK(tools.Select(4,32841) && !tools.Underground().has_value());
    CHECK(tools.Select(7,32859) && tools.Underground() == true);
    CHECK(tools.Select(7,32861) && !tools.Underground().has_value());
    CHECK(tools.Select(9) && tools.Underground() == false);
    tools.Escape();
    CHECK(tools.Selected() == -1 && tools.Cursor(1920) == 0);
    CHECK(!tools.Select(-1) && !tools.Select(34) && !tools.Select(65535));
    CHECK(!tools.Select(2) && !tools.Select(5));
    sc2k::sim::AvailabilityMasks masks{};
    masks.fill(0xffffffff);
    masks[6] = 5;
    tools.SetMasks(masks);
    CHECK(!tools.Select(6,32854) && tools.Select(6,32855));
    masks[6] = 1;
    tools.SetMasks(masks);
    CHECK(tools.Selected() == -1 && tools.Command(6) == 32853);
    std::set<int> ids;
    int width = 0;
    for (int slot=0; slot<34; ++slot) {
        const auto icon = tools.Icon(slot);
        CHECK(icon.left == width && icon.top == 0 && icon.bottom <= 23);
        width = icon.right;
        for (int j=0; j<tools.Count(slot); ++j)
            CHECK(ids.insert(tools.CommandAt(slot,j)).second);
    }
    CHECK(width == 865 && ids.size() == 53 && *ids.begin() == 32831 && *ids.rbegin() == 32883);
    return 0;
}
