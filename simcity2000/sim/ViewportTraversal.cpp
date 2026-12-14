#include "sim/ViewportTraversal.h"
#include "sim/CityModel.h"
#include <utility>
namespace sc2k::sim {
namespace {
std::int16_t Word(int value)
{
    const auto raw=static_cast<std::uint16_t>(value);
    return static_cast<std::int16_t>(raw<32768?int(raw):int(raw)-65536);
}
std::int32_t Add(std::int32_t value,int delta)
{
    const auto raw=static_cast<std::uint32_t>(value)+static_cast<std::uint32_t>(delta);
    return static_cast<std::int32_t>(raw<=0x7fffffffu?static_cast<std::int64_t>(raw):static_cast<std::int64_t>(raw)-0x100000000ll);
}
bool BuildTraversal(const MarkerSpriteEnvironment& view,const MarkerRectangle& clip,
    SurfaceTraversal& output,std::string& error,bool underground)
{
    if(view.zoom>2){error="Viewport traversal requires zoom0..2";return false;}
    SurfaceTraversal next;next.clip=clip;
    const int left[]={-24,-48,-128},bottom[]={16,32,220};
    const int stepX=8<<view.zoom,stepY=2<<view.zoom;
    next.clip.left=Add(clip.left,underground?-(8<<view.zoom):left[view.zoom]);
    if(!underground)next.clip.top=Add(clip.top,-(8<<view.zoom));
    next.clip.bottom=Add(clip.bottom,underground?(8<<view.zoom):bottom[view.zoom]);
    next.diagonalYieldCalls=underground||view.zoom==1?255:0;next.visits.reserve(16384);
    for(int diagonal=0;diagonal<=254;++diagonal){
        const int first=diagonal<128?0:diagonal-127,last=diagonal<128?diagonal:127;
        const auto sy=Word(view.originY+diagonal*stepY);
        for(int x=first;x<=last;++x){const int y=diagonal-x;
            const int sx=view.originX+(x-y)*(stepX/2);
            if(next.clip.left<sx&&sx<next.clip.right)
                next.visits.push_back({Word(sx),sy,static_cast<std::uint8_t>(x),static_cast<std::uint8_t>(y)});
        }
    }
    output=std::move(next);error.clear();return true;
}
}
bool BuildSurfaceTraversal(const MarkerSpriteEnvironment& view,const MarkerRectangle& clip,
    SurfaceTraversal& output,std::string& error)
{
    return BuildTraversal(view,clip,output,error,false);
}
bool BuildUndergroundTraversal(const MarkerSpriteEnvironment& view,const MarkerRectangle& clip,
    SurfaceTraversal& output,std::string& error)
{
    return BuildTraversal(view,clip,output,error,true);
}
bool EvaluateSurfaceTilePrefix(const CityModel& city,unsigned zoom,const SurfaceTileVisit& visit,
    const MarkerRectangle& adjustedClip,const std::vector<MarkerSpriteMetrics>& metrics,
    SurfaceTilePrefix& output,std::string& error)
{
    if(zoom>2||visit.x>=128||visit.y>=128){error="Surface tile prefix requires map coordinates and zoom0..2";return false;}
    SurfaceTilePrefix next;const auto index=static_cast<unsigned>(visit.x)*128+visit.y;
    const int step=3<<zoom,ground=city.altm[index]&31,water=(city.altm[index]&0x3e0)>>5;
    if(visit.x==127||visit.y==127){
        const unsigned sprite=269+zoom*500;
        if(sprite>=metrics.size()||!metrics[sprite].present){error="Surface edge-wall height is unavailable";return false;}
        auto sy=Word(visit.screenY-metrics[sprite].height);
        const auto walls=[&](int count,unsigned id){
            for(int i=0;i<count;++i){
                if(sy<adjustedClip.top)return false;
                if(sy<adjustedClip.bottom)next.walls.push_back({static_cast<std::uint16_t>(id),visit.screenX,sy,false});
                sy=Word(sy-step);
            }
            return true;
        };
        if(!walls(ground,sprite)||((city.xbit[index]&4)!=0&&!walls(water-ground,284+zoom*500))){
            output=std::move(next);error.clear();return true;
        }
    }
    const auto sy=Word(visit.screenY-(city.xter[index]<16?ground:water)*step);
    next.reachedBody=city.xbld[index]>=112||sy>=adjustedClip.top;
    if(next.reachedBody)next.baseY=sy;
    output=std::move(next);error.clear();return true;
}
}
