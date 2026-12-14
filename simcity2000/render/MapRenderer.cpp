#include "render/MapRenderer.h"
#include "render/TileBlitter.h"
#include "sim/ViewportTraversal.h"
#include "sim/MarkerSprite.h"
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

MapTile Turn(int x, int y, unsigned turns)
{
    switch (turns & 3) {
    case 1: return {y, 127-x};
    case 2: return {127-x, 127-y};
    case 3: return {127-y, x};
    default: return {x,y};
    }
}

std::size_t Index(int x, int y, int turns)
{
    const auto tile = Turn(x, y, 0u - unsigned(turns));
    return static_cast<std::size_t>(tile.x) * 128 + tile.y;
}

int PreviousDirection(int id, int first)
{
    return first + ((id - first + 3) & 3);
}

// 004D10A0. Keep reserved codes invalid instead of indexing past the table.
int TurnTerrain(int terrain, int turns)
{
    if (terrain < 64) {
        const int slope = terrain & 15;
        if (slope >= 1 && slope <= 12)
            return terrain - ((slope - 1) & 3) + ((slope - 1 - turns + 4) & 3);
        if (turns && (terrain == 14 || terrain == 30)) return 0;
    }
    if (terrain == 64 || terrain == 65) return terrain ^ (turns & 1);
    if (terrain >= 66 && terrain <= 69)
        return 66 + ((terrain - 66 + 4 - turns) & 3);
    return terrain;
}

// 004D0FA0 followed by the bridge and ramp corrections at 00457523.
void TurnBuilding(int& id, bool& mirror)
{
    if (id == 14 || id == 15) id = 29 - id;
    else if (id == 29 || id == 30) id = 59 - id;
    else if (id == 44 || id == 45) id = 89 - id;
    else if (id >= 67 && id <= 80) id += id % 2 ? 1 : -1;
    else if ((id >= 81 && id <= 92) || id == 106 || id == 107) {
        if (mirror && id <= 85) id = 166 - id;
        mirror = !mirror;
    } else if (id >= 93 && id <= 96) {
        constexpr int ramp[] = {94,93,96,95,96,95,94,93};
        id = ramp[id - 93 + (mirror ? 4 : 0)];
        mirror = !mirror;
    } else {
        for (int first : {16,20,24,31,35,39,46,50,54,59,63,97,101,108}) {
            if (id >= first && id < first + 4) {
                id = PreviousDirection(id, first);
                break;
            }
        }
    }
}

int TurnUnderground(int id, int turns)
{
    // 004D10E8, indexed by XUND. Crossing orientation alternates each turn.
    for (int i = 0; i < turns; ++i) {
        if (id == 1 || id == 2) id = 3 - id;
        else if (id == 16 || id == 17) id = 33 - id;
        else if (id == 31 || id == 32) id = 63 - id;
        else if (id >= 3 && id <= 14) id = PreviousDirection(id, 3 + (id-3)/4*4);
        else if (id >= 18 && id <= 29) id = PreviousDirection(id, 18 + (id-18)/4*4);
    }
    return id;
}

ScreenPoint ProjectDisplay(int x, int y, std::uint16_t altm, int terrain, const Viewport& viewport)
{
    const int scale = Scale(viewport.zoom);
    const int elevation = viewport.BelowGround() || terrain < 16 ? altm & 31 : (altm >> 5) & 31;
    return {viewport.originX + (std::int64_t(x) - y) * 4 * scale,
            viewport.originY + (std::int64_t(x) + y) * 2 * scale - elevation * 3 * scale};
}

// One call owns the lookup and frame state; the renderer retains no bank or
// city pointers after returning. Index order gives duplicate IDs last-wins.
class Frame
{
public:
    Frame(const sim::CityModel& city, Dib& target, const Viewport& viewport,
          MapRenderResult& result)
        : city_(city), target_(target), viewport_(viewport), result_(result),
          // MISC big-endian word 2 already describes the loaded plane orientation.
          turns_(viewport.turns & 3), orientation_((city.misc[11] + turns_) & 3),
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

