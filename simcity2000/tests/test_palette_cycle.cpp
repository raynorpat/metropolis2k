#include "render/Dib.h"
#include "render/PaletteCycle.h"
#include "sim/SimulationClock.h"
#include <cstdio>

#define CHECK(c) do { if (!(c)) { std::fprintf(stderr, "PaletteCycle line %d: %s\n", __LINE__, #c); return 1; } } while (0)

int main()
{
    using namespace sc2k;
    CHECK(sim::SimulationClock::kHeartbeatMilliseconds == 200);
    sim::HeartbeatRuntime runtime{};
    sim::SimulationClock clock(runtime);
    clock.SetSpeed(sim::Speed::Pause);
    data::PaletteResult master;
    master.ok = true;
    for (int i = 0; i < 256; ++i) {
        master.colors[i] = {static_cast<unsigned char>(i), static_cast<unsigned char>(255-i),
                            static_cast<unsigned char>(i^85), 0};
    }
    auto palette = master;
    render::Dib dib;
    CHECK(!dib.SetPalette(palette));
    CHECK(dib.Create(256, 1, master));
    CHECK(!dib.SetPalette({}));
    auto* pixels = dib.Pixels();
    for (int i = 0; i < 256; ++i) pixels[i] = static_cast<unsigned char>(i);
#ifdef WIN32
    HDC target = CreateCompatibleDC(nullptr);
    CHECK(target);
    BITMAPINFO info{};
    info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth = 256;
    info.bmiHeader.biHeight = -1;
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    void* output = nullptr;
    auto bitmap = CreateDIBSection(target, &info, DIB_RGB_COLORS, &output, nullptr, 0);
    CHECK(bitmap);
    auto old = SelectObject(target, bitmap);
    CHECK(old && old != HGDI_ERROR);
#endif
    unsigned digest = 2166136261u;
    for (int beat = 1; beat <= 32; ++beat) {
        clock.Heartbeat();
        CHECK(!clock.TryStep());
        render::CyclePalette(palette, runtime.ticks == 0);
        CHECK(dib.SetPalette(palette));
#ifdef WIN32
        CHECK(dib.BlitTo(target));
#endif
        CHECK(dib.Pixels() == pixels);
        for (int i = 0; i < 256; ++i) {
            CHECK(pixels[i] == i && master.colors[i].r == i);
            const unsigned tag = palette.colors[i].r;
            digest = (digest ^ tag) * 16777619u;
            const auto color = dib.Colors()[pixels[i]];
            CHECK(color.r == tag && color.g == 255-tag && color.b == (tag^85));
#ifdef WIN32
            CHECK((static_cast<DWORD*>(output)[i] & 0xffffff) ==
                  ((tag << 16) | ((255-tag) << 8) | (tag^85)));
#endif
        }
        if (beat == 7) CHECK(palette.colors[239].r == 239);
        if (beat == 8) CHECK(palette.colors[239].r == 224);
        if (beat == 16) CHECK(palette.colors[239].r == 225);
    }
    CHECK(digest == 0x88ee1fdbu); // tools/probe_win32_palette.py
    CHECK(dib.SetPalette(master) && dib.Colors()[239].r == 239);
#ifdef WIN32
    CHECK(dib.BlitTo(target));
    CHECK(GetPixel(target,239,0) == RGB(239,16,239^85));
    SelectObject(target, old);
    CHECK(DeleteObject(bitmap) && DeleteDC(target));
#endif
    return 0;
}
