#include "sim/BuildingCatalog.h"
#include "sim/CityModel.h"
#include "sim/MapLayers.h"

namespace sc2k::sim {

BuildingCatalog::BuildingCatalog() : sizes_(OriginalBuildingSizes()), corners_(OriginalCornerMarkers()),
    zoneBuildings_(OriginalZoneBuildingTables()) {}

std::optional<int> BuildingCatalog::FootprintSize(int tileId) const
{
    if (tileId < 0 || tileId > 0xff) return std::nullopt;
    if ((tileId >= 0x49 && tileId <= 0x50) || (tileId >= 0x61 && tileId <= 0x6b))
        return 2;
    if (tileId < 0x70) return 1;
    if (!sizes_) return std::nullopt;
    return (*sizes_)[static_cast<std::size_t>(tileId - 0x70)];
}

std::optional<ZoneBuildingDefinition> BuildingCatalog::ZoneBuilding(int tileId) const
{
    if (tileId < 0x70 || tileId >= 0xc6 || !zoneBuildings_) return std::nullopt;
    const auto index = static_cast<std::size_t>(tileId - 0x70);
    const int growthClass = zoneBuildings_->growthClasses[index];
    return ZoneBuildingDefinition{growthClass, static_cast<ZoneBuildingState>(zoneBuildings_->states[index]),
                                  zoneBuildings_->scanWeights[static_cast<std::size_t>(growthClass)]};
}

std::optional<FootprintOrigin> BuildingCatalog::QueryOrigin(const CityModel& city, int x, int y, int rotation) const
{
    const auto index = TileIndex(x, y);
    if (!index || rotation < 0 || rotation > 3) return std::nullopt;
    const int tile = city.xbld[*index];
    const auto size = FootprintSize(tile);
    if (!size) return std::nullopt;
    if ((tile >= 0x49 && tile <= 0x50) || (tile >= 0x61 && tile <= 0x6b))
        return FootprintOrigin{x & ~1, (y & ~1) + 1, 2};
    if (*size == 1) return FootprintOrigin{x, y, 1};
    if (!corners_) return std::nullopt;
    const auto markerAt = [&](int row, int column) -> std::optional<std::uint16_t> {
        const auto cell = TileIndex(row, column);
        if (!cell) return std::nullopt;
        return city.xzon[*cell] & 0xf0;
    };
    const int row = rotation * 4;
    if (*size >= 3) {
        // Native0044C340's ordered, coordinate-mutating marker search. These
        // are marker comparisons only, not checks of neighbouring building IDs.
        for (int corner = 0; corner < 4; ++corner) {
            const int dx = corner == 0 || corner == 3 ? -1 : 1;
            const int dy = corner < 2 ? -1 : 1;
            const auto marker = (*corners_)[row + corner];
            auto candidate = markerAt(x + dx, y + dy);
            if (!candidate) return std::nullopt;
            if (*candidate == marker) { x += dx; y += dy; }
            candidate = markerAt(x, y + dy);
            if (!candidate) return std::nullopt;
            if (*candidate == marker) y += dy;
            candidate = markerAt(x + dx, y);
            if (!candidate) return std::nullopt;
            if (*candidate == marker) x += dx;
        }
    }
    const auto marker = markerAt(x, y);
    if (!marker) return std::nullopt;
    if (*marker == (*corners_)[row]) y += *size - 1;
    else if (*marker == (*corners_)[row + 1]) { x += 1 - *size; y += *size - 1; }
    else if (*marker == (*corners_)[row + 2]) x += 1 - *size;
    if (!TileIndex(x, y)) return std::nullopt;
    return FootprintOrigin{x, y, *size};
}

} // namespace sc2k::sim
