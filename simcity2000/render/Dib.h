#pragma once

#include "data/Palette.h"
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <cstddef>
#include <cstdint>

namespace sc2k::render {

// Owns a top-down indexed DIB and its memory DC. Use on one UI/render thread.
// CPU pixel writes must finish before BlitTo; it flushes GDI before returning.
class Dib
{
public:
    Dib() = default;
    ~Dib();
    Dib(const Dib&) = delete;
    Dib& operator=(const Dib&) = delete;

    // Failure preserves the previous bitmap, including its pixels.
    bool Create(int width, int height, const data::PaletteResult& palette);
    bool SetPalette(const data::PaletteResult& palette);
    void Clear(std::uint8_t index);
    bool BlitTo(HDC target, int x = 0, int y = 0) const;
    int Width() const { return width_; }
    int Height() const { return height_; }
    std::size_t Stride() const { return stride_; }
    std::uint8_t* Pixels() { return pixels_; }
    const std::uint8_t* Pixels() const { return pixels_; }

private:
    void Reset();
    HDC dc_ = nullptr;
    HBITMAP bitmap_ = nullptr;
    HGDIOBJ previous_ = nullptr;
    std::uint8_t* pixels_ = nullptr;
    int width_ = 0;
    int height_ = 0;
    std::size_t stride_ = 0;
};

} // namespace sc2k::render
