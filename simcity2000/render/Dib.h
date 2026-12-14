#pragma once

#include "data/Palette.h"
#ifdef WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <memory>
#endif
#include <cstddef>
#include <cstdint>

namespace sc2k::render {

// Top-down indexed pixels with a GDI memory DC on Windows. Use on one render thread.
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
    void Clear(std::uint8_t index);
    bool SetPalette(const data::PaletteResult& palette);
    // Together with Pixels() and Stride(), this describes the indexed frame
    // for presenters that do not use a Windows device context.
    const std::array<data::Rgb, 256>& Colors() const { return colors_; }
#ifdef WIN32
    bool BlitTo(HDC target, int x = 0, int y = 0) const;
#endif
    int Width() const { return width_; }
    int Height() const { return height_; }
    std::size_t Stride() const { return stride_; }
    std::uint8_t* Pixels() { return pixels_; }
    const std::uint8_t* Pixels() const { return pixels_; }

private:
#ifdef WIN32
    void Reset();
    HDC dc_ = nullptr;
    HBITMAP bitmap_ = nullptr;
    HGDIOBJ previous_ = nullptr;
#else
    std::unique_ptr<std::uint8_t[]> storage_;
#endif
    std::array<data::Rgb, 256> colors_{};
    std::uint8_t* pixels_ = nullptr;
    int width_ = 0;
    int height_ = 0;
    std::size_t stride_ = 0;
};

} // namespace sc2k::render
