#pragma once
#include "sim/BuildingCatalog.h"

namespace sc2k::sim { class SimulationState; }

namespace sc2k::ui {
struct TileQuery
{
    int x, y, building, nameId, zone, altitude;
    bool powered, watered;
    std::optional<sim::FootprintOrigin> owner;
    std::optional<int> landValue, crime, pollution, carsPerMinute;
    std::optional<int> police, fire, population;
    std::optional<int> monthlyGallons, storedGallons;
};

int RatingId(int value);
std::optional<TileQuery> QueryTile(const sim::CityModel& city, const sim::SimulationState& state,
                                   const sim::BuildingCatalog& catalog, int x, int y);
}
