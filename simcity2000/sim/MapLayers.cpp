#include "sim/MapLayers.h"

namespace sc2k::sim {

std::optional<std::size_t> TileIndex(int x, int y)
{
    if (x < 0 || x >= 128 || y < 0 || y >= 128) return std::nullopt;
    return static_cast<std::size_t>(x) * 128 + static_cast<std::size_t>(y);
}

} // namespace sc2k::sim
