#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace sc2k::data {

struct SpriteBankError
{
    std::size_t offset = 0;
    std::string message;

    // Human-readable form suitable for AfxMessageBox.
    std::string Format() const;
};

// A decoded sprite: palette indices plus a per-pixel opacity mask. The
// compression scheme encodes transparency by skipping pixels, so a decoded
// zero is a real palette index (commonly black); callers must consult mask[]
// rather than treating index 0 as transparent.
struct Sprite
{
    std::uint16_t id = 0;
    int width = 0;
    int height = 0;
    std::vector<std::uint8_t> pixels; // width * height palette indices
    std::vector<std::uint8_t> mask;   // 1 = pixel present, 0 = transparent

    std::size_t compressedOffset = 0;
    std::size_t compressedSize = 0;

    bool Opaque(int x, int y) const
    {
        return x >= 0 && y >= 0 && x < width && y < height &&
               mask[static_cast<std::size_t>(y) * width + x] != 0;
    }

    std::uint8_t Pixel(int x, int y) const
    {
        return pixels[static_cast<std::size_t>(y) * width + x];
    }
};

struct SpriteBankResult
{
    bool ok = false;
    std::vector<Sprite> sprites; // index order, including duplicate IDs
    SpriteBankError error;

    // Looks a sprite up by ID. The original game stores sprites in a table
    // keyed by ID and later records overwrite earlier ones, so duplicate IDs
    // resolve to the last record in index order.
    const Sprite* Find(std::uint16_t id) const;

    explicit operator bool() const noexcept { return ok; }
};

// Loads a Win95 LARGE.DAT, SMALLMED.DAT or SPECIAL.DAT sprite bank. The index
// is validated in full before any sprite is decoded, so a bad offset or a
// truncated span fails the whole load without returning a partial bank.
class SpriteBank
{
public:
    static SpriteBankResult Load(const std::filesystem::path& path);
    // Decode the same format from an owned caller snapshot, without file IO.
    // The result retains no input references. Failures return an empty bank.
    static SpriteBankResult LoadBytes(const std::vector<std::uint8_t>& bytes);
};

} // namespace sc2k::data
