#include "sim/SurfaceSprites.h"
#include "sim/ViewportTraversal.h"
#include "sim/CityModel.h"
#include "sim/Random.h"
#include <memory>
#include <utility>
namespace sc2k::sim {
namespace {
std::int16_t Word(int value)
{
    const auto raw=static_cast<std::uint16_t>(value);
    return static_cast<std::int16_t>(raw<32768?int(raw):int(raw)-65536);
}
bool UpdateSprites(CityModel& city,Random& random,const SurfaceSpriteEnvironment& environment,
    const EntitySpriteTables& tables,const std::vector<MarkerSpriteMetrics>& metrics,
    std::uint32_t& shadowMode,MarkerRectangle& dirty,SurfaceSpriteEffects& effects,std::string& error,
    MapLabelRecords* labels)
{
    if(!city.xtxt){error="Sprite composition requires retained XTXT";return false;}
    const bool underground=environment.entity.underground!=0;
    SurfaceTraversal walk;
    auto traversalView=environment.entity.view;
    if(!underground&&environment.surfaceZoom)traversalView.zoom=*environment.surfaceZoom;
    if(!(underground?BuildUndergroundTraversal(traversalView,environment.clip,walk,error):BuildSurfaceTraversal(traversalView,environment.clip,walk,error)))return false;
    auto candidate=std::make_unique<CityModel>(city);Random next(random.State());
    std::unique_ptr<MapLabelRecords> nextLabels;
    const MapLabelEnvironment labelEnvironment{environment.labelsEnabled,environment.rotation,environment.neighbourNames};
    auto shadow=shadowMode;auto rectangle=dirty;SurfaceSpriteEffects output;output.traversalClip=walk.clip;
    for(const auto& visit:walk.visits){
        if(underground){
            const int zoom=static_cast<int>(environment.entity.view.zoom);
            const auto index=static_cast<unsigned>(visit.x)*128+visit.y;
            const auto baseY=Word(visit.screenY-(candidate->altm[index]&31)*(3<<zoom));
            if(static_cast<int>(baseY)+(4<<zoom)<walk.clip.top||walk.clip.bottom<baseY)continue;
        }else{
            SurfaceTilePrefix prefix;
            if(!EvaluateSurfaceTilePrefix(*candidate,traversalView.zoom,visit,walk.clip,metrics,prefix,error))return false;
            if(!prefix.reachedBody)continue;
        }
        const auto marker=(*candidate->xtxt)[static_cast<unsigned>(visit.x)*128+visit.y];
        if(marker>=0xc9&&marker<=0xf0){
            EntitySpriteEffects entity;
            if(!UpdateEntitySprite(*candidate,next,visit.x,visit.y,marker-0xc9,environment.entity,tables,metrics,shadow,entity,error))return false;
            output.crtDraws+=entity.crtDraws;output.feedbackDraws+=entity.feedbackDraws;
            const auto first=static_cast<std::uint32_t>(output.requests.size());
            output.requests.insert(output.requests.end(),entity.requests.begin(),entity.requests.begin()+entity.count);
            for(unsigned i=0;i<entity.count;++i)output.order.push_back({OverlayRequestKind::Sprite,first+i});
        }else if(marker>=0xfb){
            MarkerSpriteEffects special;
            if(!UpdateMarkerSprite(*candidate,next,visit.x,visit.y,marker,environment.entity.view,metrics,rectangle,special,error))return false;
            output.crtDraws+=special.crtDraws;
            if(special.draw){const auto& r=*special.draw;const auto index=static_cast<std::uint32_t>(output.requests.size());
                output.requests.push_back({EntitySpriteKind::Sprite,r.sprite,r.x,r.y,static_cast<std::uint16_t>(r.flip)});output.order.push_back({OverlayRequestKind::Sprite,index});}
        }else if(environment.labelsEnabled!=0&&marker!=0&&(marker<51||marker==250)){
            if(!labels){error="Reached map label requires a normalized label owner";return false;}
            if(!nextLabels)nextLabels=std::make_unique<MapLabelRecords>(*labels);
            MapLabelEffects label;
            if(!PrepareMapLabel(*nextLabels,visit.x,visit.y,marker,labelEnvironment,label,error))return false;
            if(label.draw){const auto index=static_cast<std::uint32_t>(output.labels.size());
                output.labels.push_back({visit.x,visit.y,marker,*label.draw});output.order.push_back({OverlayRequestKind::Label,index});}
        }
    }
    city.xtxt=std::move(candidate->xtxt);random=next;shadowMode=shadow;dirty=rectangle;
    if(nextLabels)*labels=std::move(*nextLabels);
    effects=std::move(output);error.clear();return true;
}
}
bool UpdateSurfaceSprites(CityModel& city,Random& random,const SurfaceSpriteEnvironment& environment,
    const EntitySpriteTables& tables,const std::vector<MarkerSpriteMetrics>& metrics,
    std::uint32_t& shadowMode,MarkerRectangle& dirty,SurfaceSpriteEffects& effects,std::string& error,
    MapLabelRecords* labels)
{
    if(environment.entity.underground!=0){error="Surface sprite composition requires surface mode";return false;}
    return UpdateSprites(city,random,environment,tables,metrics,shadowMode,dirty,effects,error,labels);
}
bool UpdateUndergroundSprites(CityModel& city,Random& random,const SurfaceSpriteEnvironment& environment,
    const EntitySpriteTables& tables,const std::vector<MarkerSpriteMetrics>& metrics,
    std::uint32_t& shadowMode,MarkerRectangle& dirty,SurfaceSpriteEffects& effects,std::string& error,
    MapLabelRecords* labels)
{
    if(environment.entity.underground==0){error="Underground sprite composition requires a nonzero underground state";return false;}
    return UpdateSprites(city,random,environment,tables,metrics,shadowMode,dirty,effects,error,labels);
}
}
