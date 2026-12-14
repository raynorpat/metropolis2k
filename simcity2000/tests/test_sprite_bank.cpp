// Palette and SpriteBank loader tests. Synthetic BMP/sprite-bank fixtures cover
// the error paths; golden checks run against the caller-supplied Win95 demo
// files and skip cleanly when those copyrighted assets are absent.

#include "data/Palette.h"
#include "data/SpriteBank.h"

#include <array>
#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#ifdef _WIN32
#include <process.h>
#else
#include <unistd.h>
#endif

namespace {

using Bytes = std::vector<std::uint8_t>;
namespace fs = std::filesystem;
using sc2k::data::Palette;
using sc2k::data::PaletteResult;
using sc2k::data::Sprite;
using sc2k::data::SpriteBank;
using sc2k::data::SpriteBankResult;

long CurrentProcessId()
{
#ifdef _WIN32
    return static_cast<long>(_getpid());
#else
    return static_cast<long>(getpid());
#endif
}

#define CHECK(condition)                                                        \
    do {                                                                        \
        if (!(condition)) {                                                     \
            std::fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__,        \
                         #condition);                                           \
            return false;                                                       \
        }                                                                       \
    } while (0)

class TempFile
{
public:
    TempFile(const Bytes& bytes, const char* extension)
    {
        static unsigned counter = 0;
        path_ = fs::temp_directory_path() /
                ("sc2k_asset_test_" + std::to_string(CurrentProcessId()) + "_" +
                 std::to_string(++counter) + extension);
        std::ofstream out(path_, std::ios::binary | std::ios::trunc);
        if (out) {
            out.write(reinterpret_cast<const char*>(bytes.data()),
                      static_cast<std::streamsize>(bytes.size()));
        }
        valid_ = static_cast<bool>(out);
    }

    ~TempFile()
    {
        std::error_code ec;
        fs::remove(path_, ec);
    }

    TempFile(const TempFile&) = delete;
    TempFile& operator=(const TempFile&) = delete;

