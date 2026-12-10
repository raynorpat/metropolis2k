#include "data/CityFile.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <exception>
#include <fstream>
#include <limits>
#include <sstream>
#include <string_view>
#include <utility>
#include <vector>

namespace sc2k::data {

namespace {

constexpr std::size_t kFormHeaderSize = 12;
constexpr std::size_t kChunkHeaderSize = 8;

struct ChunkSpec
{
    std::string_view id;
    std::size_t uncompressedSize;
    bool raw;
};

// Uncompressed top-level chunk lengths from the SC2k-docs specification.
// ALTM and CNAM are stored raw; the rest are RLE-compressed.
constexpr std::array<ChunkSpec, 21> kAllChunkSpecs{{
    {"CNAM", 32, true},
    {"MISC", 4800, false},
    {"ALTM", 32768, true},
    {"XTER", 16384, false},
    {"XBLD", 16384, false},
    {"XZON", 16384, false},
    {"XUND", 16384, false},
    {"XTXT", 16384, false},
    {"XLAB", 6400, false},
    {"XMIC", 1200, false},
    {"XTHG", 480, false},
    {"XBIT", 16384, false},
    {"XTRF", 4096, false},
    {"XPLT", 4096, false},
    {"XVAL", 4096, false},
    {"XCRM", 4096, false},
    {"XPLC", 1024, false},
    {"XFIR", 1024, false},
    {"XPOP", 1024, false},
    {"XROG", 1024, false},
    {"XGRP", 3328, false},
}};

const ChunkSpec* FindSpec(std::string_view id)
{
    for (const ChunkSpec& spec : kAllChunkSpecs) {
        if (spec.id == id)
            return &spec;
    }
    return nullptr;
}

std::uint32_t ReadBe32(const std::vector<std::uint8_t>& bytes,
                       std::size_t offset)
{
    return (static_cast<std::uint32_t>(bytes[offset]) << 24) |
           (static_cast<std::uint32_t>(bytes[offset + 1]) << 16) |
           (static_cast<std::uint32_t>(bytes[offset + 2]) << 8) |
           static_cast<std::uint32_t>(bytes[offset + 3]);
}

bool StartsWith(const std::vector<std::uint8_t>& bytes, std::size_t offset,
                std::string_view text)
{
    if (offset > bytes.size() || bytes.size() - offset < text.size())
        return false;
    return std::equal(text.begin(), text.end(), bytes.begin() + offset);
}

bool LooksLikeKnownChunk(const std::vector<std::uint8_t>& bytes,
                         std::size_t offset)
{
    if (offset > bytes.size() || bytes.size() - offset < 4)
        return false;
    return FindSpec(std::string_view(
               reinterpret_cast<const char*>(bytes.data() + offset), 4)) != nullptr;
}

std::string Hex(std::size_t value)
{
    std::ostringstream text;
    text << "0x" << std::hex << value;
    return text.str();
}

CityFileResult Failure(std::string chunkId, std::size_t offset,
                       std::string message)
{
    CityFileResult result;
    result.ok = false;
    result.error.chunkId = std::move(chunkId);
    result.error.offset = offset;
    result.error.message = std::move(message);
    return result;
}

// SC2 RLE: 1..127 is a literal run, 129..255 repeats the next byte
// (control - 127) times. 0 and 128 are not valid control bytes.
bool DecodeRle(const std::uint8_t* data, std::size_t size,
               std::size_t expectedSize, std::vector<std::uint8_t>& out,
               std::string& message)
{
    out.clear();
    out.reserve(expectedSize);

    std::size_t position = 0;
    while (position < size) {
        const std::size_t controlOffset = position;
        const std::uint8_t control = data[position++];

        if (control == 0) {
            message = "invalid RLE control byte 0 at compressed offset " +
                      Hex(controlOffset);
            return false;
        }
        if (control < 128) {
            if (static_cast<std::size_t>(control) > size - position) {
                message = "truncated RLE literal at compressed offset " +
                          Hex(controlOffset);
                return false;
            }
            out.insert(out.end(), data + position, data + position + control);
            position += control;
        } else if (control == 128) {
            message = "invalid RLE control byte 128 at compressed offset " +
                      Hex(controlOffset);
            return false;
        } else {
            if (position >= size) {
                message = "truncated RLE repeat at compressed offset " +
                          Hex(controlOffset);
                return false;
            }
            const std::size_t count = static_cast<std::size_t>(control) - 127;
            out.insert(out.end(), count, data[position]);
            ++position;
        }

        if (out.size() > expectedSize) {
            message = "chunk expands past the expected " +
                      std::to_string(expectedSize) + " bytes";
            return false;
        }
    }

    if (out.size() != expectedSize) {
        message = "chunk expands to " + std::to_string(out.size()) +
                  " bytes, expected " + std::to_string(expectedSize);
        return false;
    }
    return true;
}

void ParseCityName(const std::uint8_t* data, std::string& name)
{
    // Win95 CNAM starts with 0x1F followed by the NUL-terminated name; older
    // files may store the name directly at byte 0.
    const std::size_t start = data[0] == 0x1F ? 1 : 0;
    std::size_t end = start;
    while (end < sim::kCnamSize && data[end] != 0)
        ++end;
    name.assign(reinterpret_cast<const char*>(data + start), end - start);
}

CityFileResult Parse(const std::vector<std::uint8_t>& bytes)
{
    if (bytes.size() < kFormHeaderSize) {
        return Failure({}, 0, "file is too small for a FORM header");
    }
    if (!StartsWith(bytes, 0, "FORM")) {
        return Failure({}, 0, "file does not start with FORM");
    }

    const std::uint64_t declaredSize = ReadBe32(bytes, 4);
    const std::uint64_t actualSize = bytes.size() - 8;
    if (declaredSize != actualSize) {
        return Failure({}, 4,
                       "FORM size " + Hex(static_cast<std::size_t>(declaredSize)) +
                           " does not match " + Hex(static_cast<std::size_t>(actualSize)) +
                           " data bytes");
    }
    if (!StartsWith(bytes, 8, "SCDH")) {
        return Failure({}, 8, "FORM type is not SCDH");
    }

    sim::CityModel city;
    bool seenMisc = false;
    bool seenAltm = false;
    bool seenXter = false;
    bool seenXbld = false;
    bool seenXzon = false;
    bool seenXbit = false;
    std::size_t chunkCount = 0;

    std::size_t offset = kFormHeaderSize;
    while (offset < bytes.size()) {
        const std::size_t remaining = bytes.size() - offset;
        if (remaining < kChunkHeaderSize) {
            std::string id;
            if (remaining > 0) {
                id.assign(reinterpret_cast<const char*>(bytes.data() + offset),
                          remaining < 4 ? remaining : 4);
            }
            return Failure(std::move(id), offset, "truncated chunk header");
        }

        const std::string id(
            reinterpret_cast<const char*>(bytes.data() + offset), 4);
        const std::uint32_t storedSize = ReadBe32(bytes, offset + 4);
        const std::size_t payloadOffset = offset + kChunkHeaderSize;
        ++chunkCount;

        if (storedSize > bytes.size() - payloadOffset) {
            return Failure(id, offset,
                           "truncated chunk payload: stored " +
                               std::to_string(storedSize) + " bytes, only " +
                               std::to_string(bytes.size() - payloadOffset) +
                               " available");
        }

        const std::uint8_t* payload = bytes.data() + payloadOffset;
        const ChunkSpec* spec = FindSpec(id);
        if (spec != nullptr) {
            if (spec->raw) {
                if (storedSize != spec->uncompressedSize) {
                    return Failure(id, offset,
                                   "raw chunk has " +
                                       std::to_string(storedSize) +
                                       " bytes, expected " +
                                       std::to_string(spec->uncompressedSize));
                }
                if (id == "CNAM") {
                    ParseCityName(payload, city.name);
                } else if (id == "ALTM") {
                    // ALTM is 128x128 big-endian uint16 elevations.
                    for (std::size_t tile = 0; tile < sim::kTileCount; ++tile) {
                        city.altm[tile] = static_cast<std::uint16_t>(
                            (static_cast<std::uint16_t>(payload[tile * 2]) << 8) |
                            static_cast<std::uint16_t>(payload[tile * 2 + 1]));
                    }
                    seenAltm = true;
                }
            } else {
                std::vector<std::uint8_t> decoded;
                std::string message;
                if (!DecodeRle(payload, storedSize, spec->uncompressedSize,
                               decoded, message)) {
                    return Failure(id, offset, std::move(message));
                }

                if (id == "MISC") {
                    std::copy(decoded.begin(), decoded.end(), city.misc.begin());
                    seenMisc = true;
                } else if (id == "XTER") {
                    std::copy(decoded.begin(), decoded.end(), city.xter.begin());
                    seenXter = true;
                } else if (id == "XBLD") {
                    std::copy(decoded.begin(), decoded.end(), city.xbld.begin());
                    seenXbld = true;
                } else if (id == "XZON") {
                    std::copy(decoded.begin(), decoded.end(), city.xzon.begin());
                    seenXzon = true;
                } else if (id == "XBIT") {
                    std::copy(decoded.begin(), decoded.end(), city.xbit.begin());
                    seenXbit = true;
                }
            }
        }

        // These files chain chunks directly; no IFF pad byte follows an odd
        // stored size (verified against both demo cities). Still accept a
        // strict-IFF zero pad byte when a known chunk header follows it.
        offset = payloadOffset + storedSize;
        if ((storedSize & 1U) != 0 && offset < bytes.size() &&
            bytes[offset] == 0 &&
            !LooksLikeKnownChunk(bytes, offset) &&
            LooksLikeKnownChunk(bytes, offset + 1)) {
            ++offset;
        }
    }

    city.chunkCount = chunkCount;

    // A validated city needs the arrays consumed by the renderer/simulation.
    if (!seenMisc)
        return Failure("MISC", bytes.size(), "required chunk 'MISC' is missing");
    if (!seenAltm)
        return Failure("ALTM", bytes.size(), "required chunk 'ALTM' is missing");
    if (!seenXter)
        return Failure("XTER", bytes.size(), "required chunk 'XTER' is missing");
    if (!seenXbld)
        return Failure("XBLD", bytes.size(), "required chunk 'XBLD' is missing");
    if (!seenXzon)
        return Failure("XZON", bytes.size(), "required chunk 'XZON' is missing");
    if (!seenXbit)
        return Failure("XBIT", bytes.size(), "required chunk 'XBIT' is missing");

    CityFileResult result;
    result.ok = true;
    result.city = std::move(city);
    return result;
}

} // namespace

std::string CityFileError::Format() const
{
    std::ostringstream text;
    if (!chunkId.empty())
        text << "chunk '" << chunkId << "' ";
    text << "at 0x" << std::hex << offset << std::dec << ": " << message;
    return text.str();
}

CityFileResult CityFile::Load(const std::filesystem::path& path)
{
    try {
        std::ifstream file(path, std::ios::binary | std::ios::ate);
        if (!file) {
            return Failure({}, 0,
                           "could not open '" + path.string() + "'");
        }

        const std::streamoff end = file.tellg();
        if (end < 0) {
            return Failure({}, 0,
                           "could not determine the size of '" + path.string() +
                               "'");
        }
        const auto unsignedSize = static_cast<std::uint64_t>(end);
        if (unsignedSize > std::numeric_limits<std::size_t>::max()) {
            return Failure({}, 0, "file is too large to load");
        }

        std::vector<std::uint8_t> bytes(static_cast<std::size_t>(unsignedSize));
        file.seekg(0, std::ios::beg);
        if (!bytes.empty() &&
            !file.read(reinterpret_cast<char*>(bytes.data()),
                       static_cast<std::streamsize>(bytes.size()))) {
            return Failure({}, 0, "could not read '" + path.string() + "'");
        }

        return Parse(bytes);
    } catch (const std::exception& error) {
        return Failure({}, 0,
                       std::string("unexpected error while loading: ") +
                           error.what());
    } catch (...) {
        return Failure({}, 0,
                       "unexpected non-standard error while loading");
    }
}

} // namespace sc2k::data
