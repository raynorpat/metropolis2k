#include "data/CityFile.h"
#include "render/MapRenderer.h"
#include "render/PaletteCycle.h"

#include <algorithm>
#include <array>
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <memory>
#include <vector>

namespace {
using namespace sc2k;
using render::Dib;
using render::MapRenderer;
using render::Viewport;
using render::Zoom;

#define CHECK(condition) do { if (!(condition)) { \
    std::fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #condition); \
    return false; } } while (0)

std::size_t Tile(int x, int y) { return x * 128 + y; }
data::PaletteResult TestPalette()
{
    data::PaletteResult p;
    p.ok = true;
    return p;
}

data::Sprite Solid(int id, int width, int height, unsigned char color)
{
    data::Sprite s;
    s.id = static_cast<std::uint16_t>(id);
    s.width = width;
    s.height = height;
    s.pixels.assign(static_cast<std::size_t>(width) * height, color);
    s.mask.assign(s.pixels.size(), 1);
    return s;
}

data::SpriteBankResult Bank(int base)
{
    data::SpriteBankResult b;
    b.ok = true;
    b.sprites = {Solid(base + 256, 1, 1, 40),
                 Solid(base + 257, 1, 1, 41),
                 Solid(base + 270, 1, 1, 42),
                 Solid(base + 291, 1, 1, 43),
                 Solid(base + 269, 1, 1, 44),
                 Solid(base + 284, 1, 1, 45)};
    return b;
}

unsigned char Pixel(const Dib& d, int x, int y)
{
    return d.Pixels()[y * d.Stride() + x];
}

bool Projection()
{
    Viewport v{Zoom::Large, 100, 200};
    auto p = MapRenderer::Project(3, 1, 2, 0, v);
    CHECK(p.x == 132 && p.y == 208);
    p = MapRenderer::Project(3, 1, 2 | (5 << 5), 0x10, v);
    CHECK(p.x == 132 && p.y == 172);
    // High ALTM flags do not become hundreds of elevation levels.
    p = MapRenderer::Project(3, 1, 0xfc02, 0, v);
    CHECK(p.y == 208);
    v.zoom = Zoom::Medium;
    p = MapRenderer::Project(3, 1, 2, 0, v);
    CHECK(p.x == 116 && p.y == 204);
    v.zoom = Zoom::Small;
    p = MapRenderer::Project(3, 1, 2, 0, v);
    CHECK(p.x == 108 && p.y == 202);
    v = {Zoom::Large, INT_MAX, INT_MIN};
    p = MapRenderer::Project(127, 0, 31, 0, v);
    CHECK(p.x == std::int64_t(INT_MAX) + 2032);
    CHECK(p.y == std::int64_t(INT_MIN) + 644);
    return true;
}

bool TrafficThresholds()
{
    auto city=std::make_unique<sim::CityModel>();
    city->xtrf.emplace();
    auto bank=Bank(1000);
    for (int road:{29,73,74}) {
        auto surface=Solid(1000+road,2,1,161);
        surface.pixels[1]=124; // Adjacent curb must survive the traffic pass.
        bank.sprites.push_back(surface);
    }
    for (int overlay:{1,11,12,28,38,39})
        bank.sprites.push_back(Solid(1399+overlay,2,1,static_cast<unsigned char>(overlay)));
    Dib d;
    CHECK(d.Create(48,48,TestPalette()));
    const Viewport view{Zoom::Large,20,4};
    const auto check=[&](int road,int density,int expected) {
        city->xbld[Tile(2,2)]=static_cast<unsigned char>(road);
        (*city->xtrf)[65]=static_cast<unsigned char>(density);
        return MapRenderer::Render(*city,d,bank,{},view) &&
               Pixel(d,20,35)==expected && Pixel(d,21,35)==124;
    };
    CHECK(check(29,85,161) && check(29,86,1) && check(29,170,1) && check(29,171,28));
    CHECK(check(73,28,161) && check(73,29,11) && check(73,56,11) && check(73,57,38));
    CHECK(check(74,29,12) && check(74,57,39));
    return true;
}

