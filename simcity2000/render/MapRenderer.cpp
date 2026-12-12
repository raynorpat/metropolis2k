#include "render/MapRenderer.h"
#include "render/TileBlitter.h"
#include <algorithm>
#include <vector>

namespace sc2k::render {
namespace {
int Scale(Zoom zoom)
{
    switch (zoom) {
    case Zoom::Small: return 1;
    case Zoom::Medium: return 2;
    case Zoom::Large: return 4;
    }
    return 0;
}

// 0x004CF4B0: dry slopes, submerged surfaces, shore slopes, waterfalls.
// Zero entries in the original table are unused/reserved terrain codes.
int TerrainId(unsigned terrain)
{
    if (terrain <= 13) return 256 + terrain;
    if (terrain == 14) return 269;
    if (terrain >= 16 && terrain <= 32) return 270;
    if ((terrain >= 33 && terrain <= 46) || (terrain >= 49 && terrain <= 62))
        return 270 + (terrain & 15);
    if (terrain == 48) return 270;
    if (terrain >= 64 && terrain <= 69) return 285 + terrain - 64;
    return -1;
}

std::size_t Index(int x, int y) { return static_cast<std::size_t>(x) * 128 + y; }

// One call owns the lookup and frame state; the renderer retains no bank or
// city pointers after returning. Index order gives duplicate IDs last-wins.
class Frame
{
public:
    Frame(const sim::CityModel& city, Dib& target, const Viewport& viewport,
          MapRenderResult& result)
        : city_(city), target_(target), viewport_(viewport), result_(result),
          scale_(Scale(viewport.zoom)), base_(viewport.zoom == Zoom::Large ? 1000 :
                                           viewport.zoom == Zoom::Medium ? 500 : 0),
          sprites_(65536, nullptr) {}

    bool Load(const data::SpriteBankResult& bank)
    {
        if (!bank) return Fail("selected sprite bank is not loaded");
        for (const auto& s : bank.sprites) {
            const auto size = s.width > 0 && s.height > 0 ?
                static_cast<std::uint64_t>(s.width) * s.height : 0;
            if (size == 0 || s.pixels.size() != size || s.mask.size() != size)
                return Fail("malformed sprite " + std::to_string(s.id));
            sprites_[s.id] = &s;
        }
        return true;
    }

    bool Tile(int x, int y)
    {
        ++result_.tilesVisited;
        const auto i = Index(x, y);
        const auto terrain = city_.xter[i];
        if (TerrainId(terrain) < 0)
            return Fail("invalid terrain " + std::to_string(terrain) +
                        " at tile " + std::to_string(x) + "," + std::to_string(y));
        const auto p = MapRenderer::Project(x, y, city_.altm[i], terrain, viewport_);

        // Exposed front map edges are stacked ground and water side faces.
        if (x == 127 || y == 127) {
            const int ground = city_.altm[i] & 31;
            const int water = (city_.altm[i] >> 5) & 31;
            const auto* wall = Find(base_ + 269);
            if (!wall) return false;
            std::int64_t top = viewport_.originY + (std::int64_t(x) + y) * 2 * scale_
                               - wall->height;
            for (int level = 0; level < ground; ++level, top -= 3 * scale_)
                if (!Draw(base_ + 269, p.x, top)) return false;
            if (city_.xbit[i] & 4) {
                for (int level = ground; level < water; ++level, top -= 3 * scale_)
                    if (!Draw(base_ + 284, p.x, top)) return false;
            }
        }

        const int building = city_.xbld[i];
        const int zone = city_.xzon[i] & 15;
        if (building == 0 || building < 29) {
            // Bare zoned land and rubble/trees use the zone diamond on flats.
            const int id = terrain == 0 && zone ? base_ + 290 + zone :
                                                 base_ + TerrainId(terrain);
            if (!Bottom(id, p.x, p.y)) return false;
            if (building == 0) return true;
            return Bottom(base_ + building, p.x,
                          p.y - (terrain == 13 ? 3 * scale_ : 0));
        }
        const bool mirror = (city_.xbit[i] & 2) != 0;
        if (building < 112) {
            // 97..107 are 2x2 transport structures. Only the visible corner
            // (0x80 for the default orientation) emits their sprite.
            if (building >= 97 && building <= 107) {
                if (!(city_.xzon[i] & 0x80)) return true;
                if (x == 127 || y == 0)
                    return Fail("transport footprint crosses the map boundary");
                if (scale_ != 1 && (!Terrain(x, y, p.x, p.y) ||
                    !Terrain(x, y - 1, p.x + 4 * scale_, p.y - 2 * scale_) ||
                    !Terrain(x + 1, y - 1, p.x + 8 * scale_, p.y) ||
                    !Terrain(x + 1, y, p.x + 4 * scale_, p.y + 2 * scale_))) return false;
                return Bottom(base_ + building, p.x, p.y + 2 * scale_, mirror);
            }
            if ((scale_ != 1 || terrain == 13) && !Terrain(x, y, p.x, p.y)) return false;
            return Bottom(base_ + building, p.x,
                          p.y - (terrain == 13 ? 3 * scale_ : 0), mirror);
        }
        if (!(city_.xzon[i] & 0x80)) return true;
        const auto* sprite = Find(base_ + building);
        if (!sprite) return false;
        // Large footprints are anchored at their leftmost tile; align the
        // sprite's bottom diamond using width/4, not its image height alone.
        return Bottom(base_ + building, p.x, p.y + sprite->width / 4 - 2 * scale_, mirror);
    }

private:
    bool Fail(const std::string& message) { result_.error = message; return false; }
    const data::Sprite* Find(int id)
    {
        if (id >= 0 && id < static_cast<int>(sprites_.size()) && sprites_[id])
            return sprites_[id];
        Fail("missing sprite " + std::to_string(id));
        return nullptr;
    }
    bool Draw(int id, std::int64_t x, std::int64_t top, bool mirror = false)
    {
        const auto* s = Find(id);
        if (!s) return false;
        if (x >= target_.Width() || top >= target_.Height() ||
            x + s->width <= 0 || top + s->height <= 0) return true;
        // Intersection with an int-sized DIB guarantees these coordinates fit
        // int even when the original projection/origin addition did not.
        if (!BlitSprite(target_, *s, static_cast<int>(x), static_cast<int>(top), mirror))
            return Fail("cannot blit sprite " + std::to_string(id));
        ++result_.spritesDrawn;
        return true;
    }
    bool Bottom(int id, std::int64_t x, std::int64_t bottom, bool mirror = false)
    {
        const auto* s = Find(id);
        return s && Draw(id, x, bottom - s->height, mirror);
    }
    bool Terrain(int x, int y, std::int64_t screenX, std::int64_t baseline)
    {
        const auto code = city_.xter[Index(x, y)];
        const int id = TerrainId(code);
        if (id < 0) return Fail("invalid terrain " + std::to_string(code));
        return Bottom(base_ + id, screenX, baseline);
    }

