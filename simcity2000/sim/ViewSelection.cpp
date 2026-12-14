#include "sim/ViewSelection.h"
#include <algorithm>
namespace sc2k::sim {
namespace {
std::int32_t Signed(std::uint32_t value)
{
    return value<=0x7fffffffu?static_cast<std::int32_t>(value):-1-static_cast<std::int32_t>(0xffffffffu-value);
}
bool HasArea(const MarkerRectangle& r){return r.left<r.right&&r.top<r.bottom;}
MarkerRectangle Intersect(const MarkerRectangle& a,const MarkerRectangle& b)
{
    MarkerRectangle r{std::max(a.left,b.left),std::max(a.top,b.top),std::min(a.right,b.right),std::min(a.bottom,b.bottom)};
    return HasArea(r)?r:MarkerRectangle{};
}
}
ViewRenderSelection SelectViewRenderPath(const ViewRenderInputs& inputs)
{
    ViewRenderSelection selected;
    selected.initializeRequested=!inputs.hasBackingStore||!inputs.hasBitmap;
    if(selected.initializeRequested&&!inputs.initializeSucceeded)return selected;
    if(inputs.iconic==0&&inputs.statisticsEnabled!=0&&inputs.statisticsMode!=0)
        selected.path=ViewRenderPath::Statistics;
    else if(inputs.underground!=0)selected.path=ViewRenderPath::Underground;
    else if(inputs.zoom==0)selected.path=ViewRenderPath::SurfaceSmall;
    else if(inputs.zoom==1)selected.path=ViewRenderPath::SurfaceMedium;
    else selected.path=ViewRenderPath::SurfaceLarge;
    return selected;
}
DirtyRedrawSelection SelectDirtyRedrawPath(const DirtyRedrawInputs& inputs)
{
    DirtyRedrawSelection selected;selected.expandedDirty=inputs.dirty;
    if(inputs.dirty.top==-1000)return selected;
    const auto shift=static_cast<std::uint16_t>(inputs.view.zoom)&31;
    const auto amount=std::uint32_t{20}<<shift;
    selected.expandedDirty.left=Signed(static_cast<std::uint32_t>(inputs.dirty.left)-amount);
    selected.expandedDirty.bottom=Signed(static_cast<std::uint32_t>(inputs.dirty.bottom)+amount);
    selected.traversalClip=Intersect(inputs.dirtyAliasesViewClip?selected.expandedDirty:inputs.viewClip,selected.expandedDirty);
    const auto view=SelectViewRenderPath(inputs.view);selected.initializeRequested=view.initializeRequested;
    if(view.path==ViewRenderPath::None){selected.stage=DirtyRedrawStage::ResourcesUnavailable;return selected;}
    if(HasArea(*selected.traversalClip)){
        selected.rasterClip=Intersect(*selected.traversalClip,inputs.client);
        if(!HasArea(*selected.rasterClip)){selected.stage=DirtyRedrawStage::ClipRejected;return selected;}
    }else selected.rasterClip=inputs.client;
    if(selected.rasterClip->top>1)--selected.rasterClip->top;
    selected.path=view.path;selected.stage=DirtyRedrawStage::Draw;return selected;
}
}
