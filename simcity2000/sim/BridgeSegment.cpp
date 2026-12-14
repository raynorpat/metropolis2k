#include "sim/BridgeSegment.h"
#include "sim/CityModel.h"
#include "sim/MapLayers.h"

namespace sc2k::sim {
std::optional<std::int16_t> QueryBridgeSegment(const CityModel& city,
    std::int16_t x,std::int16_t y)
{
    const auto root=TileIndex(x,y);
    if(!root)return 0;
    const auto building=city.xbld[*root];
    if(!((building>=0x49&&building<=0x50)||(building>=0x61&&building<=0x6b)))
        return -1;
    if((city.xzon[*root]&0xf0)!=0xf0){
        const auto segment=static_cast<std::int16_t>(int(building)-0x5d);
        if(segment<=12)return segment;
        const auto below=TileIndex(x,int(y)+1);
        return static_cast<std::int16_t>(below&&(city.xbit[*below]&2)!=0?16:15);
    }
    const int dx[]={0,1,1,0},dy[]={0,0,1,1};
    for(unsigned corner=0;corner<4;++corner){
        const auto index=TileIndex(int(x)+dx[corner],int(y)+dy[corner]);
        if(!index)return std::nullopt;
        const auto tile=city.xbld[*index];
        if(tile>=0x4b&&tile<=0x50)return static_cast<std::int16_t>(tile&1);
        if((city.xbit[*index]&4)!=0)return static_cast<std::int16_t>(tile==0x49?13:14);
        if(corner==3){
            if(tile==0x49||tile==0x4a)return static_cast<std::int16_t>((tile&1)+2);
            return -1;
        }
    }
    return -1;
}
}
