#pragma once

#include <array>
#include <cstdint>
#include <optional>

namespace sc2k::sim {
using CornerMarkers = std::array<std::uint16_t, 16>; // Four rotations, four corners each
using BuildingSizes = std::array<std::int16_t, 144>; // IDs0x70..0xFF
using AvailabilityMasks = std::array<std::uint32_t, 18>;
using GraphSeriesValues = std::array<std::int32_t, 16>;

// Data from a successfully verified build input. Missing supplied assets are
// explicit; a stale generated file must never enable this provider.
std::optional<GraphSeriesValues> OriginalGraphMinima();
std::optional<AvailabilityMasks> OriginalAvailabilityMasks();
std::optional<BuildingSizes> OriginalBuildingSizes();
std::optional<CornerMarkers> OriginalCornerMarkers();
} // namespace sc2k::sim
