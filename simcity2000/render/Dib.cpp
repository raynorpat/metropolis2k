#include "render/Dib.h"
#include <cstring>
#include <limits>

namespace sc2k::render {
Dib::~Dib() { Reset(); }
void Dib::Reset()
{
    if (dc_ && previous_) SelectObject(dc_, previous_);
    if (bitmap_) DeleteObject(bitmap_);
    if (dc_) DeleteDC(dc_);
    dc_ = nullptr;
    bitmap_ = nullptr;
    previous_ = nullptr;
    pixels_ = nullptr;
    width_ = height_ = 0;
    stride_ = 0;
}

bool Dib::Create(int width, int height, const data::PaletteResult& palette)
{
    if (width <= 0 || height <= 0 || !palette) return false;
    const std::uint64_t stride = (static_cast<std::uint64_t>(width) + 3) & ~3ULL;
    const std::uint64_t size = stride * height;
    if (size > std::numeric_limits<DWORD>::max() ||
        size > std::numeric_limits<std::size_t>::max()) return false;

    struct Info {
        BITMAPINFOHEADER header;
        RGBQUAD colors[256];
    } info{};
    info.header.biSize = sizeof(BITMAPINFOHEADER);
    info.header.biWidth = width;
    info.header.biHeight = -height;
    info.header.biPlanes = 1;
    info.header.biBitCount = 8;
    info.header.biCompression = BI_RGB;
    info.header.biSizeImage = static_cast<DWORD>(size);
    info.header.biClrUsed = 256;
    const auto colors = palette.ToRgbQuad();
    static_assert(sizeof(colors) == sizeof(info.colors));
    std::memcpy(info.colors, colors.data(), sizeof(info.colors));

    HDC dc = CreateCompatibleDC(nullptr);
    if (!dc) return false;
    void* pixels = nullptr;
    HBITMAP bitmap = CreateDIBSection(dc,
        reinterpret_cast<const BITMAPINFO*>(&info), DIB_RGB_COLORS,
        &pixels, nullptr, 0);
    if (!bitmap) {
        DeleteDC(dc);
        return false;
    }
    HGDIOBJ previous = SelectObject(dc, bitmap);
    if (!previous || previous == HGDI_ERROR) {
        DeleteObject(bitmap);
        DeleteDC(dc);
        return false;
    }
    Reset();
    dc_ = dc;
    bitmap_ = bitmap;
    previous_ = previous;
    pixels_ = static_cast<std::uint8_t*>(pixels);
    width_ = width;
    height_ = height;
    stride_ = static_cast<std::size_t>(stride);
    Clear(0);
    return true;
}

bool Dib::SetPalette(const data::PaletteResult& palette)
{
    if (!dc_ || !palette) return false;
    RGBQUAD entries[256];
    const auto colors = palette.ToRgbQuad();
    static_assert(sizeof(entries) == sizeof(colors));
    std::memcpy(entries, colors.data(), sizeof(entries));
    return SetDIBColorTable(dc_, 0, 256, entries) == 256;
}

void Dib::Clear(std::uint8_t index)
{
    if (pixels_) std::memset(pixels_, index, stride_ * height_);
}

bool Dib::BlitTo(HDC target, int x, int y) const
{
    if (!dc_ || !target) return false;
    const BOOL copied = BitBlt(target, x, y, width_, height_, dc_, 0, 0, SRCCOPY);
    // The caller can write the source pixels again as soon as we return.
    const BOOL flushed = GdiFlush();
    return copied && flushed;
}
} // namespace sc2k::render