bool TerrainAndZoom()
{
    sim::CityModel city;
    city.xter[Tile(1, 0)] = 1;
    city.xter[Tile(0, 1)] = 0x10;
    city.altm[Tile(0, 1)] = 1 | (2 << 5);
    city.xzon[Tile(2, 0)] = 1;
    auto large = Bank(1000);
    auto medium = Bank(500);
    const auto bankSmall = Bank(0);
    medium.sprites.insert(medium.sprites.end(), bankSmall.sprites.begin(), bankSmall.sprites.end());
    Dib d;
    CHECK(d.Create(256, 256, TestPalette()));
    for (Zoom zoom : {Zoom::Small, Zoom::Medium, Zoom::Large}) {
        const int scale = zoom == Zoom::Large ? 4 : zoom == Zoom::Medium ? 2 : 1;
        const Viewport v{zoom, 100, 100, 77};
        auto r = MapRenderer::Render(city, d, large, medium, v);
        CHECK(r.ok && r.tilesVisited == sim::kTileCount && r.spritesDrawn > 0);
        CHECK(Pixel(d, 100, 99) == 40);
        CHECK(Pixel(d, 100 + 4 * scale, 100 + 2 * scale - 1) == 41);
        CHECK(Pixel(d, 100 - 4 * scale, 100 - 4 * scale - 1) == 42);
        CHECK(Pixel(d, 100 + 8 * scale, 100 + 4 * scale - 1) == 43);
        CHECK(Pixel(d, 0, 0) == 77);
    }
    return true;
}

bool BuildingsAndOrder()
{
    sim::CityModel city;
    auto bank = Bank(1000);
    bank.sprites.push_back(Solid(1112, 64, 64, 7));
    bank.sprites.push_back(Solid(1113, 64, 64, 9));
    // These occupy the same diagonal; (1,0) must be painted after (0,1).
    city.xbld[Tile(0, 1)] = 112;
    city.xzon[Tile(0, 1)] = 0x80;
    city.xbld[Tile(1, 0)] = 113;
    city.xzon[Tile(1, 0)] = 0x80;
    // A non-anchor footprint must never add a duplicate building.
    city.xbld[Tile(0, 0)] = 112;
    city.xzon[Tile(0, 0)] = 0x10;
    Dib d;
    CHECK(d.Create(256, 256, TestPalette()));
    CHECK(MapRenderer::Render(city, d, bank, {}, {Zoom::Large, 100, 100}));
    CHECK(Pixel(d, 120, 60) == 9);
    Viewport hidden{Zoom::Large,100,100};
    hidden.showBuildings=false;
    CHECK(MapRenderer::Render(city,d,bank,{},hidden));
    CHECK(Pixel(d,120,60)==0 && Pixel(d,90,60)==0);
    CHECK(MapRenderer::Render(city,d,bank,{}, {Zoom::Large,100,100}));
    CHECK(Pixel(d, 90, 60) == 7);
    CHECK(Pixel(d, 105, 50) == 0);
    bank.sprites.push_back(Solid(1114, 64, 64, 11));
    city.xbld[Tile(0, 2)] = 114;
    city.xzon[Tile(0, 2)] = 0x80;
    CHECK(MapRenderer::Render(city, d, bank, {}, {Zoom::Large, 100, 100}));
    CHECK(Pixel(d, 120, 80) == 11); // later diagonal occludes both earlier tiles
    // XBIT bit 1 mirrors single-tile transport sprites, preserving mask.
    city = {};
    city.xbld[0] = 29;
    city.xbit[0] = 2;
    auto road = Solid(1029, 3, 1, 0);
    road.pixels = {5, 6, 7};
    bank.sprites.push_back(road);
    CHECK(MapRenderer::Render(city, d, bank, {}, {Zoom::Large, 100, 100}));
    CHECK(Pixel(d, 100, 99) == 7 && Pixel(d, 102, 99) == 5);
    city.xzon[0]=1;
    hidden.showInfrastructure=false;
    CHECK(MapRenderer::Render(city,d,bank,{},hidden));
    CHECK(Pixel(d,100,99)==43);
    hidden.showZones=false;
    CHECK(MapRenderer::Render(city,d,bank,{},hidden));
    CHECK(Pixel(d,100,99)==40 && city.xbld[0]==29 && city.xzon[0]==1);
    return true;
}

