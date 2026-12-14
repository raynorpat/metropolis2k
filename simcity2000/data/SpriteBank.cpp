#include "data/SpriteBank.h"

#include <cstdint>
#include <exception>
#include <fstream>
#include <limits>
#include <sstream>
#include <utility>

namespace sc2k::data {

namespace {

constexpr std::size_t kIndexHeaderSize = 2;
constexpr std::size_t kRecordSize = 10;
constexpr int kMaxSpriteDimension = 4096;

std::uint16_t ReadBe16(const std::vector<std::uint8_t>& bytes, std::size_t offset)
{
    return static_cast<std::uint16_t>(
        (static_cast<std::uint16_t>(bytes[offset]) << 8) |
        static_cast<std::uint16_t>(bytes[offset + 1]));
}

std::uint32_t ReadBe32(const std::vector<std::uint8_t>& bytes, std::size_t offset)
{
    return (static_cast<std::uint32_t>(bytes[offset]) << 24) |
           (static_cast<std::uint32_t>(bytes[offset + 1]) << 16) |
           (static_cast<std::uint32_t>(bytes[offset + 2]) << 8) |
           static_cast<std::uint32_t>(bytes[offset + 3]);
}

std::string Hex(std::size_t value)
{
    std::ostringstream text;
    text << "0x" << std::hex << value;
    return text.str();
}

SpriteBankResult Failure(std::size_t offset, std::string message)
{
    SpriteBankResult result;
    result.ok = false;
    result.error.offset = offset;
    result.error.message = std::move(message);
    return result;
}

struct IndexRecord
{
    std::uint16_t id = 0;
    std::uint32_t offset = 0;
    std::uint16_t height = 0;
    std::uint16_t width = 0;
    std::size_t recordOffset = 0;
};

// Decodes one compressed sprite. The stream is a sequence of (count, command)
// byte pairs:
//   0 - no-op/padding (skipped)
//   1 - advance to the next row
//   2 - end of sprite
//   3 - advance right by count pixels (transparent run)
//   4 - copy count literal palette indices, padded to an even length
// The encoder starts one row above the sprite, so the first command 1 selects
// row 0. Pixels never written by a literal command stay transparent; a literal
// zero is a real palette index.
bool DecodeSprite(const std::uint8_t* data, std::size_t size,
                  std::size_t fileOffset, Sprite& sprite,
                  SpriteBankError& error)
{
    const std::size_t pixelCount =
        static_cast<std::size_t>(sprite.width) * sprite.height;
    sprite.pixels.assign(pixelCount, 0);
    sprite.mask.assign(pixelCount, 0);

    int x = 0;
    int y = -1;
    std::size_t position = 0;
    bool ended = false;

    while (position < size) {
        if (size - position < 2) {
            error.offset = fileOffset + position;
            error.message = "truncated command pair";
            return false;
        }

        const std::uint8_t count = data[position];
        const std::uint8_t command = data[position + 1];
        const std::size_t commandOffset = fileOffset + position;
        position += 2;

        switch (command) {
        case 0:
            break;
        case 1:
            ++y;
            x = 0;
            if (y >= sprite.height) {
                error.offset = commandOffset;
                error.message = "row command runs past the sprite height";
                return false;
            }
            break;
        case 2:
            ended = true;
            break;
        case 3:
            x += count;
            if (x > sprite.width) {
                error.offset = commandOffset;
                error.message = "transparent run runs past the sprite width";
                return false;
            }
            break;
        case 4:
            if (static_cast<std::size_t>(count) > size - position) {
                error.offset = commandOffset;
                error.message = "truncated literal run";
                return false;
            }
            if (y < 0 || y >= sprite.height) {
                error.offset = commandOffset;
                error.message = "literal run is outside the sprite rows";
                return false;
            }
            if (x + count > sprite.width) {
                error.offset = commandOffset;
                error.message = "literal run runs past the sprite width";
                return false;
            }
            for (std::uint8_t i = 0; i < count; ++i) {
                const std::size_t pixel =
                    static_cast<std::size_t>(y) * sprite.width + x + i;
                sprite.pixels[pixel] = data[position + i];
                sprite.mask[pixel] = 1;
            }
            position += count;
            x += count;
            if ((count & 1U) != 0) {
                if (position >= size) {
                    error.offset = commandOffset;
                    error.message = "truncated literal padding";
                    return false;
                }
                ++position;
            }
            break;
        default:
            error.offset = commandOffset;
            error.message = "unknown sprite command " +
                            std::to_string(static_cast<int>(command));
            return false;
        }

        if (ended)
            break;
    }

    if (!ended) {
        error.offset = fileOffset + size;
        error.message = "sprite data ends before the end command";
        return false;
    }

    // The stored span is bounded by the next record's offset. Tolerate zero
    // padding after the end marker, but reject non-padding trailing bytes so a
    // corrupt index cannot silently swallow the next sprite.
    for (; position < size; ++position) {
        if (data[position] != 0) {
            error.offset = fileOffset + position;
            error.message = "unexpected data after the end command";
            return false;
        }
    }

    return true;
}

SpriteBankResult Parse(const std::vector<std::uint8_t>& bytes)
{
    if (bytes.size() < kIndexHeaderSize) {
        return Failure(0, "truncated sprite-bank index: missing sprite count");
    }

    const std::uint16_t count = ReadBe16(bytes, 0);
    const std::size_t indexSize =
        kIndexHeaderSize + static_cast<std::size_t>(count) * kRecordSize;
    if (bytes.size() < indexSize) {
        return Failure(0, "truncated sprite-bank index: " +
                              std::to_string(count) + " records need " +
                              std::to_string(indexSize) + " bytes, file has " +
                              std::to_string(bytes.size()));
    }

    std::vector<IndexRecord> records;
    records.reserve(count);
    for (std::size_t i = 0; i < count; ++i) {
        const std::size_t offset = kIndexHeaderSize + i * kRecordSize;
        IndexRecord record;
        record.recordOffset = offset;
        record.id = ReadBe16(bytes, offset);
        record.offset = ReadBe32(bytes, offset + 2);
        record.height = ReadBe16(bytes, offset + 6);
        record.width = ReadBe16(bytes, offset + 8);

        if (record.width == 0 || record.height == 0) {
            return Failure(offset + 6,
                           "invalid sprite dimensions " +
                               std::to_string(record.width) + "x" +
                               std::to_string(record.height));
        }
        if (record.width > kMaxSpriteDimension ||
            record.height > kMaxSpriteDimension) {
            return Failure(offset + 6,
                           "sprite dimensions " +
                               std::to_string(record.width) + "x" +
                               std::to_string(record.height) +
                               " exceed the supported maximum");
        }
        if (record.offset < indexSize) {
            return Failure(offset + 2,
                           "sprite offset " + Hex(record.offset) +
                               " points inside the " +
                               std::to_string(indexSize) + "-byte index");
        }
        if (record.offset >= bytes.size()) {
            return Failure(offset + 2,
                           "sprite offset " + Hex(record.offset) +
                               " is at or past the end of the " +
                               std::to_string(bytes.size()) + "-byte file");
        }
        if (!records.empty() && record.offset <= records.back().offset) {
            return Failure(offset + 2,
                           "sprite offsets are not strictly increasing (" +
                               Hex(record.offset) + " after " +
                               Hex(records.back().offset) + ")");
        }
        records.push_back(record);
    }

    std::vector<Sprite> sprites;
    sprites.reserve(records.size());
    for (std::size_t i = 0; i < records.size(); ++i) {
        const IndexRecord& record = records[i];
        const std::size_t start = record.offset;
        const std::size_t end =
            i + 1 < records.size() ? records[i + 1].offset : bytes.size();
        if (end <= start) {
            return Failure(record.recordOffset + 2,
                           "sprite span is empty at offset " + Hex(start));
        }

        Sprite sprite;
        sprite.id = record.id;
        sprite.width = record.width;
        sprite.height = record.height;
        sprite.compressedOffset = start;
        sprite.compressedSize = end - start;

        SpriteBankError error;
        if (!DecodeSprite(bytes.data() + start, end - start, start, sprite,
                          error)) {
            return Failure(error.offset, error.message);
        }
        sprites.push_back(std::move(sprite));
    }

    SpriteBankResult result;
    result.ok = true;
    result.sprites = std::move(sprites);
    return result;
}

} // namespace

std::string SpriteBankError::Format() const
{
    std::ostringstream text;
    text << "at 0x" << std::hex << offset << std::dec << ": " << message;
    return text.str();
}

const Sprite* SpriteBankResult::Find(std::uint16_t id) const
{
    for (auto it = sprites.rbegin(); it != sprites.rend(); ++it) {
        if (it->id == id)
            return &*it;
    }
    return nullptr;
}

SpriteBankResult SpriteBank::LoadBytes(const std::vector<std::uint8_t>& bytes)
{
    try {
        return Parse(bytes);
    } catch (const std::exception& error) {
        return Failure(0, std::string("unexpected error while loading: ") + error.what());
    } catch (...) {
        return Failure(0, "unexpected non-standard error while loading");
    }
}

SpriteBankResult SpriteBank::Load(const std::filesystem::path& path)
{
    try {
        std::ifstream file(path, std::ios::binary | std::ios::ate);
        if (!file) {
            return Failure(0, "could not open '" + path.string() + "'");
        }

        const std::streamoff end = file.tellg();
        if (end < 0) {
            return Failure(0, "could not determine the size of '" +
                                  path.string() + "'");
        }
        const auto unsignedSize = static_cast<std::uint64_t>(end);
        if (unsignedSize > std::numeric_limits<std::size_t>::max()) {
            return Failure(0, "file is too large to load");
        }

        std::vector<std::uint8_t> bytes(static_cast<std::size_t>(unsignedSize));
        file.seekg(0, std::ios::beg);
        if (!bytes.empty() &&
            !file.read(reinterpret_cast<char*>(bytes.data()),
                       static_cast<std::streamsize>(bytes.size()))) {
            return Failure(0, "could not read '" + path.string() + "'");
        }

        return Parse(bytes);
    } catch (const std::exception& error) {
        return Failure(0, std::string("unexpected error while loading: ") +
                              error.what());
    } catch (...) {
        return Failure(0, "unexpected non-standard error while loading");
    }
}

} // namespace sc2k::data
