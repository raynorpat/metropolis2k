#include "render/TileBlitter.h"
#include <algorithm>
#include <cstdint>

namespace sc2k::render {
bool BlitSprite(Dib& target, const data::Sprite& sprite, int x, int y, bool mirror, bool roadOnly)
{
    if (!target.Pixels() || sprite.width <= 0 || sprite.height <= 0) return false;
    const auto size = static_cast<std::uint64_t>(sprite.width) * sprite.height;
    if (sprite.pixels.size() != size || sprite.mask.size() != size) return false;

    // Widen before negation/addition so even completely offscreen INT_MIN/MAX
    // placements are well-defined. Clip before touching either pixel buffer.
    using Wide = std::int64_t;
    const Wide left = std::max<Wide>(0, x);
    const Wide top = std::max<Wide>(0, y);
    const Wide right = std::min<Wide>(target.Width(), Wide(x) + sprite.width);
    const Wide bottom = std::min<Wide>(target.Height(), Wide(y) + sprite.height);
    for (Wide dy = top; dy < bottom; ++dy) {
        auto* row = target.Pixels() + static_cast<std::size_t>(dy) * target.Stride();
        for (Wide dx = left; dx < right; ++dx) {
            const Wide sx = mirror ? sprite.width - 1 - (dx - x) : dx - x;
            const auto i = static_cast<std::size_t>(dy - y) * sprite.width +
                           static_cast<std::size_t>(sx);
            if (sprite.mask[i] && (!roadOnly || row[dx]==0xa1)) row[dx] = sprite.pixels[i];
        }
    }
    return true;
}
} // namespace sc2k::render
