#pragma once

#include <array>

namespace sc2k::ui {
struct ToolRect {
    int left, top, right, bottom;
    bool Contains(int x, int y) const {
        return left <= x && x < right && top <= y && y < bottom;
    }
};

struct ToolMenuItem {
    int menu, position;
    bool sentinel;
};

class ToolLayout {
public:
    static constexpr int CityWidth = 96, CityHeight = 393;
    static ToolLayout City();
    // IDD_MAPGRAPH1 uses dialog units. Supply mapped control bounds for pixel hits.
    static ToolLayout MapDialog();
    static ToolLayout MapDialog(const std::array<ToolRect, 10>& controls);
    int Count() const { return count_; }
    ToolRect Bounds(int i) const { return Valid(i) ? items_[i].rect : ToolRect{}; }
    ToolMenuItem MenuItem(int i) const;
    bool InGrip(int x, int y) const;
    bool Enabled(int i) const;
    bool SetEnabled(int i, bool enabled);
    bool SetSeparator(int i, bool separator);
    int Hit(int x, int y) const;

private:
    struct Item { ToolRect rect{}; bool enabled = true, separator = false; };
    ToolLayout(int menu, int count) : menu_(menu), count_(count) {}
    bool Valid(int i) const { return i >= 0 && i < count_; }
    int menu_, count_;
    std::array<Item, 34> items_{};
};
}
