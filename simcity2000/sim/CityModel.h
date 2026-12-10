#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>

namespace sc2k::sim {

// The city grid is fixed by the .sc2 format: 128 x 128 tiles.
inline constexpr std::size_t kCityWidth = 128;
inline constexpr std::size_t kCityHeight = 128;
inline constexpr std::size_t kTileCount = kCityWidth * kCityHeight;

inline constexpr std::size_t kAltmSize = kTileCount * 2;
inline constexpr std::size_t kMiscSize = 4800;
inline constexpr std::size_t kCnamSize = 32;

// Plain-data model shared by the loaders, renderer and (later) simulation.
// ALTM stores one big-endian uint16 elevation per tile; the remaining tile
// arrays store one byte per tile in row-major order. MISC is kept raw because
// its fields are consumed by later simulation work.
struct CityModel
{
    std::array<std::uint16_t, kTileCount> altm{};
    std::array<std::uint8_t, kTileCount> xter{};
    std::array<std::uint8_t, kTileCount> xbld{};
    std::array<std::uint8_t, kTileCount> xzon{};
    std::array<std::uint8_t, kTileCount> xbit{};
    std::array<std::uint8_t, kMiscSize> misc{};
    std::string name;
    std::size_t chunkCount = 0;
};

} // namespace sc2k::sim
