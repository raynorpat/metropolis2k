#pragma once
#include "sim/SurfaceSprites.h"
#include "sim/ViewSelection.h"
namespace sc2k::sim {
class SimulationState;
struct DirtyRedrawEnvironment
{
    ViewRenderInputs view; // Underground is supplied once by activeView below.
    MarkerRectangle viewClip,client;
    bool mainReceiver=false; // Original receiver004B3818: clip aliases dirty, invalidate whole window.
    EntitySpriteEnvironment activeView;
    std::uint32_t labelsEnabled=0;
};
struct DirtyRedrawRuntime
{
    MarkerRectangle dirty,traversalClip,rasterClip;
    std::uint32_t shadowMode=0;
    std::uint16_t redrawWord=0; // Original004D2690; cleared only after successful draw.
    std::array<std::uint16_t,4> diagonalBounds{}; // 004B3A00,004B3C24,004B2DE4,004B3420.
    bool bufferBound=false; // Presence of opaque004CF650 binding, never a host pointer.
};
enum class DirtyRedrawEventKind : std::uint8_t {
    // InitializationRequested observes the supplied outcome, as in Phase23;
    // the resource owner must not perform initialization a second time.
    InitializationRequested,AcquireBuffer,PrepareRaster,AcquireDC,Fill,ReleaseDC,
    Draw,Cleanup,ReleaseBuffer,Invalidate
};
struct DirtyRedrawEvent
{
    DirtyRedrawEventKind kind=DirtyRedrawEventKind::Draw;
    std::optional<MarkerRectangle> rectangle; // Invalidate: absent means entire window, erase=true.
};
struct DirtyRedrawEffects
{
    DirtyRedrawSelection selection;
    bool undergroundFill=false; // Brush choice is independent of Statistics selection.
    std::uint16_t rotation=0; // Palette selector snapshot for the adapter.
    SurfaceSpriteEffects overlay;
    std::vector<DirtyRedrawEvent> events;
};
// Numeric0042DCFB and ordered graphics intents. Adapters consume the selection's
// traversal/raster clips and overlay without invoking numeric helpers again.
// ReleaseBuffer clears the binding only on Draw; clip rejection retains it.
// Cleanup clears raster scratch; Fill uses traversalClip, not rasterClip.
// No UpdateWindow or minimap callback occurs here. This does not execute the
// surrounding removal animation/timer loop. All owned model/state/RNG/runtime/
// effects publish atomically, including initialization failure as a normal result.
bool UpdateDirtyRedraw(CityModel& city,SimulationState& state,Random& random,
    DirtyRedrawRuntime& runtime,const DirtyRedrawEnvironment& environment,
    const NeighbourNameRecords& names,const EntitySpriteTables& tables,
    const std::vector<MarkerSpriteMetrics>& metrics,DirtyRedrawEffects& effects,std::string& error);
}
