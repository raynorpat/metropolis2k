#include "sim/Zoning.h"
#include "sim/BuildingEdits.h"
#include "sim/MapLayers.h"
#include <algorithm>

namespace sc2k::sim {
namespace {
// Menu 136 groups 0, 8..11. 0043C4B8 resolves zone IDs, 004C3B78 prices.
constexpr int prices[]={1,5,10,5,10,5,10,0,250,150};

bool Valid(const CityModel& city,const ZoneDrag& drag)
{
    const auto start=TileIndex(drag.x,drag.y);
    if (!start || !TileIndex(drag.endX,drag.endY) || drag.zone<0 || drag.zone>9 || !prices[drag.zone])
        return false;
    return !(city.xbit[*start]&4) && city.xbld[*start]!=5 && (city.xzon[*start]&15)!=7;
}
}

bool ZoneEligible(const CityModel& city,int x,int y)
{
    const auto i=TileIndex(x,y);
    if (!i) return false;
    const auto b=city.xbld[*i];
    return !city.xter[*i] && b<29 && b!=5 && b!=13 && (city.xzon[*i]&15)!=7;
}

std::optional<int> ZonePrice(const CityModel& city,ZoneDrag drag)
{
    if (!Valid(city,drag)) return std::nullopt;
    const int unit=prices[drag.zone];
    // The first pick uses 0043BA71, even for an already matching zone.
    if (!drag.moved && drag.x==drag.endX && drag.y==drag.endY) {
        const int terrain=city.xter[drag.x*128+drag.y],slope=terrain&15;
        return unit+(terrain<48 && slope>=5 && slope<=12 ? 25 : 0);
    }
    // 0043B435 resets the grading surcharge and counts changed eligible tiles.
    int total=0;
    for (int x=std::min(drag.x,drag.endX);x<=std::max(drag.x,drag.endX);++x)
        for (int y=std::min(drag.y,drag.endY);y<=std::max(drag.y,drag.endY);++y)
            if (ZoneEligible(city,x,y) && (city.xzon[x*128+y]&15)!=drag.zone) total+=unit;
    return total;
}

bool WriteZone(CityModel& city,SimulationState& state,ZoneDrag drag)
{
    if (!Valid(city,drag)) return false;
    std::string error;
    for (int x=std::min(drag.x,drag.endX);x<=std::max(drag.x,drag.endX);++x) {
        for (int y=std::min(drag.y,drag.endY);y<=std::max(drag.y,drag.endY);++y) {
            const auto i=x*128+y;
            // 0043C4B8 additionally checks water and visits matching cells too.
            if ((city.xbit[i]&4) || !ZoneEligible(city,x,y)) continue;
            if (!drag.zone && city.xbld[i]>=1 && city.xbld[i]<=4 &&
                !ReplaceBuildingTile(city,state,short(x),short(y),0,error)) return false;
            city.xzon[i]=std::uint8_t((city.xzon[i]&0xf0)|drag.zone);
        }
    }
    return true;
}
}