    bool Markers()
    {
        if (!city_.xtxt || viewport_.underground || viewport_.dataLayer!=DataLayer::Off) return true;
        // Surface overlay pass, back to front. Keep repainting independent
        // of the simulation's random streams and of the viewport origin.
        for (int sum=0;sum<=254;++sum) {
            for (int x=std::max(0,sum-127);x<=std::min(127,sum);++x) {
                const int y=sum-x;
                const auto i=Index(x,y,turns_);
                const unsigned tag=(*city_.xtxt)[i];
                const bool wet=(city_.xbit[i]&4)!=0;
                if (tag<251 || (wet && tag>252)) continue;
                const unsigned phase=viewport_.markerFrame+unsigned(i)*37+unsigned(i/128)*13;
                const int id=base_+sim::MarkerOffset(tag,phase);
                const auto* sprite=Find(id);
                if (!sprite) return false;
                const int elevation=(city_.altm[i]>>(wet ? 5 : 0))&31;
                const auto left=std::int64_t(viewport_.originX)+(x-y+1)*4*scale_-sprite->width/2;
                const auto bottom=std::int64_t(viewport_.originY)+(sum*2-elevation*3)*scale_;
                if (!Bottom(id,left,bottom,(phase&4)!=0)) return false;
            }
        }
        return true;
    }

    bool Tile(int x, int y)
    {
        ++result_.tilesVisited;
        const auto i = Index(x, y, turns_);
        const auto terrain = TurnTerrain(city_.xter[i], turns_);
        if (TerrainId(terrain) < 0)
            return Fail("invalid terrain " + std::to_string(terrain) +
                        " at tile " + std::to_string(x) + "," + std::to_string(y));
        auto p = ProjectDisplay(x, y, city_.altm[i], terrain, viewport_);
        if (viewport_.dataLayer != DataLayer::Off) {
            // 0042F86C aligns the overlay to the original terrain sprite's top.
            const int ground = TerrainId(terrain);
            if (ground != 256) return Bottom(base_ + ground, p.x, p.y);
            const auto* flat = Find(base_ + ground);
            if (!flat) return false;
            const auto id = DataSprite(city_, viewport_.dataLayer, int(i/128), int(i%128));
            if (!id) return Fail("missing data map layer");
            return Draw(base_ + *id, p.x, p.y - flat->height);
        }
        if (viewport_.underground && (p.y + 4*scale_ < 0 || p.y > target_.Height() + 8LL*scale_))
            return true;

        int building = city_.xbld[i];
        bool mirror = (city_.xbit[i] & 2) != 0;
        if (building >= 14 && building < 112)
            for (int j = 0; j < turns_; ++j) TurnBuilding(building, mirror);
        constexpr int anchors[] = {0x80,0x10,0x20,0x40}; // 004C3F00
        const bool anchor = (city_.xzon[i] & anchors[orientation_]) != 0;
        if (viewport_.underground) return Underground(i, p, terrain, building, mirror, anchor);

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

        if ((!viewport_.showBuildings && building>=112) ||
            (!viewport_.showInfrastructure && building>=14 && building<112)) building=0;
        const int zone = viewport_.showZones ? city_.xzon[i] & 15 : 0;
        if (building == 0 || building < 29) {
            // Bare zoned land and rubble/trees use the zone diamond on flats.
            const int id = terrain == 0 && zone ? base_ + 290 + zone :
                                                 base_ + TerrainId(terrain);
            if (!Bottom(id, p.x, p.y)) return false;
            if (building == 0) return true;
            return Bottom(base_ + building, p.x,
                          p.y - (terrain == 13 ? 3 * scale_ : 0));
        }
        if (building < 112) {
            // 97..107 are 2x2 transport structures. Underlays use display axes.
            if (building >= 97 && building <= 107) {
                if (!anchor) return true;
                if (x == 127 || y == 0)
                    return Fail("transport footprint crosses the map boundary");
                if (scale_ != 1 && (!Terrain(x, y, p.x, p.y) ||
                    !Terrain(x, y - 1, p.x + 4 * scale_, p.y - 2 * scale_) ||
                    !Terrain(x + 1, y - 1, p.x + 8 * scale_, p.y) ||
                    !Terrain(x + 1, y, p.x + 4 * scale_, p.y + 2 * scale_))) return false;
                p.y+=2*scale_;
                return Bottom(base_+building,p.x,p.y,mirror) && Traffic(i,x,y,building,p,false);
            }
            if ((scale_ != 1 || terrain == 13) && !Terrain(x, y, p.x, p.y)) return false;
            if (terrain==13) p.y-=3*scale_;
            return Bottom(base_+building,p.x,p.y,mirror) && Traffic(i,x,y,building,p,mirror);
        }
        if (!anchor) return true;
        if (orientation_ & 1) mirror = !mirror;
        const auto* sprite = Find(base_ + building);
        if (!sprite) return false;
        // Large footprints are anchored at their leftmost tile; align the
        // sprite's bottom diamond using width/4, not its image height alone.
        return Bottom(base_ + building, p.x, p.y + sprite->width / 4 - 2 * scale_, mirror);
    }

private:
    // Surface painters 00431EC7, 00431120 and 004303B7. The indexed
    // overlays animate with the document palette, independently of XTHG.
    bool Traffic(std::size_t i,int x,int y,int building,ScreenPoint p,bool mirror)
    {
        if (!city_.xtrf || building>105) return true;
        const int density=(*city_.xtrf)[(i/256)*64+(i%128)/2];
        const bool highway=(building>=73 && building<=80) || building>=97;
        if (density<=(highway?28:85)) return true;

        // 004CF5B3, indexed by the rotated transport tile ID starting at 29.
        constexpr int overlays[]={
            1,2,3,4,5,6,7,8,9,10,2,1,2,1,2, // 29..43
            0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0, // 44..62
            2,1,0,0,1,2,1,2,0,0, // 63..72
            11,12,11,12,11,12,11,12, // 73..80
            13,13,13,13,13,13,13,13,0,0,0,0, // 81..92
            15,16,17,18,19,20,21,22,23,24,25,26,27 // 93..105
        };
        int overlay=overlays[building-29];
        if (!overlay) return true;
        if (overlay==11) overlay+=x&1;
        else if (overlay==12) { mirror=true; overlay-=y&1; }
        // 004CF620. The small bank only contains the light variants.
        if (scale_!=1 && density>(highway?56:170)) {
            if (overlay<=14) overlay+=27;
            else if (overlay>=19) overlay+=23;
        }
        // 00471CFE dispatches the road-only blitter at 0047254E.
        const int id=base_+399+overlay;
        const auto* sprite=Find(id);
        return sprite && Draw(id,p.x,p.y-sprite->height,mirror,true);
    }

