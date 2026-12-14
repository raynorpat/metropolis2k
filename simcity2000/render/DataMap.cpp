#include "render/DataMap.h"
#include "sim/MapLayers.h"

namespace sc2k::render {
namespace {
constexpr DataBand levels[] = {
    {15,256,"0-15"}, {31,468,"16-31"}, {63,469,"32-63"}, {95,470,"64-95"},
    {127,471,"96-127"}, {159,472,"128-159"}, {191,473,"160-191"},
    {223,474,"192-223"}, {255,475,"224-255"}
};
constexpr DataBand service[] = {
    {0,256,"No network"}, {1,300,"Served"}, {2,303,"Unserved"}
};
constexpr DataBand trend[] = {
    {124,477,"Decline"}, {130,256,"Stable"}, {255,476,"Growth"}
};

std::optional<int> Sample(const sim::CityModel& city, DataLayer layer, int x, int y)
{
    const auto index = sim::TileIndex(x,y);
    if (!index) return std::nullopt;
    if (layer == DataLayer::Power || layer == DataLayer::Water) {
        const int network = layer == DataLayer::Power ? 0x80 : 0x20;
        const auto flags = city.xbit[*index];
        if (!(flags & network)) return 0;
        return flags & (network >> 1) ? 1 : 2;
    }
    const auto read = [](const auto& plane, std::optional<std::size_t> slot) -> std::optional<int> {
        if (!plane || !slot) return std::nullopt;
        return (*plane)[*slot];
    };
    switch (layer) {
    case DataLayer::Traffic: return read(city.xtrf, sim::TileToStatisticsIndex(x,y));
    case DataLayer::Crime: return read(city.xcrm, sim::TileToStatisticsIndex(x,y));
    case DataLayer::Pollution: return read(city.xplt, sim::TileToStatisticsIndex(x,y));
    case DataLayer::LandValue: return read(city.xval, sim::TileToStatisticsIndex(x,y));
    case DataLayer::Population: return read(city.xpop, sim::TileToCoverageIndex(x,y));
    case DataLayer::Growth:
    case DataLayer::GrowthTrend: return read(city.xrog, sim::TileToCoverageIndex(x,y));
    case DataLayer::Police: return read(city.xplc, sim::TileToCoverageIndex(x,y));
    case DataLayer::Fire: return read(city.xfir, sim::TileToCoverageIndex(x,y));
    default: return std::nullopt;
    }
}
}

DataLegend Legend(DataLayer layer)
{
    switch (layer) {
    case DataLayer::Traffic: return {"Traffic",levels,9};
    case DataLayer::Population: return {"Population density",levels,9};
    case DataLayer::Growth: return {"Growth rate",levels,9};
    case DataLayer::Crime: return {"Crime",levels,9};
    case DataLayer::Police: return {"Police coverage",levels,9};
    case DataLayer::Pollution: return {"Pollution",levels,9};
    case DataLayer::LandValue: return {"Land value",levels,9};
    case DataLayer::Fire: return {"Fire coverage",levels,9};
    case DataLayer::Power: return {"Power",service,3};
    case DataLayer::Water: return {"Water",service,3};
    case DataLayer::GrowthTrend: return {"Growth trend",trend,3};
    default: return {"",nullptr,0};
    }
}

std::optional<int> DataSprite(const sim::CityModel& city, DataLayer layer, int x, int y)
{
    const auto value = Sample(city,layer,x,y);
    if (!value) return std::nullopt;
    const auto legend = Legend(layer);
    for (int i = 0; i < legend.count; ++i)
        if (*value <= legend.bands[i].last) return legend.bands[i].sprite;
    return std::nullopt;
}
}
