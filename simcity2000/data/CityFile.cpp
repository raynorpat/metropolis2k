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
    {"CNAM", sim::kCnamSize, true},
    {"MISC", sim::kMiscSize, false},
    {"ALTM", sim::kAltmSize, true},
    {"XTER", sim::kTileCount, false},
    {"XBLD", sim::kTileCount, false},
    {"XZON", sim::kTileCount, false},
    {"XUND", sim::kTileCount, false},
    {"XTXT", sim::kTileCount, false},
    {"XLAB", sim::kXlabSize, false},
    {"XMIC", sim::kXmicSize, false},
    {"XTHG", sim::kXthgSize, false},
    {"XBIT", sim::kTileCount, false},
    {"XTRF", sim::kXtrfSize, false},
    {"XPLT", sim::kXpltSize, false},
    {"XVAL", sim::kXvalSize, false},
    {"XCRM", sim::kXcrmSize, false},
    {"XPLC", sim::kXplcSize, false},
    {"XFIR", sim::kXfirSize, false},
    {"XPOP", sim::kXpopSize, false},
    {"XROG", sim::kXrogSize, false},
    {"XGRP", sim::kXgrpSize, false},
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

bool PrintableChunkId(const std::vector<std::uint8_t>& bytes,
                      std::size_t offset)
{
    if (offset > bytes.size() || bytes.size() - offset < 4)
        return false;
    for (std::size_t i = 0; i < 4; ++i) {
        const std::uint8_t byte = bytes[offset + i];
        if (byte < 0x20 || byte > 0x7E)
            return false;
    }
    return true;
}

// A chunk header is plausible for pad detection when its ID is printable ASCII
// and its declared payload fits inside the remaining FORM bytes. The ID does
// not have to be one of the chunks this loader knows how to decode.
bool LooksLikeChunkHeader(const std::vector<std::uint8_t>& bytes,
                          std::size_t offset)
{
    if (offset > bytes.size() ||
        bytes.size() - offset < kChunkHeaderSize ||
        !PrintableChunkId(bytes, offset)) {
        return false;
    }
    return ReadBe32(bytes, offset + 4) <=
           bytes.size() - offset - kChunkHeaderSize;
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
    ScenarioData scenario;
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
        // SCEN and scenario TEXT are raw, even when the map planes use RLE.
        if (id=="SCEN") {
            if (scenario.present || (storedSize!=52 && storedSize!=56) ||
                ReadBe32(bytes,payloadOffset)!=0x80000000u)
                return Failure(id,offset,"invalid or duplicate scenario conditions");
            std::copy_n(payload,52,scenario.conditions.begin());
            scenario.present=true;
            ++scenario.metadataChunks;
        }
        if (id=="TMPL") ++scenario.metadataChunks;
        if (id=="PICT") {
            ++scenario.metadataChunks;
            // Optional scenario artwork has an eight-byte header and one
            // trailing byte per scanline. An invalid preview must not block play.
            if (storedSize>=8 && ReadBe32(bytes,payloadOffset)==0x80000000u) {
                const unsigned w=payload[4]*256u+payload[5], h=payload[6]*256u+payload[7];
                if (w && h && w<=256 && h<=256 && storedSize==8+(w+1)*h) {
                    scenario.width=w;
                    scenario.height=h;
                    scenario.picture.resize(w*h);
                    for (unsigned y=0;y<h;++y)
                        std::copy_n(payload+8+y*(w+1),w,scenario.picture.data()+y*w);
                }
            }
        }
        if (id=="TEXT" && storedSize>=4) {
            const auto type=ReadBe32(bytes,payloadOffset);
            if (type==0x80000000u || type==0x81000000u) {
                ++scenario.metadataChunks;
                auto& dest=type==0x80000000u?scenario.summary:scenario.description;
                auto end=std::find(payload+4,payload+storedSize,0);
                dest.assign(reinterpret_cast<const char*>(payload+4),end-(payload+4));
                std::replace(dest.begin(),dest.end(),'\r','\n');
            }
        }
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
                    auto& nameBytes = city.cnam.emplace();
                    std::copy(payload, payload + sim::kCnamSize, nameBytes.begin());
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
                } else if (id == "XUND") {
                    std::copy(decoded.begin(), decoded.end(), city.xund.emplace().begin());
                } else if (id == "XTXT") {
                    std::copy(decoded.begin(), decoded.end(), city.xtxt.emplace().begin());
                } else if (id == "XLAB") {
                    std::copy(decoded.begin(), decoded.end(), city.xlab.emplace().begin());
                } else if (id == "XMIC") {
                    std::copy(decoded.begin(), decoded.end(), city.xmic.emplace().begin());
                } else if (id == "XTHG") {
                    std::copy(decoded.begin(), decoded.end(), city.xthg.emplace().begin());
                } else if (id == "XTRF") {
                    std::copy(decoded.begin(), decoded.end(), city.xtrf.emplace().begin());
                } else if (id == "XPLT") {
                    std::copy(decoded.begin(), decoded.end(), city.xplt.emplace().begin());
                } else if (id == "XVAL") {
                    std::copy(decoded.begin(), decoded.end(), city.xval.emplace().begin());
                } else if (id == "XCRM") {
                    std::copy(decoded.begin(), decoded.end(), city.xcrm.emplace().begin());
                } else if (id == "XPLC") {
                    std::copy(decoded.begin(), decoded.end(), city.xplc.emplace().begin());
                } else if (id == "XFIR") {
                    std::copy(decoded.begin(), decoded.end(), city.xfir.emplace().begin());
                } else if (id == "XPOP") {
                    std::copy(decoded.begin(), decoded.end(), city.xpop.emplace().begin());
                } else if (id == "XROG") {
                    std::copy(decoded.begin(), decoded.end(), city.xrog.emplace().begin());
                } else if (id == "XGRP") {
                    std::copy(decoded.begin(), decoded.end(), city.xgrp.emplace().begin());
                }
            }
        }

        // IFF convention pads odd-sized chunks to even, but both shipping demo
        // files chain the next chunk immediately (for example the Mac file's
        // MISC ends at 0xb8b, where ALTM begins). Detect padding instead of
        // assuming it: a lone zero at FORM end is a trailing pad; otherwise a
        // zero byte is consumed only when a complete plausible chunk header
        // follows it (printable ASCII ID and an in-bounds stored size).
        offset = payloadOffset + storedSize;
        if ((storedSize & 1U) != 0 && offset < bytes.size() &&
            bytes[offset] == 0) {
            const std::size_t remaining = bytes.size() - offset;
            if (remaining == 1) {
                ++offset; // trailing pad at FORM end
            } else if (remaining < 1 + kChunkHeaderSize) {
                return Failure(id, offset,
                               "malformed zero pad byte at " + Hex(offset) +
                                   ": only " + std::to_string(remaining - 1) +
                                   " bytes follow the pad");
            } else if (LooksLikeChunkHeader(bytes, offset + 1)) {
                ++offset;
            } else {
                return Failure(id, offset,
                               "malformed zero pad byte at " + Hex(offset) +
                                   ": no valid chunk header follows the pad");
            }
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
    result.scenario=std::move(scenario);
    return result;
}

