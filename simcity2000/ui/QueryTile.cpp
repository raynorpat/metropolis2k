#include "ui/QueryTile.h"
#include "sim/CityModel.h"
#include "sim/MapLayers.h"
#include "sim/SimulationState.h"

namespace sc2k::ui {
namespace {
int NameId(int id, int flags)
{
    // 00420A29 groups terrain and network variants before string lookup.
    if (id == 0) return flags & 4 ? (flags & 1 ? 753 : 752) : 751;
    if (id >= 124) return 593 + id - 102;
    int group = 0;
    for (int limit : {1,5,6,13,14,29,44,63,67,71,73,81,86,92,93,97,106,108,112,116,120,124}) {
        if (id < limit) break;
        ++group;
    }
    return 593 + group;
}

std::optional<int> Traffic(const sim::CityModel& city, int x, int y, int id)
{
    // 00420D07..00420F1C. Missing neighbours contribute zero at map edges.
    const bool highway = (id >= 73 && id <= 80) || (id >= 97 && id <= 107);
    if (!city.xtrf || !(highway || (id >= 29 && id <= 43) || (id >= 63 && id <= 70) ||
                        (id >= 81 && id <= 91) || (id >= 93 && id <= 96))) return std::nullopt;
    const auto sample = [&](int a, int b) {
        const auto cell = sim::TileToStatisticsIndex(a,b);
        return cell ? (*city.xtrf)[*cell] : 0;
    };
    const int sum = sample(x-1,y) + sample(x+1,y) + sample(x,y-1) + sample(x,y+1);
    return sum / (highway ? 4 : 8);
}
}

int RatingId(int value)
{
    // 004207DD and 004212B0. Resource 777 is "None".
    return 777 + (value >= 1) + (value >= 60) + (value >= 120) + (value >= 180);
}

std::optional<TileQuery> QueryTile(const sim::CityModel& city, const sim::SimulationState& state,
                                   const sim::BuildingCatalog& catalog, int x, int y)
{
    const auto cell = sim::TileIndex(x,y);
    if (!cell) return std::nullopt;
    const auto i = *cell;
    const auto half = *sim::TileToStatisticsIndex(x,y);
    const auto quarter = *sim::TileToCoverageIndex(x,y);
    TileQuery result{};
    result.x = x;
    result.y = y;
    result.building = city.xbld[i];
    result.nameId = NameId(result.building,city.xbit[i]);
    result.zone = city.xzon[i] & 15;
    result.owner = catalog.OwnedFootprint(city,x,y,state.controls.rotation);
    // Statistics and service flags belong to the click, even for a large building.
    result.powered = (city.xbit[i] & 0x40) != 0;
    result.watered = (city.xbit[i] & 0x10) != 0;
    const int level = (city.altm[i] & 31) - state.waterLevel;
    const bool slope = city.xter[i] > 0 && city.xter[i] < 16;
    result.altitude = level * 100 + (level >= 0 && slope ? 100 : 50);
    if (city.xval && level >= 0 && city.xter[i] < 16)
        result.landValue = ((*city.xval)[half] + 1) * 1000;
    if (city.xcrm) result.crime = (*city.xcrm)[half];
    if (city.xplt) result.pollution = (*city.xplt)[half];
    if (city.xplc) result.police = (*city.xplc)[quarter];
    if (city.xfir) result.fire = (*city.xfir)[quarter];
    if (city.xpop) result.population = (*city.xpop)[quarter];
    if (!result.zone) result.carsPerMinute = Traffic(city,x,y,result.building);
    if (result.building == 0xdc) {
        const auto pump = catalog.WaterContribution(city,x,y,state.weather.supportC,state.waterLevel);
        result.monthlyGallons = static_cast<std::int16_t>(pump->supply) * 720;
    } else if (result.building == 0xeb && result.owner && result.owner->size == 2) {
        int gallons = 0;
        for (int dx : {0,1})
            for (int dy : {0,-1})
                if (city.xbit[*sim::TileIndex(result.owner->x+dx,result.owner->y+dy)] & 0x10)
                    gallons += 10000;
        result.storedGallons = gallons;
    }
    return result;
}
}
