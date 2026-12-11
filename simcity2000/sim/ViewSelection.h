#pragma once
#include <cstdint>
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
}
