#include "sim/DirtyRegion.h"
#include "sim/DirtyRedraw.h"
#include "sim/CityModel.h"
#include <algorithm>
namespace sc2k::sim {
namespace {
int Word(std::uint16_t value){return value<32768?int(value):int(value)-65536;}
int Narrow(int value){return Word(static_cast<std::uint16_t>(value));}
std::int32_t Difference(std::int32_t a,std::int32_t b)
{
    const auto raw=static_cast<std::uint32_t>(a)-static_cast<std::uint32_t>(b);
    return raw<=0x7fffffffu?static_cast<std::int32_t>(raw):-1-static_cast<std::int32_t>(0xffffffffu-raw);
}
bool HasArea(const MarkerRectangle& r){return r.left<r.right&&r.top<r.bottom;}
MarkerRectangle Union(const MarkerRectangle& a,const MarkerRectangle& b)
{
    if(!HasArea(a))return HasArea(b)?b:MarkerRectangle{};
    if(!HasArea(b))return a;
    return {std::min(a.left,b.left),std::min(a.top,b.top),std::max(a.right,b.right),std::max(a.bottom,b.bottom)};
}
}
bool UpdateEntityDirtyRegion(const CityModel& city,int slot,DirtyRedrawRuntime& runtime,
    const EntityDirtyEnvironment& environment,const EntityDirtyTables& tables,
    EntityDirtyEffects& effects,std::string& error)
{
    if(slot<0||slot>=40||!city.xthg){error="Entity dirty region requires retained XTHG slot0..39";return false;}
    const auto* record=city.xthg->data()+slot*12;const auto kind=record[0];
    const auto noEffect=[&](){effects={};error.clear();return true;};
    if(kind==0)return noEffect();
    if(kind>=tables.minimumZoom.size()){error="Entity dirty region type is outside0..16";return false;}
    if(environment.zoom<tables.minimumZoom[kind]||record[3]>=128||record[4]>=128)return noEffect();
    if(environment.zoom<0||environment.zoom>3){error="Entity dirty geometry requires zoom0..3";return false;}
    const int zoom=environment.zoom,x=record[3],y=record[4],length=record[5];
    const auto index=static_cast<unsigned>(x*128+y);const auto altitude=city.altm[index];
    const int height=(city.xbit[index]&4)!=0?(altitude&0x3e0)>>5:altitude&31;
    const int stepX=4<<zoom,baseX=Narrow((x-y)*stepX+environment.originX);
    const int baseY=Narrow((x+y)*(2<<zoom)+environment.originY-height*(3<<zoom));
    int upper=(tables.upper[kind]*4)<<zoom;
    if(kind==5)upper=(length*4+24)<<zoom;
    if(kind==6)upper=(length*4)<<zoom;
    const int lower=(tables.lower[kind]*4)<<zoom,half=(tables.halfWidth[kind]*4)<<zoom;
    MarkerRectangle rectangle{baseX-half+stepX,baseY-upper,baseX+half+stepX,baseY+lower};
    const int widths[]={8,16,32,32};const auto& clip=environment.clip;
    if(widths[zoom]>Difference(clip.right,rectangle.left)||widths[zoom]>Difference(rectangle.right,clip.left)||
       clip.top>rectangle.bottom||rectangle.top>clip.bottom||clip.left>rectangle.right||rectangle.left>clip.right)return noEffect();
    auto candidate=runtime;auto& bounds=candidate.diagonalBounds;
    const int diagonal=x-y+127,sum=x+y;
    const auto minimum=[&](unsigned i,int value){if(value<Word(bounds[i]))bounds[i]=static_cast<std::uint16_t>(value);};
    const auto maximum=[&](unsigned i,int value){if(Word(bounds[i])<value)bounds[i]=static_cast<std::uint16_t>(value);};
    minimum(0,diagonal-tables.halfWidth[kind]);minimum(1,sum-tables.upper[kind]);
    maximum(2,diagonal+tables.halfWidth[kind]);maximum(3,sum+tables.lower[kind]);
    if(kind==5||kind==6)bounds[1]=static_cast<std::uint16_t>(bounds[1]-length);
    if(kind==3)rectangle.bottom+=widths[zoom]*2;
    candidate.dirty=runtime.dirty.top==-1000?rectangle:Union(runtime.dirty,rectangle);
    runtime=candidate;effects={environment.automaticInvalidate!=0};error.clear();return true;
}
}