    bool valid() const { return valid_; }
    const fs::path& path() const { return path_; }

private:
    fs::path path_;
    bool valid_ = false;
};

void AppendLe16(Bytes& out, std::uint16_t value)
{
    out.push_back(static_cast<std::uint8_t>(value & 0xFF));
    out.push_back(static_cast<std::uint8_t>((value >> 8) & 0xFF));
}

void AppendLe32(Bytes& out, std::uint32_t value)
{
    out.push_back(static_cast<std::uint8_t>(value & 0xFF));
    out.push_back(static_cast<std::uint8_t>((value >> 8) & 0xFF));
    out.push_back(static_cast<std::uint8_t>((value >> 16) & 0xFF));
    out.push_back(static_cast<std::uint8_t>((value >> 24) & 0xFF));
}

void AppendBe16(Bytes& out, std::uint16_t value)
{
    out.push_back(static_cast<std::uint8_t>((value >> 8) & 0xFF));
    out.push_back(static_cast<std::uint8_t>(value & 0xFF));
}

void AppendBe32(Bytes& out, std::uint32_t value)
{
    out.push_back(static_cast<std::uint8_t>((value >> 24) & 0xFF));
    out.push_back(static_cast<std::uint8_t>((value >> 16) & 0xFF));
    out.push_back(static_cast<std::uint8_t>((value >> 8) & 0xFF));
    out.push_back(static_cast<std::uint8_t>(value & 0xFF));
}

// ---------------------------------------------------------------------------
// Synthetic BMP fixtures
// ---------------------------------------------------------------------------

constexpr std::uint32_t kBitmapInfoSize = 40;
constexpr std::uint32_t kPaletteEntries = 256;
constexpr std::uint32_t kPixelOffset =
    14 + kBitmapInfoSize + kPaletteEntries * 4;

Bytes MakeBmp(std::uint16_t bitCount, std::uint32_t clrUsed, int width,
              int height, bool includePixels = true)
{
    Bytes pixels;
    if (includePixels && width > 0 && height > 0) {
        const std::uint32_t stride =
            ((static_cast<std::uint32_t>(width) * bitCount + 31) / 32) * 4;
        pixels.assign(static_cast<std::size_t>(stride) * height, 0x5A);
    }

    Bytes file;
    file.push_back('B');
    file.push_back('M');
    AppendLe32(file, kPixelOffset + static_cast<std::uint32_t>(pixels.size()));
    AppendLe16(file, 0);
    AppendLe16(file, 0);
    AppendLe32(file, kPixelOffset);

    AppendLe32(file, kBitmapInfoSize);
    AppendLe32(file, static_cast<std::uint32_t>(width));
    AppendLe32(file, static_cast<std::uint32_t>(height));
    AppendLe16(file, 1);      // planes
    AppendLe16(file, bitCount);
    AppendLe32(file, 0);      // BI_RGB
    AppendLe32(file, static_cast<std::uint32_t>(pixels.size()));
    AppendLe32(file, 0);
    AppendLe32(file, 0);
    AppendLe32(file, clrUsed);
    AppendLe32(file, kPaletteEntries);

    for (std::uint32_t i = 0; i < kPaletteEntries; ++i) {
        file.push_back(static_cast<std::uint8_t>(i));       // blue
        file.push_back(static_cast<std::uint8_t>(255 - i)); // green
        file.push_back(static_cast<std::uint8_t>(i / 2));   // red
        file.push_back(0);
    }

    file.insert(file.end(), pixels.begin(), pixels.end());
    return file;
}

void ClearDeclaredSize(Bytes& bytes)
{
    bytes[2] = 0;
    bytes[3] = 0;
    bytes[4] = 0;
    bytes[5] = 0;
}

bool TestPaletteLoadsEightBitBmp()
{
    TempFile file(MakeBmp(8, 256, 3, 2), ".bmp");
    CHECK(file.valid());

    const PaletteResult result = Palette::Load(file.path());
    if (!result.ok)
        std::fprintf(stderr, "palette load failed: %s\n",
                     result.error.Format().c_str());
    CHECK(result.ok);
    CHECK(result.colors[0].r == 0);
    CHECK(result.colors[0].g == 255);
    CHECK(result.colors[0].b == 0);
    CHECK(result.colors[1].r == 0);
    CHECK(result.colors[1].g == 254);
    CHECK(result.colors[1].b == 1);
    CHECK(result.colors[200].r == 100);
    CHECK(result.colors[200].g == 55);
    CHECK(result.colors[200].b == 200);
    CHECK(result.colors[255].r == 127);
    CHECK(result.colors[255].g == 0);
    CHECK(result.colors[255].b == 255);

    // The DIB-facing conversion must keep the colour values while switching
    // to RGBQUAD's b, g, r, reserved byte order.
    CHECK(sizeof(sc2k::data::BgrQuad) == 4);
    const std::array<sc2k::data::BgrQuad, 256> quads = result.ToRgbQuad();
    CHECK(quads[0].b == 0 && quads[0].g == 255 && quads[0].r == 0);
    CHECK(quads[1].b == 1 && quads[1].g == 254 && quads[1].r == 0);
    CHECK(quads[200].b == 200 && quads[200].g == 55 && quads[200].r == 100);
    CHECK(quads[255].b == 255 && quads[255].g == 0 && quads[255].r == 127);
    return true;
}

bool TestPaletteRejectsMissingFile()
{
    const fs::path missing =
        fs::temp_directory_path() / "sc2k_asset_test_missing_palette.bmp";
    std::error_code ec;
    fs::remove(missing, ec);

    const PaletteResult result = Palette::Load(missing);
    CHECK(!result.ok);
    CHECK(result.error.message.find("open") != std::string::npos);
    return true;
}

bool TestPaletteRejectsNonBitmap()
{
    Bytes bytes = MakeBmp(8, 256, 1, 1);
    bytes[0] = 'X';
    TempFile file(bytes, ".bmp");
    CHECK(file.valid());

    const PaletteResult result = Palette::Load(file.path());
    CHECK(!result.ok);
    CHECK(result.error.message.find("BM") != std::string::npos);
    return true;
}

bool TestPaletteRejectsTwentyFourBit()
{
    TempFile file(MakeBmp(24, 0, 2, 2), ".bmp");
    CHECK(file.valid());

    const PaletteResult result = Palette::Load(file.path());
    CHECK(!result.ok);
    CHECK(result.error.message.find("8-bit") != std::string::npos);
    return true;
}

bool TestPaletteRejectsPartialPalette()
{
    TempFile file(MakeBmp(8, 128, 1, 1), ".bmp");
    CHECK(file.valid());

    const PaletteResult result = Palette::Load(file.path());
    CHECK(!result.ok);
    CHECK(result.error.message.find("256") != std::string::npos);
    return true;
}

bool TestPaletteRejectsTruncatedPalette()
{
    Bytes bytes = MakeBmp(8, 256, 1, 1);
    ClearDeclaredSize(bytes); // exercise the palette-area guard, not bfSize
    bytes.resize(1000);
    TempFile file(bytes, ".bmp");
    CHECK(file.valid());

    const PaletteResult result = Palette::Load(file.path());
    CHECK(!result.ok);
    CHECK(result.error.offset == 14 + kBitmapInfoSize);
    CHECK(result.error.message.find("palette") != std::string::npos);
    return true;
}

bool TestPaletteRejectsTruncatedPixels()
{
    Bytes bytes = MakeBmp(8, 256, 5, 5);
    ClearDeclaredSize(bytes); // exercise the pixel-area guard, not bfSize
    bytes.pop_back();
    TempFile file(bytes, ".bmp");
    CHECK(file.valid());

    const PaletteResult result = Palette::Load(file.path());
    CHECK(!result.ok);
    CHECK(result.error.offset == kPixelOffset);
    CHECK(result.error.message.find("pixel data") != std::string::npos);
    return true;
}

// ---------------------------------------------------------------------------
// Synthetic sprite-bank fixtures
// ---------------------------------------------------------------------------

struct BankRecord
{
    std::uint16_t id = 0;
    std::uint16_t width = 0;
    std::uint16_t height = 0;
    Bytes compressed;
};

Bytes MakeBank(const std::vector<BankRecord>& records, bool alignData = false)
{
    const std::size_t indexSize = 2 + records.size() * 10;
    std::size_t dataOffset = indexSize;
    if (alignData)
        dataOffset += 2; // SPECIAL.DAT starts its data two bytes after the index

    Bytes file;
    AppendBe16(file, static_cast<std::uint16_t>(records.size()));
    std::size_t offset = dataOffset;
    for (const BankRecord& record : records) {
        AppendBe16(file, record.id);
        AppendBe32(file, static_cast<std::uint32_t>(offset));
        AppendBe16(file, record.height);
        AppendBe16(file, record.width);
        offset += record.compressed.size();
    }
    while (file.size() < dataOffset)
        file.push_back(0);
    for (const BankRecord& record : records)
        file.insert(file.end(), record.compressed.begin(),
                    record.compressed.end());
    return file;
}

Bytes SpriteWithTwoRows()
{
    // Initial command 1 selects row 0. Row 0 skips one pixel then writes 0x11,
    // 0x22; row 1 writes 0x33, 0x44, 0x55 (odd literal padded to a word).
    return Bytes{
        0x00, 0x01,             // next row (from the virtual row above)
        0x01, 0x03,             // skip 1
        0x02, 0x04, 0x11, 0x22, // literal 2
        0x00, 0x01,             // next row
        0x03, 0x04, 0x33, 0x44, 0x55, 0x00, // literal 3 + pad
        0x00, 0x02,             // end
    };
}

Bytes SpriteOnePixel(std::uint8_t value)
{
    return Bytes{
        0x00, 0x01,
        0x01, 0x04, value, 0x00,
        0x00, 0x02,
    };
}

bool TestSpriteBankDecodesByIndexAndId()
{
    std::vector<BankRecord> records;
    records.push_back({42, 3, 2, SpriteWithTwoRows()});
    records.push_back({7, 1, 1, SpriteOnePixel(0xAA)});

    TempFile file(MakeBank(records), ".dat");
    CHECK(file.valid());

    const SpriteBankResult result = SpriteBank::Load(file.path());
    if (!result.ok)
        std::fprintf(stderr, "sprite bank load failed: %s\n",
                     result.error.Format().c_str());
    CHECK(result.ok);
    CHECK(result.sprites.size() == 2);

    const Sprite& first = result.sprites[0];
    CHECK(first.id == 42);
    CHECK(first.width == 3);
    CHECK(first.height == 2);
    CHECK(first.pixels.size() == 6);
    CHECK(first.mask.size() == 6);
    CHECK(first.mask[0] == 0);
    CHECK(first.mask[1] == 1);
    CHECK(first.mask[2] == 1);
    CHECK(first.mask[3] == 1);
    CHECK(first.mask[4] == 1);
    CHECK(first.mask[5] == 1);
    CHECK(first.Pixel(1, 0) == 0x11);
    CHECK(first.Pixel(2, 0) == 0x22);
    CHECK(first.Pixel(0, 1) == 0x33);
    CHECK(first.Pixel(1, 1) == 0x44);
    CHECK(first.Pixel(2, 1) == 0x55);

    const Sprite* seven = result.Find(7);
    CHECK(seven != nullptr);
    CHECK(seven->width == 1);
    CHECK(seven->height == 1);
    CHECK(seven->Pixel(0, 0) == 0xAA);
    CHECK(result.Find(99) == nullptr);
    return true;
}

bool TestSpriteBufferOwnsDecodedData()
{
    Bytes bytes = MakeBank({{42, 3, 2, SpriteWithTwoRows()}});
    const auto result = SpriteBank::LoadBytes(bytes);
    CHECK(result.ok && result.sprites.size() == 1);
    bytes.assign(1, 0xff);
    const auto* sprite = result.Find(42);
    CHECK(sprite && sprite->width == 3 && sprite->height == 2);
    CHECK(sprite->mask[0] == 0 && sprite->Pixel(2, 1) == 0x55);
    const auto invalid = SpriteBank::LoadBytes(Bytes{0});
    CHECK(!invalid.ok && invalid.sprites.empty() && invalid.error.offset == 0);
    CHECK(invalid.error.message.find("index") != std::string::npos);
    return true;
}

bool TestSpriteBankDuplicateIdResolvesLast()
{
    std::vector<BankRecord> records;
    records.push_back({5, 1, 1, SpriteOnePixel(0x11)});
    records.push_back({5, 1, 1, SpriteOnePixel(0x22)});

    TempFile file(MakeBank(records), ".dat");
    CHECK(file.valid());

    const SpriteBankResult result = SpriteBank::Load(file.path());
    CHECK(result.ok);
    CHECK(result.sprites.size() == 2);
    const Sprite* sprite = result.Find(5);
    CHECK(sprite != nullptr);
    CHECK(sprite->Pixel(0, 0) == 0x22);
    return true;
}

bool TestSpriteBankAcceptsAlignedDataStart()
{
    // SPECIAL.DAT starts its data two bytes after the index; the loader must
    // honour the stored offset rather than assuming data begins at the index.
    std::vector<BankRecord> records;
    records.push_back({1, 1, 1, SpriteOnePixel(0x5A)});
    records.push_back({2, 1, 1, SpriteOnePixel(0x6B)});
    records.push_back({3, 1, 1, SpriteOnePixel(0x7C)});

    TempFile file(MakeBank(records, true), ".dat");
    CHECK(file.valid());

    const SpriteBankResult result = SpriteBank::Load(file.path());
    if (!result.ok)
        std::fprintf(stderr, "aligned bank load failed: %s\n",
                     result.error.Format().c_str());
    CHECK(result.ok);
    CHECK(result.sprites.size() == 3);
    CHECK(result.sprites[0].Pixel(0, 0) == 0x5A);
    return true;
}

bool TestSpriteBankRejectsMissingFile()
{
    const fs::path missing =
        fs::temp_directory_path() / "sc2k_asset_test_missing_bank.dat";
    std::error_code ec;
    fs::remove(missing, ec);

    const SpriteBankResult result = SpriteBank::Load(missing);
    CHECK(!result.ok);
    CHECK(result.sprites.empty());
    CHECK(result.error.message.find("open") != std::string::npos);
    return true;
}

bool TestSpriteBankRejectsShortHeader()
{
    TempFile file(Bytes{0x00}, ".dat");
    CHECK(file.valid());

    const SpriteBankResult result = SpriteBank::Load(file.path());
    CHECK(!result.ok);
    CHECK(result.sprites.empty());
    CHECK(result.error.message.find("index") != std::string::npos);
    return true;
}

bool TestSpriteBankRejectsTruncatedIndex()
{
    Bytes bytes = MakeBank({{1, 1, 1, SpriteOnePixel(0x11)}});
    bytes[0] = 0x00;
    bytes[1] = 0x02; // claim two records while only one is present
    TempFile file(bytes, ".dat");
    CHECK(file.valid());

    const SpriteBankResult result = SpriteBank::Load(file.path());
    CHECK(!result.ok);
    CHECK(result.sprites.empty());
    CHECK(result.error.message.find("index") != std::string::npos);
    return true;
}

bool TestSpriteBankRejectsOffsetInsideIndex()
{
    std::vector<BankRecord> records;
    records.push_back({1, 1, 1, SpriteOnePixel(0x11)});
    Bytes bytes = MakeBank(records);
    bytes[4] = 0; // record 0 offset = 0
    bytes[5] = 0;
    bytes[6] = 0;
    bytes[7] = 2;
    TempFile file(bytes, ".dat");
    CHECK(file.valid());

    const SpriteBankResult result = SpriteBank::Load(file.path());
    CHECK(!result.ok);
    CHECK(result.sprites.empty());
    CHECK(result.error.message.find("offset") != std::string::npos);
    return true;
}

bool TestSpriteBankRejectsOffsetPastEnd()
{
    std::vector<BankRecord> records;
    records.push_back({1, 1, 1, SpriteOnePixel(0x11)});
    Bytes bytes = MakeBank(records);
    const std::uint32_t badOffset = static_cast<std::uint32_t>(bytes.size() + 4);
    bytes[4] = static_cast<std::uint8_t>((badOffset >> 24) & 0xFF);
    bytes[5] = static_cast<std::uint8_t>((badOffset >> 16) & 0xFF);
    bytes[6] = static_cast<std::uint8_t>((badOffset >> 8) & 0xFF);
    bytes[7] = static_cast<std::uint8_t>(badOffset & 0xFF);
    TempFile file(bytes, ".dat");
    CHECK(file.valid());

    const SpriteBankResult result = SpriteBank::Load(file.path());
    CHECK(!result.ok);
    CHECK(result.sprites.empty());
    CHECK(result.error.message.find("offset") != std::string::npos);
    return true;
}

bool TestSpriteBankRejectsNonIncreasingOffsets()
{
    std::vector<BankRecord> records;
    records.push_back({1, 1, 1, SpriteOnePixel(0x11)});
    records.push_back({2, 1, 1, SpriteOnePixel(0x22)});
    Bytes bytes = MakeBank(records);
    // Copy the second record's offset into the first record.
    for (int i = 0; i < 4; ++i)
        bytes[4 + i] = bytes[14 + i];
    TempFile file(bytes, ".dat");
    CHECK(file.valid());

    const SpriteBankResult result = SpriteBank::Load(file.path());
    CHECK(!result.ok);
    CHECK(result.sprites.empty());
    CHECK(result.error.message.find("offset") != std::string::npos);
    return true;
}

bool TestSpriteBankRejectsZeroDimensions()
{
    std::vector<BankRecord> records;
    records.push_back({1, 0, 1, SpriteOnePixel(0x11)});
    TempFile file(MakeBank(records), ".dat");
    CHECK(file.valid());

    const SpriteBankResult result = SpriteBank::Load(file.path());
    CHECK(!result.ok);
    CHECK(result.sprites.empty());
    CHECK(result.error.message.find("dimension") != std::string::npos);
    return true;
}

bool TestSpriteBankRejectsTruncatedSprite()
{
    Bytes compressed = SpriteWithTwoRows();
    compressed.pop_back(); // drop the end marker
    compressed.pop_back();
    std::vector<BankRecord> records;
    records.push_back({1, 3, 2, compressed});
    TempFile file(MakeBank(records), ".dat");
    CHECK(file.valid());

    const SpriteBankResult result = SpriteBank::Load(file.path());
    CHECK(!result.ok);
    CHECK(result.sprites.empty());
    CHECK(result.error.message.find("end") != std::string::npos);
    return true;
}

bool TestSpriteBankRejectsTruncatedLiteral()
{
    std::vector<BankRecord> records;
    records.push_back({1, 4, 1,
                       Bytes{0x00, 0x01, 0x04, 0x04, 0x11, 0x22}});
    TempFile file(MakeBank(records), ".dat");
    CHECK(file.valid());

    const SpriteBankResult result = SpriteBank::Load(file.path());
    CHECK(!result.ok);
    CHECK(result.sprites.empty());
    CHECK(result.error.message.find("literal") != std::string::npos);
    return true;
}

bool TestSpriteBankRejectsUnknownCommand()
{
    std::vector<BankRecord> records;
    records.push_back({1, 1, 1, Bytes{0x00, 0x09, 0x00, 0x02}});
    TempFile file(MakeBank(records), ".dat");
    CHECK(file.valid());

    const SpriteBankResult result = SpriteBank::Load(file.path());
    CHECK(!result.ok);
    CHECK(result.sprites.empty());
    CHECK(result.error.message.find("command") != std::string::npos);
    return true;
}

bool RejectsSprite(const Bytes& compressed, std::uint16_t width,
                   std::uint16_t height, const char* expectedMessage)
{
    std::vector<BankRecord> records;
    records.push_back({1, width, height, compressed});
    TempFile file(MakeBank(records), ".dat");
    CHECK(file.valid());

    const SpriteBankResult result = SpriteBank::Load(file.path());
    CHECK(!result.ok);
    CHECK(result.sprites.empty());
    CHECK(result.error.message.find(expectedMessage) != std::string::npos);
    return true;
}

bool TestSpriteBankRejectsRowOverrun()
{
    return RejectsSprite(Bytes{0x00, 0x01, 0x00, 0x01, 0x00, 0x02}, 1, 1,
                         "height");
}

bool TestSpriteBankRejectsSkipOverrun()
{
    return RejectsSprite(Bytes{0x00, 0x01, 0x02, 0x03, 0x00, 0x02}, 1, 1,
                         "width");
}

bool TestSpriteBankRejectsLiteralWidthOverrun()
{
    return RejectsSprite(
        Bytes{0x00, 0x01, 0x02, 0x04, 0x11, 0x22, 0x00, 0x02}, 1, 1, "width");
}

bool TestSpriteBankRejectsTruncatedPadding()
{
    return RejectsSprite(Bytes{0x00, 0x01, 0x01, 0x04, 0x11}, 1, 1,
                         "padding");
}

bool TestSpriteBankRejectsTrailingBytes()
{
    return RejectsSprite(
        Bytes{0x00, 0x01, 0x01, 0x04, 0x11, 0x00, 0x00, 0x02, 0x7F}, 1, 1,
        "unexpected data");
}

std::uint32_t Fnv1a(const Sprite& sprite)
{
    std::uint32_t hash = 2166136261u;
    for (std::uint8_t value : sprite.pixels) {
        hash ^= value;
        hash *= 16777619u;
    }
    for (std::uint8_t value : sprite.mask) {
        hash ^= value;
        hash *= 16777619u;
    }
    return hash;
}

fs::path DemoPath(const char* name)
{
#ifdef SC2K_DEMO_DIR
    return fs::path(SC2K_DEMO_DIR) / name;
#else
    (void)name;
    return {};
#endif
}

bool GoldenBank(const char* name, std::size_t expectedCount,
                std::uint16_t firstId, int firstWidth, int firstHeight,
                std::uint32_t firstHash, std::size_t midIndex,
                std::uint16_t midId, int midWidth, int midHeight,
                std::uint32_t midHash, std::uint16_t lastId, int lastWidth,
                int lastHeight, std::uint32_t lastHash)
{
    const fs::path path = DemoPath(name);
    std::error_code ec;
    if (path.empty() || !fs::exists(path, ec)) {
        std::printf("SKIP: %s not found%s%s\n", name,
                    path.empty() ? "" : " at ",
                    path.empty() ? "" : path.string().c_str());
        return true;
    }

    const SpriteBankResult result = SpriteBank::Load(path);
    if (!result.ok) {
        std::fprintf(stderr, "%s load failed: %s\n", name,
                     result.error.Format().c_str());
        return false;
    }

    CHECK(result.sprites.size() == expectedCount);
    const Sprite& first = result.sprites.front();
    CHECK(first.id == firstId);
    CHECK(first.width == firstWidth);
    CHECK(first.height == firstHeight);
    CHECK(first.pixels.size() ==
          static_cast<std::size_t>(firstWidth) * firstHeight);
    CHECK(first.mask.size() == first.pixels.size());
    CHECK(Fnv1a(first) == firstHash);
    CHECK(result.Find(firstId) != nullptr);
    CHECK(result.Find(firstId)->width == firstWidth);

    const Sprite& mid = result.sprites[midIndex];
    CHECK(mid.id == midId);
    CHECK(mid.width == midWidth);
    CHECK(mid.height == midHeight);
    CHECK(mid.pixels.size() ==
          static_cast<std::size_t>(midWidth) * midHeight);
    CHECK(Fnv1a(mid) == midHash);

    const Sprite& last = result.sprites.back();
    CHECK(last.id == lastId);
    CHECK(last.width == lastWidth);
    CHECK(last.height == lastHeight);
    CHECK(last.pixels.size() ==
          static_cast<std::size_t>(lastWidth) * lastHeight);
    CHECK(Fnv1a(last) == lastHash);
    return true;
}

bool TestGoldenLargeBank()
{
    return GoldenBank("LARGE.DAT", 501, 1256, 32, 17, 0x4E388B06u, 250, 1087,
                      32, 31, 0x4AAC5F64u, 1358, 32, 17, 0xD5A37623u);
}

bool TestGoldenSmallMedBank()
{
    return GoldenBank("SMALLMED.DAT", 904, 14, 8, 5, 0x0735A362u, 452, 88, 8,
                      8, 0xCA52FE91u, 999, 32, 63, 0x5656F039u);
}

bool TestGoldenSpecialBank()
{
    return GoldenBank("SPECIAL.DAT", 50, 701, 64, 42, 0x70A8C4C0u, 25, 580, 16,
                      16, 0x07135C3Cu, 700, 16, 24, 0x4CD045C9u);
}

bool TestGoldenDuplicateIds()
{
    const fs::path largePath = DemoPath("LARGE.DAT");
    std::error_code ec;
    if (largePath.empty() || !fs::exists(largePath, ec)) {
        std::printf("SKIP: LARGE.DAT not found for duplicate-ID check\n");
    } else {
        const SpriteBankResult result = SpriteBank::Load(largePath);
        CHECK(result.ok);
        // LARGE.DAT has two records with id 1204; the last one wins.
        const Sprite* sprite = result.Find(1204);
        CHECK(sprite != nullptr);
        CHECK(sprite->height == 78);
        CHECK(sprite->width == 128);
    }

    const fs::path smallPath = DemoPath("SMALLMED.DAT");
    if (smallPath.empty() || !fs::exists(smallPath, ec)) {
        std::printf("SKIP: SMALLMED.DAT not found for duplicate-ID check\n");
        return true;
    }
    const SpriteBankResult small = SpriteBank::Load(smallPath);
    CHECK(small.ok);
    // SMALLMED.DAT repeats ids 334, 335, 834, 835 and 6. The last 334 record is
    // 8x5 and the last 6 record is 8x6.
    const Sprite* id334 = small.Find(334);
    CHECK(id334 != nullptr);
    CHECK(id334->width == 8);
    CHECK(id334->height == 5);
    const Sprite* id6 = small.Find(6);
    CHECK(id6 != nullptr);
    CHECK(id6->width == 8);
    CHECK(id6->height == 6);
    return true;
}

bool TestGoldenPalette()
{
    const fs::path path = DemoPath("PAL_MSTR.BMP");
    std::error_code ec;
    if (path.empty() || !fs::exists(path, ec)) {
        std::printf("SKIP: PAL_MSTR.BMP not found\n");
        return true;
    }

    const PaletteResult result = Palette::Load(path);
    if (!result.ok) {
        std::fprintf(stderr, "PAL_MSTR.BMP load failed: %s\n",
                     result.error.Format().c_str());
        return false;
    }
    CHECK(result.colors[0].r == 0 && result.colors[0].g == 0 &&
          result.colors[0].b == 0);
    CHECK(result.colors[1].r == 128 && result.colors[1].g == 0 &&
          result.colors[1].b == 0);
    CHECK(result.colors[50].r == 211 && result.colors[50].g == 207 &&
          result.colors[50].b == 59);
    CHECK(result.colors[255].r == 255 && result.colors[255].g == 255 &&
          result.colors[255].b == 255);
    return true;
}

} // namespace

