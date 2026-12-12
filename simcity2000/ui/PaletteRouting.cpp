#include "ui/PaletteRouting.h"

namespace sc2k::ui {
namespace {
// Menu 136 uses non-contiguous groups. Slots 15..17 are sentinels.
struct Group { int first, count; };
constexpr Group groups[] = {
    {32831,5}, {32836,2}, {32850,3}, {32838,2}, {32840,5},
    {32845,5}, {32853,5}, {32858,5}, {32863,2}, {32865,2},
    {32867,2}, {32869,2}, {32871,4}, {32875,4}, {32879,5}
};
}

PaletteRouting::PaletteRouting()
{
    masks_.fill(0xffffffffu);
    // Unimplemented information windows, visibility toggles and help.
    for (int i = 23; i <= 33; ++i)
        if (i != 32) layout_.SetEnabled(i,false);
}

ToolRect PaletteRouting::Icon(int slot)
{
    // 004B0398 describes the packed 865 x 23 strip, not the hit rectangles.
    if (slot < 0 || slot >= 34) return {};
    struct Run { int count, width, height; };
    constexpr Run runs[] = {
        {15,23,23}, {2,29,22}, {2,29,21}, {3,23,23},
        {6,23,19}, {4,33,14}, {1,43,14}, {1,22,14}
    };
    int x = 0;
    for (auto [count,w,h] : runs) {
        if (slot < count) return {x+slot*w,0,x+(slot+1)*w,h};
        slot -= count;
        x += count*w;
    }
    return {};
}

int PaletteRouting::Count(int slot)
{
    return slot >= 0 && slot < 15 ? groups[slot].count : 0;
}

int PaletteRouting::CommandAt(int slot, int index)
{
    return index >= 0 && index < Count(slot) ? groups[slot].first + index : 0;
}

int PaletteRouting::Command(int slot) const
{
    return Count(slot) ? CommandAt(slot,choices_[slot]) : 0;
}

bool PaletteRouting::Available(int slot, int index) const
{
    return CommandAt(slot,index) && (masks_[slot] & (1u << index));
}

void PaletteRouting::SetMasks(const sim::AvailabilityMasks& masks)
{
    masks_ = masks;
    for (int i=0; i<15; ++i) {
        if (!Available(i,choices_[i])) {
            if (selected_ == i) selected_ = -1;
            choices_[i] = 0;
            while (choices_[i] < Count(i) && !Available(i,choices_[i])) ++choices_[i];
        }
        layout_.SetEnabled(i,i != 2 && choices_[i] < Count(i));
    }
}

void PaletteRouting::ZoomLimits(bool out, bool in)
{
    layout_.SetEnabled(19,out);
    layout_.SetEnabled(20,in);
}

bool PaletteRouting::Press(int x, int y)
{
    pressed_ = layout_.Hit(x,y);
    return pressed_ >= 0;
}

int PaletteRouting::Release(int x, int y)
{
    const int slot = pressed_;
    Cancel();
    return layout_.Hit(x,y) == slot ? slot : -1;
}

bool PaletteRouting::Select(int slot, int command)
{
    if (!layout_.Enabled(slot)) return false;
    if (command) {
        if (!Count(slot) || command < groups[slot].first) return false;
        const int index = command - groups[slot].first;
        if (!Available(slot,index)) return false;
        choices_[slot] = index;
    }
    if (slot <= 16 || slot == 21) selected_ = slot;
    return true;
}

int PaletteRouting::Cursor(int screenWidth) const
{
    // 0041C0B8 chooses the cursor. 0041EDB0 loads one screen-size family.
    constexpr int cursors[] = {2,3,28,8,19,24,21,22,25,4,5,6,7,20,26,27,23};
    if (selected_ < 0) return 0;
    const int id = selected_ == 21 ? 11 : selected_ == 1 && choices_[1] ? 16 : cursors[selected_];
    return (screenWidth < 800 ? 3000 : screenWidth < 1024 ? 2000 : 1000) + id;
}

std::optional<bool> PaletteRouting::Underground() const
{
    if (selected_ <= 0 || selected_ >= 15) return std::nullopt;
    const auto choice = choices_[selected_];
    if (selected_ == 4 && choice == 1) return std::nullopt;
    if (selected_ == 7 && (choice == 3 || choice == 4)) return std::nullopt;
    return (selected_ == 4 && choice == 0) || (selected_ == 7 && choice == 1);
}
}
