#include "sim/Phase23.h"
#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include <limits>
#include <memory>
#include <utility>
namespace sc2k::sim {
bool UpdatePhase23(CityModel& city,SimulationState& state,Random& random,
    Phase23Runtime& runtime,const Phase23Environment& environment,
    const NeighbourNameRecords& names,const EntitySpriteTables& tables,
    const std::vector<MarkerSpriteMetrics>& metrics,Phase23Effects& effects,std::string& error)
{
    if(environment.views.size()>std::numeric_limits<std::uint32_t>::max()){
        error="Phase23 document has too many registered views";return false;
    }
    auto candidate=std::make_unique<CityModel>(city);auto labels=state.labels;
    Random next(random.State());auto nextRuntime=runtime;Phase23Effects output;
    if(environment.documentUpdatesBlocked==0){
        for(std::size_t i=0;i<environment.views.size();++i){
            const auto& view=environment.views[i];
            const auto index=static_cast<std::uint32_t>(output.views.size());
            Phase23ViewEffects frame;frame.viewIndex=static_cast<std::uint32_t>(i);
            frame.selection=SelectViewRenderPath({view.hasBackingStore,view.hasBitmap,view.initializeSucceeded,
                view.iconic,environment.statisticsEnabled,environment.statisticsMode,
                environment.activeView.underground,view.zoom});
            if(frame.selection.initializeRequested)output.events.push_back({Phase23EventKind::InitializationRequested,index});
            if(frame.selection.path!=ViewRenderPath::None){
                if(frame.selection.path!=ViewRenderPath::Statistics){
                    SurfaceSpriteEnvironment draw;
                    draw.entity=environment.activeView;draw.clip=view.clip;draw.labelsEnabled=environment.labelsEnabled;
                    draw.rotation=state.controls.rotation;draw.neighbourNames=names;
                    if(frame.selection.path==ViewRenderPath::Underground){
                        if(!UpdateUndergroundSprites(*candidate,next,draw,tables,metrics,nextRuntime.shadowMode,nextRuntime.dirty,frame.overlay,error,&labels))return false;
                    }else{
                        draw.surfaceZoom=frame.selection.path==ViewRenderPath::SurfaceSmall?0u:
                            frame.selection.path==ViewRenderPath::SurfaceMedium?1u:2u;
                        if(!UpdateSurfaceSprites(*candidate,next,draw,tables,metrics,nextRuntime.shadowMode,nextRuntime.dirty,frame.overlay,error,&labels))return false;
                    }
                }
                output.events.push_back({Phase23EventKind::DrawView,index});
                output.events.push_back({Phase23EventKind::RefreshPanel,0xf6});
            }
            output.events.push_back({Phase23EventKind::PresentView,index});
            output.views.push_back(std::move(frame));
        }
    }
    for(unsigned selector:{0x80u,0xa0u,0x98u})output.events.push_back({Phase23EventKind::RefreshPanel,selector});
    city.xtxt=std::move(candidate->xtxt);state.labels=std::move(labels);random=next;runtime=nextRuntime;
    effects=std::move(output);error.clear();return true;
}
}
