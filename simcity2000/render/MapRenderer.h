#pragma once

#include "data/SpriteBank.h"
#include "render/Dib.h"
#include "render/DataMap.h"
#include "sim/CityModel.h"
#include <cstdint>
#include <optional>
#include <string>

namespace sc2k::render {

enum class Zoom { Small, Medium, Large };

struct Viewport
{
    Zoom zoom = Zoom::Large;
    // Screen position of the unraised (0,0) tile's left/bottom baseline.
    // Increasing either origin pans the whole map in that screen direction.
    int originX = 0;
    int originY = 0;
    std::uint8_t background = 0;
    int turns = 0; // Counterclockwise quarter turns relative to the loaded planes.
    bool underground = false;
    DataLayer dataLayer = DataLayer::Off;
    unsigned markerFrame=0;
    bool showBuildings=true,showInfrastructure=true,showZones=true;
    bool BelowGround() const { return underground && dataLayer == DataLayer::Off; }
};

struct ScreenPoint { std::int64_t x = 0, y = 0; };
struct MapTile { int x, y; };

struct MapRenderResult
{
    bool ok = false;
    std::size_t tilesVisited = 0;
    std::size_t spritesDrawn = 0; // intersecting sprite rectangles, before mask
    std::string error;
    explicit operator bool() const noexcept { return ok; }
};

class MapRenderer
{
public:
    // The file's first grid coordinate is the major index: x * 128 + y.
    // ALTM contains packed ground and water elevations, not one scalar height.
    static ScreenPoint Project(int x, int y, std::uint16_t altm,
                               std::uint8_t terrain, const Viewport& viewport);

    // Surface sprite used to outline a graded tile in the active view.
    static int SurfaceSpriteId(std::uint8_t terrain, const Viewport& viewport);

    // Returns loaded city coordinates. The caller owns client clipping.
    static std::optional<MapTile> Pick(const sim::CityModel& city, const Viewport& viewport,
                                       int screenX, int screenY);

    // Surface or underground map. Banks are borrowed for
    // this call only. Small/medium use SMALLMED.DAT; large uses LARGE.DAT.
    // SPECIAL.DAT supplies medium transport/buildings absent from SMALLMED.
    // The optional empty special bank is useful with self-contained banks.
    // Failure returns an error; the target may contain a partial frame.
    static MapRenderResult Render(const sim::CityModel& city, Dib& target,
                                  const data::SpriteBankResult& large,
                                  const data::SpriteBankResult& smallmed,
                                  const Viewport& viewport,
                                  const data::SpriteBankResult& special = {});
};

} // namespace sc2k::render
