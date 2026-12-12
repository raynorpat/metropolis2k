#pragma once

#include "sim/OriginalTables.h"

#include <optional>

namespace sc2k::sim {

struct CityModel;
enum class PlantPowerStatus : std::uint8_t { NotPlant = 0, DrawRequired = 1, InvalidWeather = 2, Ready = 3 };
struct PlantPowerContribution { PlantPowerStatus status; int units = 0; };
enum class ZoneBuildingState : std::uint8_t { Developed = 0, Construction = 1, Abandoned = 2 };
struct ZoneBuildingDefinition
{
    int growthClass; // Native1..4 class, independent of physical footprint size.
    ZoneBuildingState state;
    int baseScanWeight; // Native census units; state/zone/anchor eligibility is separate.
};
struct WaterTileContribution
{
    std::uint32_t supply = 0;
    std::uint32_t demand = 0;
    std::uint32_t storageCapacity = 0;
    std::uint8_t clearXbitBits = 0; // Deferred native effect; query itself is read-only.
};
struct FootprintOrigin { int x, y, size; };
enum class CoverageStationKind : std::uint8_t { Police = 1, Fire = 2 };
struct CoverageStationSource
{
    CoverageStationKind kind;
    int x, y; // Native32-cell coverage coordinates.
    bool powered;
};

class BuildingCatalog
{
public:
    BuildingCatalog();
    // Explicit resource owners for headless callers; absent rules stay unavailable.
    BuildingCatalog(std::optional<BuildingSizes> sizes,std::optional<CornerMarkers> corners,
        std::optional<ZoneBuildingTables> zoneBuildings);

    // Base native power units per eligible visited tile, before network/policy
    // totals. Pure conversion: the caller owns eligibility and CRT draw order.
    // InvalidWeather rejects the solar zero divisor before requesting a draw.
    static PlantPowerContribution PowerPlantContribution(int tileId, std::uint16_t altitude,
        std::uint8_t weatherB, std::uint8_t weatherC, std::optional<std::uint16_t> draw = std::nullopt);

    // Native0044C340 size branch, restricted to byte IDs. A size does not imply
    // an occupied building, valid footprint, capacity or facility classification.
    // Table-backed IDs return unavailable when original data was not supplied.
    std::optional<int> FootprintSize(int tileId) const;
    // Eligible visited tile's first-pass water inputs, including clipped3x3
    // water-class samples. Caller owns traversal and applying the returned effect.
    static std::optional<WaterTileContribution> WaterContribution(const CityModel& city,
        int x, int y, std::uint8_t weatherC, std::int16_t waterLevel);
    // Source selected by0045AD35's interior scan and XZON80 gate. This is not
    // general footprint ownership; strength remains the funding contract.
    static std::optional<CoverageStationSource> CoverageSource(const CityModel& city, int x, int y);
    // Zone-building IDs0x70..0xC5. Other IDs or missing original data return none.
    std::optional<ZoneBuildingDefinition> ZoneBuilding(int tileId) const;

    // Read-only native origin query, not footprint ownership validation. Invalid
    // coordinates/rotation, unavailable tables or unsafe native reads return none.
    std::optional<FootprintOrigin> QueryOrigin(const CityModel& city, int x, int y, int rotation) const;
    // Presentation only. Require a complete footprint containing the selected cell.
    std::optional<FootprintOrigin> OwnedFootprint(const CityModel& city, int x, int y, int rotation) const;
    // Native removal query retaining safely derived outside results and raw
    // fast-return sizes. Rotation is required only for reached marker lookups;
    // singleton/aligned transport and table sizes outside2..4 do not use it.
    // Removal's size2 caller subtracts1 from Y before its bounded bridge query.
    std::optional<FootprintOrigin> QueryRemovalOrigin(const CityModel& city,int x,int y,int rotation) const;

private:
    std::optional<FootprintOrigin> ResolveOrigin(const CityModel& city,int x,int y,int rotation,bool allowOutside) const;
    std::optional<BuildingSizes> sizes_;
    std::optional<CornerMarkers> corners_;
    std::optional<ZoneBuildingTables> zoneBuildings_;
};

} // namespace sc2k::sim
