#pragma once

#include <cstddef>
#include <cstdint>
#include <array>
#include <optional>

namespace sc2k::sim {

// Native tile-plane order: first coordinate selects a row of128 tiles, second
// selects its element. This also matches the renderer and retained file planes.
std::optional<std::size_t> TileIndex(int x, int y);
// Coordinates already in the named plane's resolution.
std::optional<std::size_t> StatisticsIndex(int x, int y); //64x64, x*64+y.
std::optional<std::size_t> CoverageIndex(int x, int y); //32x32, x*32+y.
// Tile coordinates are checked before native positive-coordinate /2 or /4.
std::optional<std::size_t> TileToStatisticsIndex(int x, int y);
std::optional<std::size_t> TileToCoverageIndex(int x, int y);

// Fixed views of ONE native128x128 signed16 allocation, stride128 elements.
// Secondary32 starts at physical row32 and overlaps Coarse64, not Primary32.
enum class ScratchView { Full128, Coarse64, Primary32, Secondary32 };
class StatisticsScratch
{
public:
    using Storage = std::array<std::int16_t, 128 * 128>;
    // No inferred zero default: load/initialization must supply the complete seed.
    explicit StatisticsScratch(const Storage& seed) : cells_(seed) {}
    std::optional<std::int16_t> Read(ScratchView view, int x, int y) const;
    bool Write(ScratchView view, int x, int y, std::int16_t value);

private:
    Storage cells_;
};

} // namespace sc2k::sim