bool TransportFootprint()
{
    sim::CityModel city;
    auto medium = Bank(500);
    auto special = data::SpriteBankResult{};
    special.ok = true;
    // Isolate the four terrain underlays with one-pixel sprites; the bridge
    // mask is transparent except at its leftmost pixel on the final row.
    auto bridge = Solid(597, 32, 8, 50);
    std::fill(bridge.mask.begin(), bridge.mask.end(), 0);
    bridge.mask[7 * 32] = 1;
    special.sprites.push_back(bridge);
    special.sprites.push_back(Solid(756, 1, 1, 99));
    const auto bankSmall = Bank(0);
    medium.sprites.insert(medium.sprites.end(), bankSmall.sprites.begin(), bankSmall.sprites.end());
    bridge.id = 97;
    bridge.width = 16;
    bridge.height = 4;
    bridge.pixels.assign(64, 51);
    bridge.mask.assign(64, 0);
    bridge.mask[3 * 16] = 1;
    medium.sprites.push_back(bridge);
    city.xbld[Tile(1, 1)] = 97;
    city.xzon[Tile(1, 1)] = 0x80;
    city.xter[Tile(1, 1)] = 1;
    city.xter[Tile(1, 0)] = 0x10;
    city.xter[Tile(2, 0)] = 1;
    city.xter[Tile(2, 1)] = 0x10;
    Dib d;
    CHECK(d.Create(256, 256, TestPalette()));
    // Hide those neighboring footprint tiles as non-anchor bridge segments.
    for (auto i : {Tile(1, 0), Tile(2, 0), Tile(2, 1)}) city.xbld[i] = 97;
    CHECK(MapRenderer::Render(city, d, {}, medium, {Zoom::Medium, 100, 100}, special));
    CHECK(Pixel(d, 100, 99) == 40); // SMALLMED overrides a duplicate SPECIAL ID
    CHECK(Pixel(d, 100, 107) == 41);
    CHECK(Pixel(d, 108, 103) == 42);
    CHECK(Pixel(d, 116, 107) == 41);
    CHECK(Pixel(d, 108, 111) == 42);
    CHECK(Pixel(d, 100, 111) == 50);
    CHECK(MapRenderer::Render(city, d, {}, medium, {Zoom::Small, 100, 100}));
    CHECK(Pixel(d, 100, 105) == 51);
    // Small bridge sprites include their ground; medium uses four underlays.
    CHECK(Pixel(d, 100, 103) == 0);
    auto large = Bank(1000);
    bridge = Solid(1097, 64, 16, 52);
    std::fill(bridge.mask.begin(), bridge.mask.end(), 0);
    bridge.mask[15 * 64] = 1;
    large.sprites.push_back(bridge);
    CHECK(MapRenderer::Render(city, d, large, {}, {Zoom::Large, 100, 100}));
    CHECK(Pixel(d, 100, 115) == 41 && Pixel(d, 116, 107) == 42);
    CHECK(Pixel(d, 132, 115) == 41 && Pixel(d, 116, 123) == 42);
    CHECK(Pixel(d, 100, 123) == 52);
    return true;
}

