#include "sim/DirtyRedraw.h"
#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include <memory>
#include <utility>
namespace sc2k::sim {
namespace {
std::int32_t Signed(std::uint32_t value)
{
    return value<=0x7fffffffu?static_cast<std::int32_t>(value):-1-static_cast<std::int32_t>(0xffffffffu-value);
}
}
bool UpdateDirtyRedraw(CityModel& city,SimulationState& state,Random& random,
    DirtyRedrawRuntime& runtime,const DirtyRedrawEnvironment& environment,
    const NeighbourNameRecords& names,const EntitySpriteTables& tables,
    const std::vector<MarkerSpriteMetrics>& metrics,DirtyRedrawEffects& effects,std::string& error)
{
    DirtyRedrawEffects output;auto nextRuntime=runtime;
    output.undergroundFill=environment.activeView.underground!=0;output.rotation=state.controls.rotation;
    auto view=environment.view;view.underground=environment.activeView.underground;
    output.selection=SelectDirtyRedrawPath({view,runtime.dirty,environment.viewClip,
        environment.client,environment.mainReceiver});
    const auto& selection=output.selection;
    nextRuntime.dirty=selection.expandedDirty;
    if(selection.traversalClip)nextRuntime.traversalClip=*selection.traversalClip;
    if(selection.rasterClip)nextRuntime.rasterClip=*selection.rasterClip;
    const auto event=[&](DirtyRedrawEventKind kind){output.events.push_back({kind,{}});};
    if(selection.initializeRequested)event(DirtyRedrawEventKind::InitializationRequested);
    if(selection.stage==DirtyRedrawStage::ClipRejected||selection.stage==DirtyRedrawStage::Draw){
        event(DirtyRedrawEventKind::AcquireBuffer);nextRuntime.bufferBound=true;
    }
    std::unique_ptr<CityModel> candidate;auto labels=state.labels;Random next(random.State());
    if(selection.stage==DirtyRedrawStage::Draw){
        event(DirtyRedrawEventKind::PrepareRaster);event(DirtyRedrawEventKind::AcquireDC);
        event(DirtyRedrawEventKind::Fill);event(DirtyRedrawEventKind::ReleaseDC);
        candidate=std::make_unique<CityModel>(city);
        if(selection.path!=ViewRenderPath::Statistics){
            SurfaceSpriteEnvironment draw;draw.entity=environment.activeView;
            draw.clip=nextRuntime.traversalClip;draw.labelsEnabled=environment.labelsEnabled;
            draw.rotation=state.controls.rotation;draw.neighbourNames=names;
            if(selection.path==ViewRenderPath::Underground){
                if(!UpdateUndergroundSprites(*candidate,next,draw,tables,metrics,nextRuntime.shadowMode,nextRuntime.dirty,output.overlay,error,&labels))return false;
            }else{
                draw.surfaceZoom=selection.path==ViewRenderPath::SurfaceSmall?0u:selection.path==ViewRenderPath::SurfaceMedium?1u:2u;
                if(!UpdateSurfaceSprites(*candidate,next,draw,tables,metrics,nextRuntime.shadowMode,nextRuntime.dirty,output.overlay,error,&labels))return false;
            }
            nextRuntime.traversalClip=output.overlay.traversalClip;
        }else{
            const auto raw=static_cast<std::uint16_t>((std::uint32_t{2}<<(environment.activeView.view.zoom&31))*4u);
            const auto amount=static_cast<std::uint32_t>(raw<32768?int(raw):int(raw)-65536);
            nextRuntime.traversalClip.left=Signed(static_cast<std::uint32_t>(nextRuntime.traversalClip.left)-amount);
            nextRuntime.traversalClip.bottom=Signed(static_cast<std::uint32_t>(nextRuntime.traversalClip.bottom)+amount);
        }
        event(DirtyRedrawEventKind::Draw);event(DirtyRedrawEventKind::Cleanup);
        nextRuntime.rasterClip={};
        event(DirtyRedrawEventKind::ReleaseBuffer);nextRuntime.bufferBound=false;
        output.events.push_back({DirtyRedrawEventKind::Invalidate,environment.mainReceiver?
            std::optional<MarkerRectangle>{}:std::optional<MarkerRectangle>{nextRuntime.dirty}});
        nextRuntime.redrawWord=0;
    }else if(selection.stage==DirtyRedrawStage::ClipRejected){
        event(DirtyRedrawEventKind::ReleaseBuffer);
    }
    if(selection.stage==DirtyRedrawStage::ClipRejected||selection.stage==DirtyRedrawStage::Draw){
        nextRuntime.dirty.top=-1000;nextRuntime.diagonalBounds={1000,1000,0,0};
    }
    if(candidate)city.xtxt=std::move(candidate->xtxt);
    state.labels=std::move(labels);random=next;runtime=nextRuntime;effects=std::move(output);error.clear();return true;
}
}
