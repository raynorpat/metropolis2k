#include "sim/BuildingCatalog.h"
#include "sim/CityModel.h"
#include "sim/MapLayers.h"

namespace sc2k::sim {

BuildingCatalog::BuildingCatalog() : sizes_(OriginalBuildingSizes()), corners_(OriginalCornerMarkers()),
    zoneBuildings_(OriginalZoneBuildingTables()) {}

BuildingCatalog::BuildingCatalog(std::optional<BuildingSizes> sizes,std::optional<CornerMarkers> corners,
    std::optional<ZoneBuildingTables> zoneBuildings)
    : sizes_(sizes),corners_(corners),zoneBuildings_(zoneBuildings) {}

PlantPowerContribution BuildingCatalog::PowerPlantContribution(int tileId, std::uint16_t altitude,
    std::uint8_t weatherB, std::uint8_t weatherC, std::optional<std::uint16_t> draw)
{
    switch (tileId) {
    case 0xc6: case 0xc7: return {PlantPowerStatus::Ready, 40};
    case 0xc8:
        if (!draw) return {PlantPowerStatus::DrawRequired};
        return {PlantPowerStatus::Ready,
                (static_cast<int>(altitude & 31) + static_cast<int>(*draw) % ((weatherB >> 3) + 1)) / 2};
    case 0xc9: return {PlantPowerStatus::Ready, 11};
    case 0xca: return {PlantPowerStatus::Ready, 48};
    case 0xcb: return {PlantPowerStatus::Ready, 111};
    case 0xcc: {
        const int divisor = (100 - static_cast<int>(weatherC)) / 10;
        if (divisor == 0) return {PlantPowerStatus::InvalidWeather};
        if (!draw) return {PlantPowerStatus::DrawRequired};
        return {PlantPowerStatus::Ready, static_cast<int>(*draw) % divisor + 5};
    }
    case 0xcd: return {PlantPowerStatus::Ready, 355};
    case 0xce: return {PlantPowerStatus::Ready, 555};
    case 0xcf: return {PlantPowerStatus::Ready, 44};
    default: return {PlantPowerStatus::NotPlant};
    }
}

std::optional<WaterTileContribution> BuildingCatalog::WaterContribution(const CityModel& city,
    int x, int y, std::uint8_t weatherC, std::int16_t waterLevel)
{
    const auto index = TileIndex(x, y);
    if (!index) return std::nullopt;
    WaterTileContribution result;
    const auto tile = city.xbld[*index];
    const auto flags = city.xbit[*index];
    if (tile < 0x70 || tile == 0xf4) return result;
    if (tile == 0xeb) {
        result.storageCapacity = 100;
        result.supply = (flags & 0x10) ? 100 : 0;
        result.clearXbitBits = 0x10;
        return result;
    }
    if (tile == 0xdc || tile == 0xfa) {
        if (!(flags & 0x40)) return result;
        if (tile == 0xdc)
            result.supply = static_cast<std::uint32_t>(static_cast<int>(waterLevel) * 5 + (weatherC >> 1));
        for (int dx = -1; dx <= 1; ++dx) {
            for (int dy = -1; dy <= 1; ++dy) {
                const auto neighbour = TileIndex(x + dx, y + dy);
                if (neighbour && (city.xbit[*neighbour] & 5) == (tile == 0xdc ? 4 : 5))
                    result.supply += tile == 0xdc ? 10u : 20u;
            }
        }
        return result;
    }
    result.demand = 1;
    return result;
}

std::optional<CoverageStationSource> BuildingCatalog::CoverageSource(const CityModel& city, int x, int y)
{
    if (x < 1 || x >= 127 || y < 1 || y >= 127) return std::nullopt;
    const auto index = TileIndex(x, y);
    if (!(city.xzon[*index] & 0x80)) return std::nullopt;
    CoverageStationKind kind;
    if (city.xbld[*index] == 0xd2) kind = CoverageStationKind::Police;
    else if (city.xbld[*index] == 0xd3) kind = CoverageStationKind::Fire;
    else return std::nullopt;
    const auto cell = *TileToCoverageIndex(x, y);
    return CoverageStationSource{kind, static_cast<int>(cell / 32), static_cast<int>(cell % 32),
                                 (city.xbit[*index] & 0x40) != 0};
}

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
{return ResolveOrigin(city,x,y,rotation,false);}
std::optional<FootprintOrigin> BuildingCatalog::QueryRemovalOrigin(const CityModel& city,int x,int y,int rotation) const
{return ResolveOrigin(city,x,y,rotation,true);}
std::optional<FootprintOrigin> BuildingCatalog::ResolveOrigin(const CityModel& city,int x,int y,int rotation,bool allowOutside) const
{
    const auto index = TileIndex(x, y);
    if (!index || (!allowOutside && (rotation < 0 || rotation > 3))) return std::nullopt;
    const int tile = city.xbld[*index];
    const auto size = FootprintSize(tile);
    if (!size) return std::nullopt;
    if ((tile >= 0x49 && tile <= 0x50) || (tile >= 0x61 && tile <= 0x6b))
        return FootprintOrigin{x & ~1, (y & ~1) + 1, 2};
    // Native table sizes other than2..4 return before any marker/rotation read.
    // Keep the bounded query's public rotation contract at entry, but removal
    // validates raw saved rotation only when this native path actually uses it.
    if (*size != 2 && (*size < 3 || *size > 4)) return FootprintOrigin{x, y, *size};
    if (rotation < 0 || rotation > 3 || !corners_) return std::nullopt;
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
    if (!allowOutside&&!TileIndex(x, y)) return std::nullopt;
    return FootprintOrigin{x, y, *size};
}

std::optional<FootprintOrigin> BuildingCatalog::OwnedFootprint(
    const CityModel& city, int x, int y, int rotation) const
{
    const auto cell = TileIndex(x,y);
    if (!cell || rotation < 0 || rotation > 3) return std::nullopt;
    const auto id = city.xbld[*cell];
    const auto size = FootprintSize(id);
    if (!size || *size < 1 || *size > 4) return std::nullopt;
    if (*size == 1) return FootprintOrigin{x,y,1};

    // Native marker searches can read beyond the edge. Instead verify every
    // possible containing square (at most 16), including all four corners.
    const int n = *size;
    const bool aligned = id < 0x70;
    if (!aligned && !corners_) return std::nullopt;
    for (int left = x-n+1; left <= x; ++left) {
        for (int top = y-n+1; top <= y; ++top) {
            if (aligned && ((left | top) & 1)) continue;
            if (!TileIndex(left,top) || !TileIndex(left+n-1,top+n-1)) continue;
            bool valid = true;
            for (int dx = 0; dx < n && valid; ++dx) {
                for (int dy = 0; dy < n && valid; ++dy) {
                    const auto i = *TileIndex(left+dx,top+dy);
                    valid = city.xbld[i] == id;
                    if (aligned) continue;
                    int marker = 0;
                    if ((dx == 0 || dx == n-1) && (dy == 0 || dy == n-1)) {
                        const int corner = dy == 0 ? (dx == 0 ? 0 : 1) : (dx == 0 ? 3 : 2);
                        marker = (*corners_)[rotation*4 + corner];
                    }
                    valid = valid && (city.xzon[i] & 0xf0) == marker;
                }
            }
            if (valid) return FootprintOrigin{left,top+n-1,n};
        }
    }
    return std::nullopt;
}

} // namespace sc2k::sim
