#pragma once

#include <cstddef>
#include <optional>

namespace sc2k::sim {

// Native tile-plane order: first coordinate selects a row of128 tiles, second
// selects its element. This also matches the renderer and retained file planes.
std::optional<std::size_t> TileIndex(int x, int y);

} // namespace sc2k::sim
