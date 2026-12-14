#pragma once

#include "data/Palette.h"

namespace sc2k::render {
// One delivered heartbeat. The shared clock wraps to zero every eighth beat.
void CyclePalette(data::PaletteResult& palette, bool wrapped);
}
