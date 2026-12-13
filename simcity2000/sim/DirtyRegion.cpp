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
    const EntityDirtyEnvironment& environment,const EntityDirtyTables* supplied,
    EntityDirtyEffects& effects,std::string& error)
{
    // DEMOCITY saves MISC1040 as -1. There is no associated entity to
    // invalidate during a full editor repaint. Keep tick validation strict.
    if (slot==0xffff && environment.editorFullRedraw) {effects={};error.clear();return true;}
    if(slot<0||slot>=40||!city.xthg){error="Entity dirty region requires retained XTHG slot0..39";return false;}
    const auto* record=city.xthg->data()+slot*12;const auto kind=record[0];
    const auto noEffect=[&](){effects={};error.clear();return true;};
    if(kind==0)return noEffect();
    if(!supplied){error="Entity dirty geometry requires entity rules";return false;}
    const auto& tables=*supplied;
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
    const int widths[]={8,16,32,32};const auto& clip=environment.dirtyAliasesClip?runtime.dirty:environment.clip;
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
bool UpdateEntityDirtyRegion(const CityModel& city,int slot,DirtyRedrawRuntime& runtime,
    const EntityDirtyEnvironment& environment,const EntityDirtyTables& tables,
    EntityDirtyEffects& effects,std::string& error)
{
    return UpdateEntityDirtyRegion(city,slot,runtime,environment,&tables,effects,error);
}
bool UpdateTileDirtyRegion(const CityModel& city,std::int16_t x,std::int16_t y,
    DirtyRedrawRuntime& runtime,const TileDirtyEnvironment& environment,
    const TileDirtyTables& tables,const EntityDirtyTables* entities,
    const std::vector<MarkerSpriteMetrics>& metrics,TileDirtyEffects& effects,std::string& error)
{
    if(x<0||x>=128||y<0||y>=128){effects={};error.clear();return true;}
    const auto& view=environment.view;
    if(view.zoom<0||view.zoom>2){error="Tile dirty geometry requires zoom0..2";return false;}
    const auto index=static_cast<unsigned>(x*128+y),terrain=static_cast<unsigned>(city.xter[index]);
    if(terrain>=tables.surface.size()){error="Tile dirty terrain is outside0..71";return false;}
    auto candidate=runtime;auto& bounds=candidate.diagonalBounds;
    const int diagonal=x-y+127,sum=x+y;
    if(diagonal<Word(bounds[0]))bounds[0]=static_cast<std::uint16_t>(diagonal);
    if(sum<Word(bounds[1]))bounds[1]=static_cast<std::uint16_t>(sum);
    if(Word(bounds[2])<diagonal)bounds[2]=static_cast<std::uint16_t>(diagonal);
    if(Word(bounds[3])<sum)bounds[3]=static_cast<std::uint16_t>(sum);
    const int zoom=view.zoom,stepY=2<<zoom,stepX=4<<zoom,heightStep=3<<zoom,offset=500*zoom;
    const int baseX=Narrow((x-y)*stepX+view.originX),baseY=Narrow((x+y)*stepY+view.originY);
    const auto altitude=city.altm[index];const int ground=altitude&31,water=(altitude&0x3e0)>>5;
    const auto metric=[&](int sprite,const MarkerSpriteMetrics*& output){
        if(sprite<0||static_cast<std::size_t>(sprite)>=metrics.size()||!metrics[sprite].present){error="Tile dirty sprite metric is unavailable";return false;}
        output=&metrics[sprite];return true;
    };
    int vertical=heightStep,bottom=0;const MarkerSpriteMetrics* dimensions=nullptr;
    if(environment.underground==0){
        vertical=Narrow(baseY-(terrain<16?ground:water)*heightStep);bottom=vertical;
    }else{
        bottom=baseY-ground*heightStep;
        if((altitude&0x7c00)!=0){vertical=Narrow(baseY-heightStep*((altitude&0x7c00)>>10));bottom=std::max(bottom,vertical);}
        if(!city.xund){error="Underground tile dirty geometry requires retained XUND";return false;}
        const auto pipe=(*city.xund)[index];
        if(pipe!=0){if(!metric(pipe,dimensions))return false;vertical=Narrow(baseY-dimensions->height);bottom=std::max(bottom,vertical);}
    }
    const auto& terrainRules=environment.underground==0?tables.surface:tables.underground;
    if(!metric(Narrow(terrainRules[terrain]+offset),dimensions))return false;
    MarkerRectangle rectangle{baseX,vertical-static_cast<int>(dimensions->height),baseX+stepX*2,bottom};
    const auto building=city.xbld[index];
    if(building!=0){
        if((building>=0x51&&building<=0x5c)||building==0x6a||building==0x6b)vertical=Narrow(vertical+(ground-water)*heightStep);
        if(building<0x61){
            if(!metric(Narrow(building+offset),dimensions))return false;
            rectangle.top=std::min(rectangle.top,Narrow(vertical-dimensions->height));
        }else{
            if(environment.rotation>=tables.corners.size()){error="Tile dirty corner rotation is outside0..3";return false;}
            if((tables.corners[environment.rotation]&city.xzon[index]&0xf0)!=0){
                if(!metric(Narrow(building+offset),dimensions))return false;
                const int spriteY=Narrow(vertical-stepY+(dimensions->width>>2));
                rectangle.bottom=std::max(rectangle.bottom,spriteY);
                rectangle.top=std::min(rectangle.top,Narrow(spriteY-dimensions->height));
                rectangle.right=std::max(rectangle.right,Narrow(baseX+dimensions->width));
            }
        }
    }
    if(!city.xtxt){error="Tile dirty geometry requires retained XTXT";return false;}
    const auto marker=(*city.xtxt)[index];
    if(marker!=0&&marker<51&&environment.labelsEnabled!=0)rectangle.top-=20;
    TileDirtyEffects output;const auto& clip=view.dirtyAliasesClip?runtime.dirty:view.clip;const int width=8<<zoom;
    if(width<=Difference(clip.right,rectangle.left)&&width<=Difference(rectangle.right,clip.left)&&
       clip.top<=rectangle.bottom&&rectangle.top<=clip.bottom&&clip.left<=rectangle.right&&rectangle.left<=clip.right){
        candidate.dirty=runtime.dirty.top==-1000?rectangle:Union(runtime.dirty,rectangle);
        if(marker>200){
            EntityDirtyEffects entity;
            if(!UpdateEntityDirtyRegion(city,marker-201,candidate,view,entities,entity,error))return false;
            output.activeInvalidations+=entity.invalidateActive?1u:0u;
        }
        if(view.automaticInvalidate!=0)++output.activeInvalidations;
    }
    runtime=candidate;effects=output;error.clear();return true;
}
bool UpdateTileDirtyRegion(const CityModel& city,std::int16_t x,std::int16_t y,
    DirtyRedrawRuntime& runtime,const TileDirtyEnvironment& environment,
    const TileDirtyTables& tables,const EntityDirtyTables& entities,
    const std::vector<MarkerSpriteMetrics>& metrics,TileDirtyEffects& effects,std::string& error)
{
    return UpdateTileDirtyRegion(city,x,y,runtime,environment,tables,&entities,metrics,effects,error);
}
}
