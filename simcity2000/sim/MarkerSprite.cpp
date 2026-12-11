#include "sim/MarkerSprite.h"
#include "sim/CityModel.h"
#include "sim/Random.h"
#include <algorithm>
namespace sc2k::sim {
namespace {
std::int16_t Word(int value)
{
    const auto raw=static_cast<std::uint16_t>(value);
    return static_cast<std::int16_t>(raw<32768?int(raw):int(raw)-65536);
}
bool Empty(const MarkerRectangle& r){return r.left>=r.right||r.top>=r.bottom;}
MarkerRectangle Union(const MarkerRectangle& a,const MarkerRectangle& b)
{
    if(Empty(a))return Empty(b)?MarkerRectangle{}:b;
    if(Empty(b))return a;
    return {std::min(a.left,b.left),std::min(a.top,b.top),std::max(a.right,b.right),std::max(a.bottom,b.bottom)};
}
}
bool UpdateMarkerSprite(const CityModel& city,Random& random,int x,int y,std::uint8_t marker,
    const MarkerSpriteEnvironment& environment,const std::vector<MarkerSpriteMetrics>& metrics,
    MarkerRectangle& dirty,MarkerSpriteEffects& effects,std::string& error)
{
    if(x<0||x>=128||y<0||y>=128||environment.zoom>2||marker<0xfb){error="Marker sprite requires valid coordinates, zoom0..2 and markerFB..FF";return false;}
    const auto index=static_cast<unsigned>(x*128+y);const bool water=(city.xbit[index]&4)!=0;
    MarkerSpriteEffects output;
    if(water&&marker>0xfc){effects=output;error.clear();return true;}
    Random next(random.State());const auto draw=[&](){++output.crtDraws;return next.Crt();};
    const int zoom=static_cast<int>(environment.zoom),stepX=4<<zoom,stepY=2<<zoom;
    const int height=water?(city.altm[index]&0x3e0)>>5:city.altm[index]&31;
    const auto baseX=Word((x-y)*stepX+environment.originX);
    const auto baseY=Word((x+y)*stepY-height*(3<<zoom)+environment.originY);
    unsigned sprite=environment.zoom*500;
    if(marker==0xfb)sprite+=0x1f0;
    else if(marker==0xfc)sprite+=0x1ec;
    else if(marker<0xff)sprite+=0x1ed+(draw()&1);
    else sprite+=0x18c+(draw()&3);
    if(sprite>=metrics.size()||!metrics[sprite].present){error="Marker sprite dimensions are unavailable";return false;}
    const auto& dimensions=metrics[sprite];const auto pixelX=Word(baseX-(dimensions.width>>1)+stepX),pixelY=Word(baseY-dimensions.height);
    output.draw=MarkerSpriteRequest{static_cast<std::uint16_t>(sprite),pixelX,pixelY,(draw()&1)!=0};
    const MarkerRectangle rectangle{pixelX,pixelY,pixelX+static_cast<int>(dimensions.width),pixelY+static_cast<int>(dimensions.height)};
    dirty=Union(rectangle,dirty);random=next;effects=output;error.clear();return true;
}
}
