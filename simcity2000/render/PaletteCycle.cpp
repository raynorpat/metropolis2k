#include "render/PaletteCycle.h"
#include <algorithm>

namespace sc2k::render {
void CyclePalette(data::PaletteResult& palette, bool wrapped)
{
    // 004489FC reads the previous frame through the table at 004D0348.
    auto c = palette.colors.begin();
    for (int start : {171, 179, 187})
        std::rotate(c + start, c + start + 1, c + start + 8);
    std::rotate(c + 195, c + 196, c + 199);
    // Entry 199 is fixed. The remaining groups run in reverse.
    std::rotate(c + 200, c + 207, c + 208);
    std::rotate(c + 208, c + 211, c + 212);
    std::rotate(c + 212, c + 219, c + 220);
    if (!wrapped) return;

    // 004D03B0 ends in 14,0. Copy the old 224 before swapping pairs.
    c[239] = c[224];
    for (int i = 224; i < 238; i += 2)
        std::swap(c[i], c[i + 1]);
}
}
