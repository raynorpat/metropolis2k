#pragma once
#include <cstdint>
#include "sim/MarkerSprite.h"
namespace sc2k::sim {
enum class ViewRenderPath : std::uint8_t { None,SurfaceSmall,SurfaceMedium,SurfaceLarge,Underground,Statistics };
struct ViewRenderInputs
{
    bool hasBackingStore=false,hasBitmap=false,initializeSucceeded=false;
    std::uint32_t iconic=0,statisticsEnabled=0;
    std::int16_t statisticsMode=0; // Original004B3004 is a word, not a DWORD.
    std::uint32_t underground=0;
    std::int16_t zoom=0;
};
struct ViewRenderSelection
{
    ViewRenderPath path=ViewRenderPath::None;
    bool initializeRequested=false;
};
// Structural gates in0042D4E5: initialization outcome is supplied by the view
// owner. This function does not initialize resources, execute callbacks, draw
// pixels or consume RNG. None means resource setup failed, not minimized.
// Original default surface branch includes zoom values other than0/1; choosing
// that branch does not validate inputs for the separate numeric draw helper.
ViewRenderSelection SelectViewRenderPath(const ViewRenderInputs& inputs);
enum class DirtyRedrawStage : std::uint8_t { Clean, ResourcesUnavailable, ClipRejected, Draw };
struct DirtyRedrawInputs
{
    ViewRenderInputs view;
    MarkerRectangle dirty,viewClip,client; // Explicit successful GetClientRect snapshot.
    bool dirtyAliasesViewClip=false; // Special receiver004B3818 has clip at004B3948.
};
struct DirtyRedrawSelection
{
    DirtyRedrawStage stage=DirtyRedrawStage::Clean;
    bool initializeRequested=false;
    ViewRenderPath path=ViewRenderPath::None;
    MarkerRectangle expandedDirty;
    std::optional<MarkerRectangle> traversalClip,rasterClip; // Absent means not reached/assigned.
};
// Structural0042DCFB/00429C65 gates only. No model, RNG, resource or raster work.
// Empty dirty/view intersection still reaches preparation with an empty traversal
// rectangle; preparation then uses the client rectangle. Do not skip its numeric
// draw merely because traversalClip is empty. The full wrapper must subsequently
// run the selected numeric helper and its own cleanup/reset in original order.
DirtyRedrawSelection SelectDirtyRedrawPath(const DirtyRedrawInputs& inputs);
}
