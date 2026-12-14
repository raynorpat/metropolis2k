#include "sim/MapLayers.h"

namespace sc2k::sim {

std::optional<std::size_t> TileIndex(int x, int y)
{
    if (x < 0 || x >= 128 || y < 0 || y >= 128) return std::nullopt;
    return static_cast<std::size_t>(x) * 128 + static_cast<std::size_t>(y);
}

std::optional<std::size_t> StatisticsIndex(int x, int y)
{
    if (x < 0 || x >= 64 || y < 0 || y >= 64) return std::nullopt;
    return static_cast<std::size_t>(x) * 64 + static_cast<std::size_t>(y);
}
std::optional<std::size_t> CoverageIndex(int x, int y)
{
    if (x < 0 || x >= 32 || y < 0 || y >= 32) return std::nullopt;
    return static_cast<std::size_t>(x) * 32 + static_cast<std::size_t>(y);
}
std::optional<std::size_t> TileToStatisticsIndex(int x, int y)
{
    if (!TileIndex(x, y)) return std::nullopt;
    return StatisticsIndex(x / 2, y / 2);
}
std::optional<std::size_t> TileToCoverageIndex(int x, int y)
{
    if (!TileIndex(x, y)) return std::nullopt;
    return CoverageIndex(x / 4, y / 4);
}

namespace {
std::optional<std::size_t> ScratchIndex(ScratchView view, int x, int y)
{
    int width, rowBase = 0;
    switch (view) {
    case ScratchView::Full128: width = 128; break;
    case ScratchView::Coarse64: width = 64; break;
    case ScratchView::Primary32: width = 32; break;
    case ScratchView::Secondary32: width = 32; rowBase = 32; break;
    default: return std::nullopt;
    }
    if (x < 0 || x >= width || y < 0 || y >= width) return std::nullopt;
    return TileIndex(x + rowBase, y);
}
}

std::optional<std::int16_t> StatisticsScratch::Read(ScratchView view, int x, int y) const
{
    const auto index = ScratchIndex(view, x, y);
    if (!index) return std::nullopt;
    return cells_[*index];
}
bool StatisticsScratch::Write(ScratchView view, int x, int y, std::int16_t value)
{
    const auto index = ScratchIndex(view, x, y);
    if (!index) return false;
    cells_[*index] = value;
    return true;
}

} // namespace sc2k::sim