bool BoundaryAndPan()
{
    sim::CityModel city;
    auto bank = Bank(1000);
    // Bottom edge exposes dirt layers, then water layers when XBIT says water.
    city.altm[Tile(127, 0)] = 2 | (3 << 5);
    city.xter[Tile(127, 0)] = 0x10;
    city.xbit[Tile(127, 0)] = 4;
    Dib d;
    CHECK(d.Create(100, 100, TestPalette()));
    CHECK(MapRenderer::Render(city, d, bank, {}, {Zoom::Large, -2012, -936}));
    CHECK(Pixel(d, 20, 79) == 44 && Pixel(d, 20, 67) == 44);
    CHECK(Pixel(d, 20, 55) == 45);
    CHECK(Pixel(d, 20, 43) == 42);
    CHECK(MapRenderer::Render(city, d, bank, {}, {Zoom::Large, INT_MAX, INT_MIN, 77}));
    for (int y = 0; y < d.Height(); ++y)
        for (int x = 0; x < d.Width(); ++x) CHECK(Pixel(d, x, y) == 77);
    return true;
}

bool DisasterTiles()
{
    sim::CityModel city;
    city.xtxt.emplace();
    Dib d;
    CHECK(d.Create(96,96,TestPalette()));
    for (auto zoom:{Zoom::Small,Zoom::Medium,Zoom::Large}) {
        const int base=int(zoom)*500,scale=1<<int(zoom);
        auto bank=Bank(base);
        for (int id:{396,397,398,399,492,493,494,496}) {
            auto sprite=Solid(base+id,4,3,static_cast<unsigned char>(id-300));
            sprite.mask[0]=0;
            bank.sprites.push_back(sprite);
        }
        Viewport v{zoom,48-4*scale,48};
        auto draw=[&](unsigned char tag) {
            (*city.xtxt)[0]=tag;
            return MapRenderer::Render(city,d,bank,bank,v).ok;
        };
        for (unsigned frame=0;frame<4;++frame) {
            v.markerFrame=frame;
            CHECK(draw(255) && Pixel(d,48,46)==96+frame && Pixel(d,46,45)==0);
            CHECK(draw(252) && Pixel(d,48,46)==192);
        }
        city.xbit[0]=4;
        city.altm[0]=32;
        CHECK(draw(252) && Pixel(d,48,46-3*scale)==192);
        CHECK(draw(255) && Pixel(d,48,46-3*scale)!=99);
        city.xbit[0]=0;
        city.altm[0]=0;
    }
    return true;
}

bool Errors()
{
    sim::CityModel city;
    Dib d;
    auto bank = Bank(1000);
    CHECK(!MapRenderer::Render(city, d, bank, {}, {}));
    CHECK(d.Create(32, 32, TestPalette()));
    CHECK(!MapRenderer::Render(city, d, {}, {}, {}));
    CHECK(!MapRenderer::Render(city, d, bank, {}, {static_cast<Zoom>(99)}));
    auto r = MapRenderer::Render(city, d, bank, {}, {Zoom::Medium});
    CHECK(!r && !r.error.empty());
    bank.sprites[0].mask.clear();
    r = MapRenderer::Render(city, d, bank, {}, {});
    CHECK(!r && !r.error.empty());
    bank = Bank(1000);
    city.xter[0] = 0xff;
    r = MapRenderer::Render(city, d, bank, {}, {});
    CHECK(!r && !r.error.empty());
    city = {};
    city.xbld[0] = 1; // missing the required building sprite
    r = MapRenderer::Render(city, d, bank, {}, {});
    CHECK(!r && r.error.find("1001") != std::string::npos);
    city = {};
    city.xbld[0] = 97;
    city.xzon[0] = 0x80;
    r = MapRenderer::Render(city, d, bank, {}, {});
    CHECK(!r && r.error.find("boundary") != std::string::npos);
    return true;
}

