#pragma once

#include "sim/OriginalTables.h"

#include <optional>

namespace sc2k::sim {

struct CityModel;
enum class ZoneBuildingState : std::uint8_t { Developed = 0, Construction = 1, Abandoned = 2 };
struct ZoneBuildingDefinition
{
    int growthClass; // Native1..4 class, independent of physical footprint size.
    ZoneBuildingState state;
    int baseScanWeight; // Native census units; state/zone/anchor eligibility is separate.
};
struct FootprintOrigin { int x, y, size; };

class BuildingCatalog
{
public:
    BuildingCatalog();

    // Native0044C340 size branch, restricted to byte IDs. A size does not imply
    // an occupied building, valid footprint, capacity or facility classification.
    // Table-backed IDs return unavailable when original data was not supplied.
    std::optional<int> FootprintSize(int tileId) const;
    // Zone-building IDs0x70..0xC5. Other IDs or missing original data return none.
    std::optional<ZoneBuildingDefinition> ZoneBuilding(int tileId) const;

    // Read-only native origin query, not footprint ownership validation. Invalid
    // coordinates/rotation, unavailable tables or unsafe native reads return none.
    std::optional<FootprintOrigin> QueryOrigin(const CityModel& city, int x, int y, int rotation) const;

private:
    std::optional<BuildingSizes> sizes_;
    std::optional<CornerMarkers> corners_;
    std::optional<ZoneBuildingTables> zoneBuildings_;
};

} // namespace sc2k::sim
