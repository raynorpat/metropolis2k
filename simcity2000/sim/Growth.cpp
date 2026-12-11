#include "sim/Growth.h"
#include "sim/CityModel.h"
#include "sim/MapLayers.h"
#include <array>
namespace sc2k::sim {
bool HasGrowthPowerAccess(const CityModel& city,std::int16_t x,std::int16_t y)
{
    const auto powered=[&](int px,int py){
        const auto index=TileIndex(px,py);
        return index&&(city.xbit[*index]&0x40)!=0;
    };
    return powered(x,y)||(x>=2&&powered(x-1,y))||(y>=2&&powered(x,y-1))||
        (x<127&&powered(x+1,y))||(y<127&&powered(x,y+1));
}
bool HasNearbyGrowthTransport(const CityModel& city,std::int16_t x,std::int16_t y)
{
    //00448BAA writes these pairs in order; the last two use point constructors.
    static constexpr std::array<std::array<int,2>,24> offsets{{
        {0,1},{1,0},{0,-1},{-1,0},{0,2},{2,0},{0,-2},{-2,0},
        {0,3},{3,0},{0,-3},{-3,0},{1,1},{-1,1},{1,-1},{-1,-1},
        {2,1},{-2,1},{2,-1},{-2,-1},{1,2},{-1,2},{1,-2},{-1,-2}}};
    const auto word=[](int value){
        const auto raw=static_cast<unsigned>(value)&65535u;
        return raw<32768u?int(raw):int(raw)-65536;
    };
    for(const auto& offset:offsets){
        const auto index=TileIndex(word(x+offset[0]),word(y+offset[1]));
        if(!index)continue;
        const auto id=city.xbld[*index];
        if((id>=0x1d&&id<=0x2b)||(id>=0x3f&&id<=0x46)||id==0x4b||id==0x4c||
           (id>=0x5d&&id<=0x60)||id==0xec||id==0xed||id==0xe9)return true;
    }
    return false;
}
}
