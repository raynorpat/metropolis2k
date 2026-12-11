#include "sim/UndergroundEdits.h"
#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include "sim/MapLayers.h"
namespace sc2k::sim {
namespace {
bool Counted(int value)
{
    return (value>0&&value<16)||value==31||value==32||value==34||value==35;
}
}
bool ReplaceUndergroundTile(CityModel& city,SimulationState& state,std::int16_t x,
    std::int16_t y,std::int16_t replacement,std::string& error)
{
    const auto index=TileIndex(x,y);
    if(!index){error="Underground replacement requires owned coordinates0..127";return false;}
    if(!city.xund){error="Underground replacement requires retained XUND";return false;}
    auto count=state.support.native004B301C;
    if((city.xzon[*index]&15)!=7){
        if(Counted((*city.xund)[*index]))count=static_cast<std::uint16_t>(count-1u);
        if(Counted(replacement))count=static_cast<std::uint16_t>(count+1u);
    }
    (*city.xund)[*index]=static_cast<std::uint8_t>(replacement);
    state.support.native004B301C=count;error.clear();return true;
}
}
