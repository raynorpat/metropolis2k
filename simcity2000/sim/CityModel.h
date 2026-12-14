#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>

namespace sc2k::sim {

// The city grid is fixed by the .sc2 format: 128 x 128 tiles.
inline constexpr std::size_t kCityWidth = 128;
inline constexpr std::size_t kCityHeight = 128;
inline constexpr std::size_t kTileCount = kCityWidth * kCityHeight;

inline constexpr std::size_t kAltmSize = kTileCount * 2;
inline constexpr std::size_t kMiscSize = 4800;
inline constexpr std::size_t kCnamSize = 32;

// Remaining documented uncompressed chunk sizes. The 16,384-byte tile/state
// arrays use kTileCount directly in the loader's chunk table.
inline constexpr std::size_t kXlabSize = 6400;
inline constexpr std::size_t kXmicSize = 1200;
inline constexpr std::size_t kXthgSize = 480;
inline constexpr std::size_t kXtrfSize = 4096;
inline constexpr std::size_t kXpltSize = 4096;
inline constexpr std::size_t kXvalSize = 4096;
inline constexpr std::size_t kXcrmSize = 4096;
inline constexpr std::size_t kXplcSize = 1024;
inline constexpr std::size_t kXfirSize = 1024;
inline constexpr std::size_t kXpopSize = 1024;
inline constexpr std::size_t kXrogSize = 1024;
inline constexpr std::size_t kXgrpSize = 3328;

// Plain-data model shared by the loaders, renderer and (later) simulation.
// ALTM holds decoded elevation words; byte tile planes retain file order.
// Both use native index x*128+y, matching the renderer. MISC is kept raw because
// its fields are consumed by later simulation work.
struct CityModel
{
    std::array<std::uint16_t, kTileCount> altm{};
    std::array<std::uint8_t, kTileCount> xter{};
    std::array<std::uint8_t, kTileCount> xbld{};
    std::array<std::uint8_t, kTileCount> xzon{};
    std::array<std::uint8_t, kTileCount> xbit{};
    std::array<std::uint8_t, kMiscSize> misc{};
    // Decoded file snapshots, not initialized runtime simulation maps. A missing
    // optional chunk stays disengaged, including when a native initializer later
    // supplies a default (XLAB/XGRP). Multi-byte ancillary fields retain file byte
    // order for explicit decoding by their runtime owners.
    std::optional<std::array<std::uint8_t, kCnamSize>> cnam;
    std::optional<std::array<std::uint8_t, kTileCount>> xund;
    std::optional<std::array<std::uint8_t, kTileCount>> xtxt;
    std::optional<std::array<std::uint8_t, kXlabSize>> xlab;
    std::optional<std::array<std::uint8_t, kXmicSize>> xmic;
    std::optional<std::array<std::uint8_t, kXthgSize>> xthg;
    std::optional<std::array<std::uint8_t, kXtrfSize>> xtrf;
    std::optional<std::array<std::uint8_t, kXpltSize>> xplt;
    std::optional<std::array<std::uint8_t, kXvalSize>> xval;
    std::optional<std::array<std::uint8_t, kXcrmSize>> xcrm;
    std::optional<std::array<std::uint8_t, kXplcSize>> xplc;
    std::optional<std::array<std::uint8_t, kXfirSize>> xfir;
    std::optional<std::array<std::uint8_t, kXpopSize>> xpop;
    std::optional<std::array<std::uint8_t, kXrogSize>> xrog;
    std::optional<std::array<std::uint8_t, kXgrpSize>> xgrp;
    std::string name;
    std::size_t chunkCount = 0;
};

} // namespace sc2k::sim
