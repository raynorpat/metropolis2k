#include "ToolLayout.h"
#include <algorithm>

namespace sc2k::ui {
ToolLayout ToolLayout::City()
{
    // 00404F90 initializes 34 RECTs at 004B0170. Slots 22–27 run down columns.
    constexpr ToolRect source[] = {
        {1,1,30,30}, {30,1,59,30}, {59,1,88,30},
        {1,31,30,60}, {30,31,59,60}, {59,31,88,60},
        {1,61,30,90}, {30,61,59,90}, {59,61,88,90},
        {1,91,30,120}, {30,91,59,120}, {59,91,88,120},
        {1,121,30,150}, {30,121,59,150}, {59,121,88,150},
        {10,151,45,179}, {45,151,80,179}, {10,180,45,207}, {45,180,80,207},
        {2,208,31,237}, {31,208,60,237}, {60,208,89,237},
        {2,238,31,263}, {2,264,31,289}, {2,290,31,315},
        {31,238,60,263}, {31,264,60,289}, {31,290,60,315},
        {6,316,45,336}, {45,316,84,336}, {6,337,45,357}, {45,337,84,357},
        {4,358,56,378}, {58,358,86,378}
    };
    static_assert(sizeof(source) / sizeof(*source) == 34);
    ToolLayout layout(136, 34);
    for (int i = 0; i < layout.Count(); ++i) {
        // 0041E11B offsets by the inside origin minus one horizontal pixel.
        // 0041CB17 clips to the inside client rectangle before scanning.
        const auto r = source[i];
        layout.items_[i].rect = {r.left + 2, r.top + 11,
                                 std::min(r.right + 2, CityWidth - 6), r.bottom + 11};
    }
    for (int i : {2, 5, 19}) layout.SetEnabled(i, false); // 00406C83 and following
    return layout;
}

ToolLayout ToolLayout::MapDialog()
{
    std::array<ToolRect, 10> controls{};
    for (int i = 0; i < 9; ++i) {
        const int x = 5 + 25 * (i % 2), y = 5 + 20 * (i / 2);
        controls[i] = {x, y, x + 25, y + 20};
    }
    controls[9] = {20, 110, 45, 129};
    return MapDialog(controls);
}

ToolLayout ToolLayout::MapDialog(const std::array<ToolRect, 10>& controls)
{
    ToolLayout layout(185, 10);
    for (int i = 0; i < layout.Count(); ++i) layout.items_[i].rect = controls[i];
    return layout;
}

ToolMenuItem ToolLayout::MenuItem(int i) const
{
    if (!Valid(i) || (menu_ == 136 && i >= 18)) return {0, -1, false};
    const bool sentinel = menu_ == 136 ? i >= 15 :
        (i == 2 || i == 3 || i == 6 || i == 7 || i == 9);
    return {menu_, i, sentinel};
}

bool ToolLayout::InGrip(int x, int y) const
{
    return menu_ == 136 && x >= 0 && x < CityWidth && y >= 0 && y <= 11;
}

bool ToolLayout::Enabled(int i) const
{
    return Valid(i) && items_[i].enabled && !items_[i].separator;
}

bool ToolLayout::SetEnabled(int i, bool enabled)
{
    if (!Valid(i)) return false;
    items_[i].enabled = enabled;
    return true;
}

bool ToolLayout::SetSeparator(int i, bool separator)
{
    if (!Valid(i)) return false;
    items_[i].separator = separator;
    return true;
}

int ToolLayout::Hit(int x, int y) const
{
    for (int i = 0; i < count_; ++i)
        if (Enabled(i) && Bounds(i).Contains(x, y)) return i;
    return -1;
}
}
