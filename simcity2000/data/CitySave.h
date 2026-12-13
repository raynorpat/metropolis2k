#pragma once

#include <filesystem>
#include <optional>
#include <string>

namespace sc2k::sim { class SimulationSession; }

namespace sc2k::data {

enum class CitySaveMode { CreateNew, Replace };
struct CitySaveTarget {
    std::filesystem::path path;
    CitySaveMode mode = CitySaveMode::CreateNew;
};
enum class CitySaveResult { Saved, Cancelled, Failed };

// A dismissed file or overwrite dialog supplies nullopt. Only Saved allows
// the document to adopt the destination and clear its modified flag.
CitySaveResult SaveCity(const sim::SimulationSession& session,
                        const std::optional<CitySaveTarget>& target, std::string& error);

} // namespace sc2k::data
