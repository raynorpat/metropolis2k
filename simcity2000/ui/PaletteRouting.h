#pragma once
#include "ui/ToolLayout.h"
#include "sim/OriginalTables.h"

namespace sc2k::ui {
class PaletteRouting
{
public:
    PaletteRouting();
    const ToolLayout& Layout() const { return layout_; }
    static ToolRect Icon(int slot);
    static int Count(int slot);
    static int CommandAt(int slot, int index);
    int Command(int slot) const;
    bool Available(int slot, int index) const;
    void SetMasks(const sim::AvailabilityMasks& masks);
    void ZoomLimits(bool out, bool in);
    int Pressed() const { return pressed_; }
    int Selected() const { return selected_; }
    bool Press(int x, int y);
    int Release(int x, int y);
    void Cancel() { pressed_ = -1; }
    void Escape() { Cancel(); selected_ = -1; }
    bool Select(int slot, int command = 0);
    int Cursor(int screenWidth) const;
    std::optional<bool> Underground() const;
private:
    ToolLayout layout_ = ToolLayout::City();
    sim::AvailabilityMasks masks_{};
    std::array<int,15> choices_{};
    int selected_ = 21, pressed_ = -1;
};
}