    const sim::CityModel& city_;
    Dib& target_;
    const Viewport& viewport_;
    MapRenderResult& result_;
    int scale_, base_;
    std::vector<const data::Sprite*> sprites_;
};
} // namespace

ScreenPoint MapRenderer::Project(int x, int y, std::uint16_t altm,
                                 std::uint8_t terrain, const Viewport& viewport)
{
    const int scale = Scale(viewport.zoom);
    const int elevation = terrain < 16 ? altm & 31 : (altm >> 5) & 31;
    return {viewport.originX + (std::int64_t(x) - y) * 4 * scale,
            viewport.originY + (std::int64_t(x) + y) * 2 * scale - elevation * 3 * scale};
}

std::optional<MapTile> MapRenderer::Pick(const sim::CityModel& city, const Viewport& viewport,
                                         int screenX, int screenY)
{
    const int scale = Scale(viewport.zoom);
    if (!scale) return std::nullopt;
    // 00437EA4 uses arithmetic shift for the half-pixel term, then signed
    // division toward zero for the initial tile. Keep wide panned coordinates.
    const auto dx = std::int64_t(screenX) - viewport.originX - 6;
    const auto dy = std::int64_t(screenY) - viewport.originY;
    const auto half = (dx - (dx < 0 ? 1 : 0)) / 2;
    const auto u = dy + half - 3 + (scale == 1 ? 8 : scale == 2 ? 12 : 16);
    const auto v = dy - half - 1 + 6 * scale;
    const int step = 4 * scale;
    auto x = u / step, y = v / step;
    if (x >= 128 || y >= 128 || x < -128 || y < -128) return std::nullopt;
    MapTile best{static_cast<int>(x), static_cast<int>(y)};

    // 004386C4 / 004388E7 / 00438B0A keep the last qualifying foreground
    // candidate. A failed height comparison does not terminate the scan.
    const bool xFirst = u > v;
    for (int i = 0; i < 256; ++i) {
        const bool advanceX = (i % 2 == 0) == xFirst;
        if (advanceX) ++x;
        else ++y;
        if (x >= 128 || y >= 128) break;
        if (x < 0 || y < 0) continue;
        const MapTile tile{static_cast<int>(x), static_cast<int>(y)};
        const auto altm = city.altm[Index(tile.x, tile.y)];
        const int height = std::max(altm & 31, (altm >> 5) & 31);
        if ((advanceX ? x : y) * step - height * 3 * scale < (advanceX ? u : v))
            best = tile;
    }
    if (best.x < 0 || best.y < 0) return std::nullopt;
    return best;
}

MapRenderResult MapRenderer::Render(const sim::CityModel& city, Dib& target,
                                    const data::SpriteBankResult& large,
                                    const data::SpriteBankResult& smallmed,
                                    const Viewport& viewport,
                                    const data::SpriteBankResult& special)
{
    MapRenderResult result;
    if (!target.Pixels()) { result.error = "render target is not created"; return result; }
    if (!Scale(viewport.zoom)) { result.error = "invalid zoom level"; return result; }
    Frame frame(city, target, viewport, result);
    if (special && !frame.Load(special)) return result;
    if (!frame.Load(viewport.zoom == Zoom::Large ? large : smallmed)) return result;
    target.Clear(viewport.background);
    // Original diagonal painter order: sum first, then first coordinate.
    for (int sum = 0; sum <= 254; ++sum) {
        for (int x = std::max(0, sum - 127); x <= std::min(127, sum); ++x) {
            if (!frame.Tile(x, sum - x)) return result;
        }
    }
    result.ok = true;
    return result;
}
} // namespace sc2k::render
