#pragma once

#include "data/SpriteBank.h"
#include "render/Dib.h"

namespace sc2k::render {

// x/y locate the sprite's top left, matching 0x00471B67. Literal index zero
// is opaque. Traffic blits additionally require destination index 161.
bool BlitSprite(Dib& target, const data::Sprite& sprite, int x, int y,
                bool mirror = false, bool roadOnly = false);

} // namespace sc2k::render
