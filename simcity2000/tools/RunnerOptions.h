#pragma once
#include "sim/Random.h"
#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace sc2k::tools {
enum class RunnerMode { Run, Compare, Help };
struct RunnerOptions {
    RunnerMode mode = RunnerMode::Run;
    std::filesystem::path city, assets, report;
    std::optional<std::filesystem::path> decisionScript;
    std::filesystem::path compareLeft, compareRight;
    int ticks = 0;
    sim::RandomState seeds;
    std::optional<std::uint8_t> growthRootCost;
    std::uint32_t traceLimit = 1024;
};
struct RunnerOptionsResult {
    std::optional<RunnerOptions> options;
    std::string error;
};
// Arguments exclude the executable name. No IO or process-global state.
using RunnerArgument = std::filesystem::path::string_type;
RunnerOptionsResult ParseRunnerOptions(const std::vector<RunnerArgument>& arguments);
} // namespace sc2k::tools
