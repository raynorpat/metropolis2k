#include "data/Palette.h"

#include <cstdint>
#include <exception>
#include <fstream>
#include <limits>
#include <sstream>
#include <utility>
#include <vector>

namespace sc2k::data {

namespace {

constexpr std::size_t kBmpFileHeaderSize = 14;
constexpr std::size_t kBitmapInfoHeaderSize = 40;
constexpr std::size_t kPaletteEntries = 256;

std::uint16_t ReadLe16(const std::vector<std::uint8_t>& bytes, std::size_t offset)
{
    return static_cast<std::uint16_t>(
        static_cast<std::uint16_t>(bytes[offset]) |
        (static_cast<std::uint16_t>(bytes[offset + 1]) << 8));
}

std::uint32_t ReadLe32(const std::vector<std::uint8_t>& bytes, std::size_t offset)
{
    return static_cast<std::uint32_t>(bytes[offset]) |
           (static_cast<std::uint32_t>(bytes[offset + 1]) << 8) |
           (static_cast<std::uint32_t>(bytes[offset + 2]) << 16) |
           (static_cast<std::uint32_t>(bytes[offset + 3]) << 24);
}

std::string Hex(std::size_t value)
{
    std::ostringstream text;
    text << "0x" << std::hex << value;
    return text.str();
}

PaletteResult Failure(std::size_t offset, std::string message)
{
    PaletteResult result;
    result.ok = false;
    result.error.offset = offset;
    result.error.message = std::move(message);
    return result;
}

PaletteResult Parse(const std::vector<std::uint8_t>& bytes)
{
    if (bytes.size() < kBmpFileHeaderSize) {
        return Failure(0, "file is too small for a BMP file header");
    }
    if (bytes[0] != 'B' || bytes[1] != 'M') {
        return Failure(0, "not a BMP file: missing BM signature");
    }

    const std::uint32_t declaredSize = ReadLe32(bytes, 2);
    if (declaredSize != 0 && declaredSize > bytes.size()) {
        return Failure(2, "BMP header declares " + Hex(declaredSize) +
                              " bytes but only " + Hex(bytes.size()) +
                              " are present (truncated file)");
    }

    if (bytes.size() < kBmpFileHeaderSize + 4) {
        return Failure(kBmpFileHeaderSize,
                       "truncated DIB header: cannot read the header size");
    }

    const std::uint32_t dibHeaderSize = ReadLe32(bytes, kBmpFileHeaderSize);
    if (dibHeaderSize < kBitmapInfoHeaderSize) {
        return Failure(kBmpFileHeaderSize,
                       "unsupported DIB header size " + Hex(dibHeaderSize) +
                           " (expected BITMAPINFOHEADER or later)");
    }
    if (bytes.size() < kBmpFileHeaderSize + dibHeaderSize) {
        return Failure(kBmpFileHeaderSize, "truncated DIB header: expected " +
                                              Hex(dibHeaderSize) + " bytes");
    }

    const std::int32_t width = static_cast<std::int32_t>(ReadLe32(bytes, 18));
    const std::int32_t height = static_cast<std::int32_t>(ReadLe32(bytes, 22));
    const std::uint16_t planes = ReadLe16(bytes, 26);
    const std::uint16_t bitCount = ReadLe16(bytes, 28);
    const std::uint32_t compression = ReadLe32(bytes, 30);
    std::uint32_t coloursUsed = ReadLe32(bytes, 46);

    if (width <= 0) {
        return Failure(18, "BMP width must be positive");
    }
    if (height == 0) {
        return Failure(22, "BMP height must not be zero");
    }
    if (planes != 1) {
        return Failure(26, "BMP must have exactly one colour plane");
    }
    if (bitCount != 8) {
        return Failure(28,
                       "PAL_MSTR.BMP must be an 8-bit indexed BMP, not " +
                           std::to_string(bitCount) + "-bit");
    }
    if (compression != 0) {
        return Failure(30, "compressed BMPs are not supported");
    }
    if (coloursUsed == 0) {
        coloursUsed = static_cast<std::uint32_t>(kPaletteEntries);
    }
    if (coloursUsed != kPaletteEntries) {
        return Failure(46, "BMP palette has " + std::to_string(coloursUsed) +
                               " entries, expected 256");
    }

    const std::size_t paletteOffset = kBmpFileHeaderSize + dibHeaderSize;
    const std::size_t paletteEnd =
        paletteOffset + kPaletteEntries * 4;
    if (bytes.size() < paletteEnd) {
        return Failure(paletteOffset,
                       "truncated palette: expected " +
                           std::to_string(kPaletteEntries * 4) + " bytes");
    }

    const std::uint32_t pixelOffset = ReadLe32(bytes, 10);
    if (pixelOffset < paletteEnd) {
        return Failure(10, "pixel data offset " + Hex(pixelOffset) +
                               " overlaps the palette");
    }
    if (pixelOffset > bytes.size()) {
        return Failure(10, "pixel data offset " + Hex(pixelOffset) +
                               " is past the end of the file (truncated)");
    }

    const std::uint64_t absoluteHeight =
        height < 0 ? static_cast<std::uint64_t>(-static_cast<std::int64_t>(height))
                   : static_cast<std::uint64_t>(height);
    const std::uint64_t rowStride =
        ((static_cast<std::uint64_t>(width) * bitCount + 31) / 32) * 4;
    const std::uint64_t pixelBytes = rowStride * absoluteHeight;
    if (pixelBytes > std::numeric_limits<std::size_t>::max() ||
        static_cast<std::uint64_t>(pixelOffset) + pixelBytes > bytes.size()) {
        return Failure(pixelOffset,
                       "truncated pixel data: expected " +
                           std::to_string(pixelBytes) + " bytes after " +
                           Hex(pixelOffset));
    }

    PaletteResult result;
    result.ok = true;
    for (std::size_t i = 0; i < kPaletteEntries; ++i) {
        const std::size_t entry = paletteOffset + i * 4;
        result.colors[i].b = bytes[entry + 0];
        result.colors[i].g = bytes[entry + 1];
        result.colors[i].r = bytes[entry + 2];
        result.colors[i].reserved = bytes[entry + 3];
    }
    return result;
}

} // namespace

static_assert(sizeof(BgrQuad) == 4,
              "BgrQuad must match the four-byte Win32 RGBQUAD layout");

std::string PaletteError::Format() const
{
    std::ostringstream text;
    text << "at 0x" << std::hex << offset << std::dec << ": " << message;
    return text.str();
}

std::array<BgrQuad, 256> PaletteResult::ToRgbQuad() const
{
    std::array<BgrQuad, 256> quads{};
    for (std::size_t i = 0; i < colors.size(); ++i) {
        quads[i].b = colors[i].b;
        quads[i].g = colors[i].g;
        quads[i].r = colors[i].r;
        quads[i].reserved = colors[i].reserved;
    }
    return quads;
}

PaletteResult Palette::Load(const std::filesystem::path& path)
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