bool DemoCity()
{
    std::filesystem::path dir;
    if (const char* env = std::getenv("SC2K_DEMO_DIR")) dir = env;
#ifdef SC2K_DEMO_DIR
    else dir = SC2K_DEMO_DIR;
#endif
    if (dir.empty()) {
        std::puts("SKIP: demo-city renderer needs SC2K_DEMO_DIR");
        return true;
    }
    auto city = data::CityFile::Load(dir / "DEMOCITY.SC2");
    auto palette = data::Palette::Load(dir / "PAL_MSTR.BMP");
    auto large = data::SpriteBank::Load(dir / "LARGE.DAT");
    auto smallmed = data::SpriteBank::Load(dir / "SMALLMED.DAT");
    auto special = data::SpriteBank::Load(dir / "SPECIAL.DAT");
    CHECK(city && palette && large && smallmed && special);
    Dib d;
    CHECK(d.Create(1024, 768, palette));
    for (Zoom zoom : {Zoom::Small, Zoom::Medium, Zoom::Large}) {
        const int scale = zoom == Zoom::Large ? 4 : zoom == Zoom::Medium ? 2 : 1;
        // Compare every masked pixel with the supplied tile bank at this zoom.
        auto incident=std::make_unique<sim::CityModel>();
        incident->xtxt.emplace();
        Viewport tile{zoom,512-4*scale,384};
        CHECK(MapRenderer::Render(*incident,d,large,smallmed,tile,special));
        const std::vector<unsigned char> terrain(d.Pixels(),d.Pixels()+d.Stride()*d.Height());
        for (int offset:{396,397,398,399,492}) {
            const auto* sprite=(zoom==Zoom::Large ? large : smallmed).Find(500*int(zoom)+offset);
            CHECK(sprite && sprite->width<=1024 && sprite->height<=384);
            (*incident->xtxt)[0]=offset==492 ? 252 : 255;
            tile.markerFrame=offset==492 ? 0 : offset-396;
            CHECK(MapRenderer::Render(*incident,d,large,smallmed,tile,special));
            for (int y=0;y<sprite->height;++y) for (int x=0;x<sprite->width;++x) {
                const int px=512-sprite->width/2+x,py=384-sprite->height+y;
                const auto expected=sprite->Opaque(x,y) ? sprite->Pixel(x,y) : terrain[py*d.Stride()+px];
                CHECK(Pixel(d,px,py)==expected);
            }
        }
        const Viewport v{zoom, 512 - 4 * scale, 384 - 128 * scale, 0};
        auto r = MapRenderer::Render(city.city, d, large, smallmed, v, special);
        if (!r) std::fprintf(stderr, "demo render: %s\n", r.error.c_str());
        CHECK(r && r.tilesVisited == sim::kTileCount && r.spritesDrawn > 1000);
        std::array<bool, 256> colors{};
        std::size_t changed = 0;
        for (int y = 0; y < d.Height(); ++y) {
            for (int x = 0; x < d.Width(); ++x) {
                const auto c = Pixel(d, x, y);
                colors[c] = true;
                if (c != v.background) ++changed;
            }
        }
        CHECK(changed > 20000);
        CHECK(std::count(colors.begin(), colors.end(), true) > 16);
        // Optional local inspection artifact; copyrighted pixels stay outside
        // tracked source. No output files are produced in normal test runs.
        if (const char* output = std::getenv("SC2K_RENDER_OUTPUT_DIR")) {
            const auto path = std::filesystem::path(output) /
                ("demo_zoom_" + std::to_string(static_cast<int>(zoom)) + ".ppm");
            std::ofstream image(path, std::ios::binary);
            CHECK(image.good());
            image << "P6\n" << d.Width() << ' ' << d.Height() << "\n255\n";
            for (int y = 0; y < d.Height(); ++y) {
                for (int x = 0; x < d.Width(); ++x) {
                    const auto& c = palette.colors[Pixel(d, x, y)];
                    const char rgb[] = {static_cast<char>(c.r), static_cast<char>(c.g),
                                        static_cast<char>(c.b)};
                    image.write(rgb, sizeof(rgb));
                }
            }
            CHECK(image.good());
        }
        // Panning must be a translation of the same city, including clipping.
        std::vector<unsigned char> pixels(d.Pixels(), d.Pixels() + d.Stride() * d.Height());
        // The blue car is a moving color band on indexed road overlays.
        auto quiet=std::make_unique<sim::CityModel>(city.city);
        CHECK(quiet->xtrf);
        quiet->xtrf->fill(0);
        CHECK(MapRenderer::Render(*quiet,d,large,smallmed,v,special));
        auto cycled=palette;
        render::CyclePalette(cycled,false);
        render::CyclePalette(cycled,false); // Reduced sprites sample alternating indices.
        unsigned appeared=0,departed=0,blueCars=0;
        for (std::size_t i=0;i<pixels.size();++i) {
            const auto index=pixels[i];
            if (index==d.Pixels()[i]) continue;
            CHECK(d.Pixels()[i]==0xa1);
            if (index<171 || index>194) continue;
            const bool car=palette.colors[index].r==0;
            const bool next=cycled.colors[index].r==0;
            appeared+=!car && next;
            departed+=car && !next;
            blueCars+=car && palette.colors[index].b>0;
        }
        std::printf("Traffic zoom %d: %u pixels entered, %u left, %u blue\n",int(zoom),appeared,departed,blueCars);
        CHECK(appeared && departed);
        if (zoom==Zoom::Large) CHECK(blueCars);
        for (int mode = 1; mode <= static_cast<int>(render::DataLayer::GrowthTrend); ++mode) {
            auto data = v;
            data.dataLayer = static_cast<render::DataLayer>(mode);
            const auto result = MapRenderer::Render(city.city, d, large, smallmed, data, special);
            CHECK(result && result.spritesDrawn > 1000);
            CHECK(!std::equal(pixels.begin(), pixels.end(), d.Pixels()));
        }
        for (int turn = 0; turn < 4; ++turn) {
            auto underground = v;
            underground.turns = turn;
            underground.underground = true;
            const auto result = MapRenderer::Render(city.city, d, large, smallmed, underground, special);
            if (!result) std::fprintf(stderr, "underground turn %d: %s\n", turn, result.error.c_str());
            CHECK(result && result.spritesDrawn > 1000);
            CHECK(!std::equal(pixels.begin(), pixels.end(), d.Pixels()));
        }
        CHECK(MapRenderer::Render(city.city, d, large, smallmed, v, special));
        CHECK(std::equal(pixels.begin(), pixels.end(), d.Pixels()));
        for (int turns = 1; turns <= 4; ++turns) {
            auto rotated = v;
            rotated.turns = turns % 4;
            const auto result = MapRenderer::Render(city.city, d, large, smallmed, rotated, special);
            if (!result) std::fprintf(stderr, "turn %d: %s\n", turns, result.error.c_str());
            CHECK(result && result.tilesVisited == sim::kTileCount);
            CHECK(std::equal(pixels.begin(), pixels.end(), d.Pixels()) == (turns == 4));
        }
        Viewport moved = v;
        moved.originX += 17;
        moved.originY += 11;
        CHECK(MapRenderer::Render(city.city, d, large, smallmed, moved, special));
        for (int y = 11; y < d.Height(); ++y)
            for (int x = 17; x < d.Width(); ++x)
                CHECK(Pixel(d, x, y) == pixels[(y - 11) * d.Stride() + x - 17]);
        std::printf("demo render zoom %d: %zu sprites, %zu non-background pixels\n",
                    static_cast<int>(zoom), r.spritesDrawn, changed);
    }
    return true;
}
} // namespace

int RunMapRendererTests()
{
    struct Test { const char* name; bool (*run)(); };
    const Test tests[] = {{"projection", Projection}, {"terrain and zoom", TerrainAndZoom},
        {"buildings and painter order", BuildingsAndOrder}, {"transport footprint", TransportFootprint},
        {"boundary and pan", BoundaryAndPan}, {"road traffic", TrafficThresholds},
        {"disaster tiles", DisasterTiles}, {"errors", Errors}, {"demo city", DemoCity}};
    int failures = 0;
    for (const auto& t : tests) {
        if (!t.run()) { std::fprintf(stderr, "MapRenderer FAILED: %s\n", t.name); ++failures; }
    }
    return failures;
}