using Bytes = std::vector<std::uint8_t>;

void SetLength(Bytes& bytes, std::size_t field)
{
    // All chunk sizes are bounded by the fixed-size CityModel arrays.
    const auto size = bytes.size() - field - 4;
    for (unsigned i = 0; i < 4; ++i)
        bytes[field+i] = static_cast<std::uint8_t>(size >> (24 - i*8));
}

void EncodeRle(Bytes& out, const std::uint8_t* data, std::size_t size)
{
    for (std::size_t i = 0; i < size;) {
        const auto start = i++;
        if (i < size && data[i] == data[start]) {
            while (i < size && i-start < 128 && data[i] == data[start]) ++i;
            out.push_back(static_cast<std::uint8_t>(127 + i-start));
            out.push_back(data[start]);
        } else {
            while (i < size && i-start < 127 && (i+1 == size || data[i] != data[i+1])) ++i;
            out.push_back(static_cast<std::uint8_t>(i-start));
            out.insert(out.end(), data+start, data+i);
        }
    }
}
} // namespace

std::vector<std::uint8_t> CityFile::EncodeCity(const sim::CityModel& city)
{
    Bytes bytes{'F','O','R','M',0,0,0,0,'S','C','D','H'};
    const auto beginChunk = [&](std::string_view id) {
        bytes.insert(bytes.end(), id.begin(), id.end());
        const auto field = bytes.size();
        bytes.resize(field+4);
        return field;
    };
    const auto compressed = [&](std::string_view id, const auto& plane) {
        const auto field = beginChunk(id);
        EncodeRle(bytes, plane.data(), plane.size());
        SetLength(bytes, field);
    };
    if (city.cnam) {
        const auto field = beginChunk("CNAM");
        bytes.insert(bytes.end(), city.cnam->begin(), city.cnam->end());
        SetLength(bytes, field);
    }
    compressed("MISC", city.misc);
    const auto altitude = beginChunk("ALTM");
    for (const auto value : city.altm) {
        bytes.push_back(static_cast<std::uint8_t>(value >> 8));
        bytes.push_back(static_cast<std::uint8_t>(value));
    }
    SetLength(bytes, altitude);
    compressed("XTER", city.xter);
    compressed("XBLD", city.xbld);
    compressed("XZON", city.xzon);
    if (city.xund) compressed("XUND", *city.xund);
    if (city.xtxt) compressed("XTXT", *city.xtxt);
    if (city.xlab) compressed("XLAB", *city.xlab);
    if (city.xmic) compressed("XMIC", *city.xmic);
    if (city.xthg) compressed("XTHG", *city.xthg);
    compressed("XBIT", city.xbit);
    if (city.xtrf) compressed("XTRF", *city.xtrf);
    if (city.xplt) compressed("XPLT", *city.xplt);
    if (city.xval) compressed("XVAL", *city.xval);
    if (city.xcrm) compressed("XCRM", *city.xcrm);
    if (city.xplc) compressed("XPLC", *city.xplc);
    if (city.xfir) compressed("XFIR", *city.xfir);
    if (city.xpop) compressed("XPOP", *city.xpop);
    if (city.xrog) compressed("XROG", *city.xrog);
    if (city.xgrp) compressed("XGRP", *city.xgrp);
    SetLength(bytes, 4);
    return bytes;
}

std::string CityFileError::Format() const
{
    std::ostringstream text;
    if (!chunkId.empty()) {
        text << "chunk '";
        for (const unsigned char byte : chunkId) {
            // Keep the raw bytes internally, but never emit NUL/control bytes
            // into a string that the MFC message box will treat as a C string.
            text << (byte >= 0x20 && byte <= 0x7E
                         ? static_cast<char>(byte)
                         : '?');
        }
        text << "' ";
    }
    text << "at 0x" << std::hex << offset << std::dec << ": " << message;
    return text.str();
}

CityFileResult CityFile::LoadBytes(const std::vector<std::uint8_t>& bytes)
{
    try {
        return Parse(bytes);
    } catch (const std::exception& error) {
        return Failure({}, 0,
                       std::string("unexpected error while loading: ") + error.what());
    } catch (...) {
        return Failure({}, 0, "unexpected non-standard error while loading");
    }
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
