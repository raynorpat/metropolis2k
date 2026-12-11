#include "sim/ViewSelection.h"
namespace sc2k::sim {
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
}
