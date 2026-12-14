#include "render/Dib.h"
#include "render/TileBlitter.h"

#include <cstdio>
#include <climits>
#include <vector>

namespace {
using sc2k::render::Dib;
using sc2k::render::BlitSprite;

#define CHECK(condition) do { if (!(condition)) { \
    std::fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #condition); \
    return false; } } while (0)

sc2k::data::PaletteResult Palette()
{
    sc2k::data::PaletteResult p;
    p.ok = true;
    p.colors[0] = {17, 43, 91, 0};
    p.colors[1] = {207, 61, 9, 0};
    p.colors[2] = {5, 181, 37, 0};
    return p;
}

bool DibPixels()
{
    Dib d;
#ifdef WIN32
    CHECK(!d.BlitTo(nullptr));
#endif
    CHECK(d.Create(3, 2, Palette()));
    CHECK(d.Width() == 3 && d.Height() == 2 && d.Stride() == 4);
    d.Clear(2);
    for (std::size_t i = 0; i < 8; ++i) CHECK(d.Pixels()[i] == 2);
    CHECK(!d.Create(0, 2, Palette()));
    CHECK(!d.Create(-1, 2, Palette()));
    CHECK(!d.Create(INT_MAX, INT_MAX, Palette()));
    CHECK(!d.Create(2, 2, {}));
    CHECK(d.Width() == 3 && d.Pixels()[0] == 2);
    CHECK(d.Create(1, 3, Palette()));
    CHECK(d.Width() == 1 && d.Height() == 3 && d.Stride() == 4);
    return true;
}

#ifdef WIN32
bool DibGdiRoundTrip()
{
    Dib source;
    CHECK(source.Create(3, 2, Palette()));
    source.Clear(0);
    source.Pixels()[0] = 1;
    source.Pixels()[source.Stride() + 2] = 2;
    HDC target = CreateCompatibleDC(nullptr);
    CHECK(target != nullptr);
    BITMAPINFO info{};
    info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth = 5;
    info.bmiHeader.biHeight = -4;
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    void* bits = nullptr;
    HBITMAP bitmap = CreateDIBSection(target, &info, DIB_RGB_COLORS,
                                    &bits, nullptr, 0);
    CHECK(bitmap != nullptr);
    HGDIOBJ old = SelectObject(target, bitmap);
    const bool copied = source.BlitTo(target, 1, 1);
    // Read through GDI as well as memory to verify orientation, offset and BGR.
    const COLORREF upper = GetPixel(target, 1, 1);
    const COLORREF lower = GetPixel(target, 3, 2);
    const auto* bytes = static_cast<const unsigned char*>(bits);
    const std::size_t pos = (1 * 5 + 1) * 4;
    const bool bgr = bytes[pos] == 9 && bytes[pos + 1] == 61 &&
                     bytes[pos + 2] == 207;
    SelectObject(target, old);
    DeleteObject(bitmap);
    DeleteDC(target);
    CHECK(copied && bgr);
    CHECK(upper == RGB(207, 61, 9) && lower == RGB(5, 181, 37));
    return true;
}
#endif

bool ClippingAndMask()
{
    Dib d;
    CHECK(d.Create(5, 4, Palette()));
    const sc2k::data::Sprite s{0, 3, 2, {0, 8, 9, 10, 11, 12},
                                      {1, 0, 1, 1, 1, 1}};
    // Compare every visible pixel with an independent placement oracle,
    // including all four clipped edges, padded rows and mirrored sources.
    for (bool mirror : {false, true}) {
        for (int y = -3; y <= 5; ++y) {
            for (int x = -4; x <= 6; ++x) {
                d.Clear(77);
                CHECK(BlitSprite(d, s, x, y, mirror));
                for (int row = 0; row < 4; ++row) {
                    for (int col = 0; col < 8; ++col) {
                        unsigned char expected = 77;
                        if (col < 5) {
                            int sx = col - x, sy = row - y;
                            if (sx >= 0 && sx < 3 && sy >= 0 && sy < 2) {
                                if (mirror) sx = 2 - sx;
                                const int i = sy * 3 + sx;
                                if (s.mask[i]) expected = s.pixels[i];
                            }
                        }
                        CHECK(d.Pixels()[row * d.Stride() + col] == expected);
                    }
                }
            }
        }
    }
    for (int extreme : {INT_MIN, INT_MAX}) {
        CHECK(BlitSprite(d, s, extreme, extreme));
    }
    auto malformed = s;
    malformed.mask.pop_back();
    d.Clear(77);
    CHECK(!BlitSprite(d, malformed, 0, 0));
    CHECK(d.Pixels()[0] == 77);
    malformed = s;
    malformed.pixels.clear();
    CHECK(!BlitSprite(d, malformed, 0, 0));
    Dib empty;
    CHECK(!BlitSprite(empty, s, 0, 0));
    return true;
}
} // namespace

int RunRenderTests()
{
    int failures = 0;
#ifdef WIN32
    if (!DibGdiRoundTrip()) ++failures;
#endif
    for (auto test : {DibPixels, ClippingAndMask})
        if (!test()) ++failures;
    return failures;
}
