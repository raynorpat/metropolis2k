#pragma once
#include "sim/MarkerSprite.h"
#include <array>
#include <cstddef>
#include <map>
#include <optional>
#include <string>
#include <vector>
namespace sc2k::tools {
class ProtectedReportInputs;
struct HeadlessSpriteAssets {
    std::vector<sim::MarkerSpriteMetrics> metrics;
    std::map<std::string,std::string> artifactHashes;
};
// Indices select SPECIAL, LARGE, SMALLMED, in that order, from an existing
// input lease. Each hash and decoder consumes the same captured byte buffer.
// Retains only owned metrics/hashes, never rasters, input pointers or paths.
std::optional<HeadlessSpriteAssets> LoadHeadlessSpriteAssets(const ProtectedReportInputs& inputs,
    const std::array<std::size_t,3>& bankIndices,std::string& error);
} // namespace sc2k::tools