    bool Underground(std::size_t i, ScreenPoint p, int terrain, int building, bool mirror, bool anchor)
    {
        // 0042EE48 uses the soil sprite's top for every XUND layer, even
        // when the selected pipe or subway sprite has a different height.
        if (terrain == 31) return Fail("reserved underground terrain 31");
        const int soil = 305 + (terrain >= 48 ? 0 : std::min(terrain & 15, 13));
        const auto* metric = Find(base_ + soil);
        if (!metric) return false;
        const auto top = p.y - metric->height;
        const auto altm = city_.altm[i];
        const int depth = (altm >> 10) & 31;
        if (depth == 1 && !Bottom(base_ + 62 + terrain, p.x, p.y)) return false;
        if (depth > 1 && !Bottom(base_ + 352, p.x, p.y + (depth-1)*3*scale_)) return false;

        const int und = city_.xund ? TurnUnderground((*city_.xund)[i], turns_) : 0;
        if (und > 35) return Fail("invalid XUND " + std::to_string(und));
        const auto flags = city_.xbit[i];
        const bool served = (flags & 0x30) == 0x30;
        if (und >= 16 && und <= 32) {
            if (!Draw(base_ + 318 + und + (served ? 116 : 0), p.x, top)) return false;
        } else {
            if (und && !Draw(base_ + 318 + und, p.x, top)) return false;
            if (flags & 0x20) {
                if (!Draw(base_ + (served ? 467 : 351), p.x, top)) return false;
            } else if (!und && !Draw(base_ + soil, p.x, top)) return false;
        }

        // Default transport and zone visibility. Underground buildings
        // use a zone diamond instead of their surface footprint.
        if (building < 14) return true;
        int id = base_ + building;
        if (building >= 112) {
            constexpr int zones[] = {3,0,0,1,1,2,2,4,4,4,4,4,4,4,4,4};
            id = base_ + 354 + zones[city_.xzon[i] & 15];
            if (!Draw(id, p.x, top)) return false;
        } else {
            const bool wide = building >= 97 && building <= 107;
            if (flags & 4) p.y += ((altm & 31) - ((altm >> 5) & 31))*3*scale_;
            else if (!wide && soil == 318) p.y -= 3*scale_;
            if (wide) return !anchor || Bottom(id, p.x, p.y + 2*scale_, mirror);
            if (!Bottom(id, p.x, p.y, mirror)) return false;
        }
        if ((flags & 0xc0) != 0x80) return true;
        const auto* sprite = Find(id);
        return sprite && Draw(base_ + 386, p.x + sprite->width/2 - 4*scale_, p.y - 4*scale_);
    }

