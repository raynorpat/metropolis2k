#pragma once
#include "sim/SurfaceSprites.h"
#include "sim/ViewSelection.h"
namespace sc2k::sim {
class SimulationState;
struct Phase23ViewInput
{
    bool hasBackingStore=false,hasBitmap=false,initializeSucceeded=false;
    std::uint32_t iconic=0;
    std::int16_t zoom=0; // Redraw receiver; helpers use the active view below.
    MarkerRectangle clip;
};
struct Phase23Environment
{
    std::uint32_t documentUpdatesBlocked=0;
    std::vector<Phase23ViewInput> views; // Explicit registered-document order.
    EntitySpriteEnvironment activeView; // Global004CE6F4 and shared overlay flags.
    std::uint32_t labelsEnabled=0,statisticsEnabled=0;
    std::int16_t statisticsMode=0;
};
struct Phase23Runtime
{
    std::uint32_t shadowMode=0;
    MarkerRectangle dirty;
};
enum class Phase23EventKind : std::uint8_t {
    InitializationRequested, // Observation of the supplied outcome; do not initialize twice.
    DrawView, // Present frame payload into backing store, clean rendering scratch, invalidate view.
    RefreshPanel, // Raw original selector; adapter applies active/closed gates.
    PresentView // Original UpdateWindow; backing-bitmap paint, no numeric traversal.
};
struct Phase23Event
{
    Phase23EventKind kind=Phase23EventKind::DrawView;
    std::uint32_t value=0; // Index into views below, or panel selector.
};
struct Phase23ViewEffects
{
    std::uint32_t viewIndex=0; // Index into the attempt's supplied registered list.
    ViewRenderSelection selection;
    SurfaceSpriteEffects overlay;
};
struct Phase23Effects
{
    std::vector<Phase23ViewEffects> views;
    std::vector<Phase23Event> events;
};
// Numeric document hint2 update and ordered callback intents. Statistics pixel
// drawing has no simulation/RNG effects; payloads omit terrain and font pixels.
// The renderer must consume intents in order after successful publication,
// without calling numeric helpers again. F6 invalidates the minimap; its later
// paint can change live statistics mode, supplied anew on the next attempt.
// All XTXT, normalized labels, random streams, runtime and effects are atomic.
bool UpdatePhase23(CityModel& city,SimulationState& state,Random& random,
    Phase23Runtime& runtime,const Phase23Environment& environment,
    const NeighbourNameRecords& names,const EntitySpriteTables& tables,
    const std::vector<MarkerSpriteMetrics>& metrics,Phase23Effects& effects,std::string& error);
}
