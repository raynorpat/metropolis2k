#pragma once

#include "sim/CityModel.h"

#include <cstddef>
#include <filesystem>
#include <string>
#include <vector>
#include <cstdint>

namespace sc2k::data {

// Structured loader error: which chunk failed, where it starts in the file, and
// a human-readable reason. Container-level failures leave chunkId empty.
struct CityFileError
{
    std::string chunkId;
    std::size_t offset = 0;
    std::string message;

    // "chunk 'MISC' at 0x34: ..." (or without the chunk prefix). The app layer
    // can show this directly in a message box.
    std::string Format() const;
};

struct ScenarioData {
    std::array<std::uint8_t,52> conditions{};
    std::string summary,description;
    // Only recognized scenario records may be omitted on conversion to a city.
    std::size_t metadataChunks=0;
    std::vector<std::uint8_t> picture;
    unsigned width=0,height=0;
    unsigned Months() const { return conditions[8]*256u+conditions[9]; }
    bool Playable() const {
        return present && Months() && (!(conditions[4] || conditions[5]) ||
            (conditions[6]<128 && conditions[7]<128));
    }
    bool present=false;
};

struct CityFileResult
{
    bool ok = false;
    sim::CityModel city;
    CityFileError error;
    ScenarioData scenario;

    explicit operator bool() const noexcept { return ok; }
};

// Both load methods report container and chunk failures through CityFileResult::error.
class CityFile
{
public:
    // Encode only the modeled city chunks. The caller supplies file-order MISC
    // and CNAM snapshots. Scenario metadata and live session state are separate.
    static std::vector<std::uint8_t> EncodeCity(const sim::CityModel& city);
    static CityFileResult Load(const std::filesystem::path& path);
    // Decode a captured input lease without reopening a path. Shares the path
    // parser and error contract; result owns every byte and retains no pointers.
    static CityFileResult LoadBytes(const std::vector<std::uint8_t>& bytes);
};

} // namespace sc2k::data