int RunPaletteTests()
{
    struct TestCase
    {
        const char* name;
        bool (*run)();
    };
    const TestCase tests[] = {
        {"loads 8-bit BMP", TestPaletteLoadsEightBitBmp},
        {"missing file", TestPaletteRejectsMissingFile},
        {"non-BMP signature", TestPaletteRejectsNonBitmap},
        {"rejects 24-bit BMP", TestPaletteRejectsTwentyFourBit},
        {"rejects partial palette", TestPaletteRejectsPartialPalette},
        {"rejects truncated palette", TestPaletteRejectsTruncatedPalette},
        {"rejects truncated pixels", TestPaletteRejectsTruncatedPixels},
        {"golden PAL_MSTR.BMP", TestGoldenPalette},
    };

    int failures = 0;
    for (const TestCase& test : tests) {
        if (!test.run()) {
            std::fprintf(stderr, "palette: FAILED %s\n", test.name);
            ++failures;
        }
    }
    std::printf("palette: %zu tests, %d failed\n", std::size(tests), failures);
    return failures == 0 ? 0 : 1;
}

int RunSpriteBankTests()
{
    struct TestCase
    {
        const char* name;
        bool (*run)();
    };
    const TestCase tests[] = {
        {"decodes by index and ID", TestSpriteBankDecodesByIndexAndId},
        {"owned buffer decoding", TestSpriteBufferOwnsDecodedData},
        {"duplicate ID resolves last", TestSpriteBankDuplicateIdResolvesLast},
        {"accepts aligned data start", TestSpriteBankAcceptsAlignedDataStart},
        {"missing file", TestSpriteBankRejectsMissingFile},
        {"short header", TestSpriteBankRejectsShortHeader},
        {"truncated index", TestSpriteBankRejectsTruncatedIndex},
        {"offset inside index", TestSpriteBankRejectsOffsetInsideIndex},
        {"offset past end", TestSpriteBankRejectsOffsetPastEnd},
        {"non-increasing offsets", TestSpriteBankRejectsNonIncreasingOffsets},
        {"zero dimensions", TestSpriteBankRejectsZeroDimensions},
        {"truncated sprite", TestSpriteBankRejectsTruncatedSprite},
        {"truncated literal", TestSpriteBankRejectsTruncatedLiteral},
        {"unknown command", TestSpriteBankRejectsUnknownCommand},
        {"row overrun", TestSpriteBankRejectsRowOverrun},
        {"skip overrun", TestSpriteBankRejectsSkipOverrun},
        {"literal width overrun", TestSpriteBankRejectsLiteralWidthOverrun},
        {"truncated literal padding", TestSpriteBankRejectsTruncatedPadding},
        {"trailing bytes after end", TestSpriteBankRejectsTrailingBytes},
        {"golden LARGE.DAT", TestGoldenLargeBank},
        {"golden SMALLMED.DAT", TestGoldenSmallMedBank},
        {"golden SPECIAL.DAT", TestGoldenSpecialBank},
        {"golden duplicate IDs", TestGoldenDuplicateIds},
    };

    int failures = 0;
    for (const TestCase& test : tests) {
        if (!test.run()) {
            std::fprintf(stderr, "spritebank: FAILED %s\n", test.name);
            ++failures;
        }
    }
    std::printf("spritebank: %zu tests, %d failed\n", std::size(tests),
                failures);
    return failures == 0 ? 0 : 1;
}
