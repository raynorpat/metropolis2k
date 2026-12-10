#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>

namespace sc2k::data {

// One entry of the 256-colour master palette in PALETTEENTRY order:
// red, green, blue, flags. This is the order returned by the BMP palette
// reader (after swapping the BMP file's BGR byte order) and the order expected
// by CreatePalette.
struct Rgb
{
    std::uint8_t r = 0;
    std::uint8_t g = 0;
    std::uint8_t b = 0;
    std::uint8_t reserved = 0;
};

// One entry in Win32 RGBQUAD order: blue, green, red, reserved. The byte
// layout matches BITMAPINFO's bmiColors[256] exactly, so Task 8's DIB code can
// copy it into a BITMAPINFO without another conversion. Do not confuse this
// with Rgb above: RGBQUAD and PALETTEENTRY order their red and blue bytes
// differently.
struct BgrQuad
{
    std::uint8_t b = 0;
    std::uint8_t g = 0;
    std::uint8_t r = 0;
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

    // Converts to Win32 RGBQUAD byte order (b, g, r, reserved) for a
    // BITMAPINFO / CreateDIBSection palette. Rgb keeps PALETTEENTRY order
    // (r, g, b, reserved) for CreatePalette.
    std::array<BgrQuad, 256> ToRgbQuad() const;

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
