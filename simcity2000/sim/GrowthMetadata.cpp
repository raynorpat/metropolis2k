#include "sim/GrowthMetadata.h"
#include "sim/CityModel.h"
#include "sim/Random.h"
#include "sim/MapLayers.h"
namespace sc2k::sim {
bool UpdateGrowthMetadataTile(CityModel& city,Random& random,
    std::int16_t x,std::int16_t y,std::string& error)
{
    error.clear();const auto index=TileIndex(x,y);if(!index){error="Growth metadata requires owned coordinates";return false;}
    const auto zone=city.xzon[*index],building=city.xbld[*index];if((zone&15)!=0||building<0x1d)return true;
    if(building<0xfb||building>0xfe){error="Growth metadata does not own this maintenance ID";return false;}
    Random next(random.State());next.Feedback(128);const auto noChange=[&](){random=next;return true;};
    if((zone&0xf0)!=0x80)return noChange();
    if(!city.xtxt){error="Growth metadata requires retained XTXT";return false;}
    const auto marker=(*city.xtxt)[*index];if(marker<51||marker>200)return noChange();
    if(!city.xmic){error="Growth metadata requires retained XMIC";return false;}
    auto* record=city.xmic->data()+(marker-51)*8;if(record[0]<0xfb||record[0]>0xfe)return noChange();
    if(!city.xval||!city.xcrm||!city.xplt){error="Growth metadata requires retained XVAL, XCRM and XPLT";return false;}
    const auto coarse=*TileToStatisticsIndex(x,y);int occupancy=12+((*city.xval)[coarse]>>5)-((*city.xcrm)[coarse]>>5)-((*city.xplt)[coarse]>>5);
    if((city.xbit[*index]&0x40)==0)occupancy/=2;if((city.xbit[*index]&0x10)==0)occupancy/=2;
    if(occupancy<0)occupancy=0;if(occupancy>12)occupancy=12;
    record[1]=static_cast<std::uint8_t>(occupancy);random=next;return true;
}
}
