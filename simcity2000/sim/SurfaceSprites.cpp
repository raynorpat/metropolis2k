#include "sim/SurfaceSprites.h"
#include "sim/ViewportTraversal.h"
#include "sim/CityModel.h"
#include "sim/Random.h"
#include <memory>
#include <utility>
namespace sc2k::sim {
bool UpdateSurfaceSprites(CityModel& city,Random& random,const SurfaceSpriteEnvironment& environment,
    const EntitySpriteTables& tables,const std::vector<MarkerSpriteMetrics>& metrics,
    std::uint32_t& shadowMode,MarkerRectangle& dirty,SurfaceSpriteEffects& effects,std::string& error)
{
    if(environment.entity.underground!=0||environment.labelsEnabled!=0){error="Surface sprite composition requires surface mode and disabled labels";return false;}
    if(!city.xtxt){error="Surface sprite composition requires retained XTXT";return false;}
    SurfaceTraversal walk;
    if(!BuildSurfaceTraversal(environment.entity.view,environment.clip,walk,error))return false;
    auto candidate=std::make_unique<CityModel>(city);Random next(random.State());
    auto shadow=shadowMode;auto rectangle=dirty;SurfaceSpriteEffects output;
    for(const auto& visit:walk.visits){
        SurfaceTilePrefix prefix;
        if(!EvaluateSurfaceTilePrefix(*candidate,environment.entity.view.zoom,visit,walk.clip,metrics,prefix,error))return false;
        if(!prefix.reachedBody)continue;
        const auto marker=(*candidate->xtxt)[static_cast<unsigned>(visit.x)*128+visit.y];
        if(marker>=0xc9&&marker<=0xf0){
            EntitySpriteEffects entity;
            if(!UpdateEntitySprite(*candidate,next,visit.x,visit.y,marker-0xc9,environment.entity,tables,metrics,shadow,entity,error))return false;
            output.crtDraws+=entity.crtDraws;output.feedbackDraws+=entity.feedbackDraws;
            output.requests.insert(output.requests.end(),entity.requests.begin(),entity.requests.begin()+entity.count);
        }else if(marker>=0xfb){
            MarkerSpriteEffects special;
            if(!UpdateMarkerSprite(*candidate,next,visit.x,visit.y,marker,environment.entity.view,metrics,rectangle,special,error))return false;
            output.crtDraws+=special.crtDraws;
            if(special.draw){const auto& r=*special.draw;output.requests.push_back({EntitySpriteKind::Sprite,r.sprite,r.x,r.y,static_cast<std::uint16_t>(r.flip)});}
        }
    }
    city.xtxt=std::move(candidate->xtxt);random=next;shadowMode=shadow;dirty=rectangle;
    effects=std::move(output);error.clear();return true;
}
}