    bool Fail(const std::string& message) { result_.error = message; return false; }
    const data::Sprite* Find(int id)
    {
        if (id >= 0 && id < static_cast<int>(sprites_.size()) && sprites_[id])
            return sprites_[id];
        Fail("missing sprite " + std::to_string(id));
        return nullptr;
    }
    bool Draw(int id, std::int64_t x, std::int64_t top, bool mirror = false, bool roadOnly = false)
    {
        const auto* s = Find(id);
        if (!s) return false;
        if (x >= target_.Width() || top >= target_.Height() ||
            x + s->width <= 0 || top + s->height <= 0) return true;
        // Intersection with an int-sized DIB guarantees these coordinates fit
        // int even when the original projection/origin addition did not.
        if (!BlitSprite(target_, *s, static_cast<int>(x), static_cast<int>(top), mirror, roadOnly))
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
        const auto code = TurnTerrain(city_.xter[Index(x, y, turns_)], turns_);
        const int id = TerrainId(code);
        if (id < 0) return Fail("invalid terrain " + std::to_string(code));
        return Bottom(base_ + id, screenX, baseline);
    }

    const sim::CityModel& city_;
    Dib& target_;
    const Viewport& viewport_;
    MapRenderResult& result_;
    int turns_, orientation_, scale_, base_;
    std::vector<const data::Sprite*> sprites_;
};
} // namespace

int MapRenderer::SurfaceSpriteId(std::uint8_t terrain, const Viewport& viewport)
{
    const int id=TerrainId(TurnTerrain(terrain,viewport.turns & 3));
    return id<0 ? -1 : id+500*static_cast<int>(viewport.zoom);
}

ScreenPoint MapRenderer::Project(int x, int y, std::uint16_t altm,
                                 std::uint8_t terrain, const Viewport& viewport)
{
    const auto tile = Turn(x, y, viewport.turns);
    return ProjectDisplay(tile.x, tile.y, altm, TurnTerrain(terrain, viewport.turns & 3), viewport);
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
        const auto altm = city.altm[Index(tile.x, tile.y, viewport.turns)];
        const int height = viewport.BelowGround() ? altm & 31 : std::max(altm & 31, (altm >> 5) & 31);
        if ((advanceX ? x : y) * step - height * 3 * scale < (advanceX ? u : v))
            best = tile;
    }
    if (best.x < 0 || best.y < 0) return std::nullopt;
    return Turn(best.x, best.y, 0u - unsigned(viewport.turns));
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
    target.Clear(viewport.underground ? 7 : viewport.background);
    // Reuse the numeric traversal only within its signed-word origin range.
    // Wide pans use the full diagonal pass so coordinates never wrap.
    if (viewport.BelowGround() && viewport.originX >= INT16_MIN && viewport.originX <= INT16_MAX &&
        viewport.originY >= INT16_MIN && viewport.originY <= INT16_MAX) {
        const sim::MarkerSpriteEnvironment view{static_cast<unsigned>(viewport.zoom),
            static_cast<std::int16_t>(viewport.originX), static_cast<std::int16_t>(viewport.originY)};
        sim::SurfaceTraversal walk;
        if (!sim::BuildUndergroundTraversal(view, {0,0,target.Width(),target.Height()}, walk, result.error))
            return result;
        for (const auto& visit : walk.visits)
            if (!frame.Tile(visit.x, visit.y)) return result;
        result.ok = true;
        return result;
    }
    // Original diagonal painter order: sum first, then first coordinate.
    for (int sum = 0; sum <= 254; ++sum) {
        for (int x = std::max(0, sum - 127); x <= std::min(127, sum); ++x) {
            if (!frame.Tile(x, sum - x)) return result;
        }
    }
    if (!frame.Markers()) return result;
    result.ok = true;
    return result;
}
} // namespace sc2k::render
