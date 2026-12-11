#include "sim/BuildingEdits.h"
#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include "sim/MapLayers.h"

namespace sc2k::sim {
namespace {
unsigned SectorIndex(int id)
{
    switch(id){
    case 0xdd:return 1;case 0xde:return 2;case 0xe0:return 10;case 0xe2:return 11;
    case 0xe3:return 6;case 0xe4:return 7;case 0xe5:return 8;case 0xe7:return 12;
    case 0xe8:return 13;case 0xea:return 5;case 0xef:return 3;case 0xf1:return 9;
    case 0xf2:return 4;case 0xf6:return 14;case 0xf9:return 15;default:return 0;
    }
}
std::int16_t Word(std::uint32_t value)
{
    value&=65535u;return static_cast<std::int16_t>(value<32768u?int(value):int(value)-65536);
}
}
bool ReplaceBuildingTile(CityModel& city,SimulationState& state,std::int16_t x,
                         std::int16_t y,std::int16_t replacement,std::string& error)
{
    const auto tile=TileIndex(x,y);
    if(!tile){error.clear();return true;}
    const auto old=city.xbld[*tile];
    if((city.xzon[*tile]&15u)==7){
        auto& counts=state.census.sectorCounts;
        const auto from=SectorIndex(old),to=SectorIndex(replacement);
        counts[from]=static_cast<std::uint16_t>(counts[from]-1u);
        counts[to]=static_cast<std::uint16_t>(counts[to]+1u);
    }
    else {
        if(replacement<0||replacement>=256){error="Building replacement count index is outside the verified original interval";return false;}
        auto& counts=state.buildingTileCounts;
        counts[old]=Word(static_cast<std::uint16_t>(counts[old])-1u);
        counts[replacement]=Word(static_cast<std::uint16_t>(counts[replacement])+1u);
    }
    city.xbld[*tile]=static_cast<std::uint8_t>(replacement);error.clear();return true;
}
}
