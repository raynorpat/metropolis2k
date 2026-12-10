#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>

namespace sc2k::data {

// One entry of the 256-colour master palette. The struct deliberately mirrors
// the channel order of a Win32 RGBQUAD (r, g, b, reserved) while avoiding
// Windows headers in the MFC-free data layer.
struct Rgb
{
    std::uint8_t r = 0;
    std::uint8_t g = 0;
    std::uint8_t b = 0;
    std::uint8_t reserved = 0;
};

struct PaletteError
{
    std::size_t offset = 0;
    std::string message;

    // Human-readable form suitable for AfxMessageBox.
    std::string Format() const;
};

struct PaletteResult
{
    bool ok = false;
    std::array<Rgb, 256> colors{};
    PaletteError error;

    explicit operator bool() const noexcept { return ok; }
};

// Loads the SimCity 2000 master palette from a Windows 3.x/95 8-bit BMP
// (PAL_MSTR.BMP). The loader is strict: it accepts only uncompressed 8-bit
// bitmaps with a complete 256-entry palette and a complete pixel area. It
// never throws; all failures are returned through PaletteResult::error.
class Palette
{
public:
    static PaletteResult Load(const std::filesystem::path& path);
};

} // namespace sc2k::data
