#include "sim/RemovalRedraw.h"
#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include "removal_redraw_expected.h"
#include <memory>
#include <cstdio>
#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"FAIL removal redraw:%d: %s (%s)\n",__LINE__,#c,error.c_str());return 1;}}while(0)
using namespace sc2k::sim;
bool SameRect(const MarkerRectangle& a,const MarkerRectangle& b)
{return a.left==b.left&&a.top==b.top&&a.right==b.right&&a.bottom==b.bottom;}
bool SameRuntime(const DirtyRedrawRuntime& a,const DirtyRedrawRuntime& b)
{return SameRect(a.dirty,b.dirty)&&SameRect(a.rasterClip,b.rasterClip)&&SameRect(a.traversalClip,b.traversalClip)&&a.diagonalBounds==b.diagonalBounds&&a.redrawWord==b.redrawWord&&a.shadowMode==b.shadowMode&&a.bufferBound==b.bufferBound;}
int main()
{
    auto city=std::make_unique<CityModel>();auto state=std::make_unique<SimulationState>();
    city->xtxt.emplace();Random random({7,11,9});std::string error;
    TileDirtyEnvironment tile;tile.view.clip={-100000,-100000,100000,100000};tile.view.automaticInvalidate=1;
    TileDirtyTables tiles;EntityDirtyTables entities;EntitySpriteTables sprites;NeighbourNameRecords names{};
    std::vector<MarkerSpriteMetrics> metrics(1500,{8,8});DirtyRedrawEnvironment redraw;
    DirtyRedrawRuntime runtime;runtime.dirty={0,-1000,0,0};runtime.diagonalBounds={1000,1000,0,0};
    RemovalRedrawEffects effects;
    // Expected visits come from the executable, including partial map edges.
    // Helper bodies have their own native references; this checks composition.
    for(const auto& trace:removalTraceExpected){
        runtime={};runtime.dirty={0,-1000,0,0};runtime.diagonalBounds={1000,1000,0,0};
        CHECK(UpdateRemovalRedraw(*city,*state,random,runtime,
            {static_cast<std::int16_t>(trace.x),static_cast<std::int16_t>(trace.y),static_cast<std::uint8_t>(trace.size)},
            tile,redraw,tiles,entities,names,sprites,metrics,effects,error));
        CHECK(effects.activeInvalidations==trace.invalidations);
        for(unsigned i=0;i<4;++i)CHECK(runtime.diagonalBounds[i]==trace.bounds[i]);
    }
    // Alias visibility uses the dirty rectangle as it changes. Replay native
    // call coordinates through the independently tested primitive as oracle.
    tile.view.dirtyAliasesClip=true;
    for(const MarkerRectangle initial:{MarkerRectangle{-8,-1000,16,1000},MarkerRectangle{-16,-8,24,32}}){
        runtime={};runtime.dirty=initial;runtime.diagonalBounds={1000,1000,0,0};
        auto expected=runtime;unsigned invalidations=0;
        for(const auto& xy:removalAliasTrace){TileDirtyEffects e;
            CHECK(UpdateTileDirtyRegion(*city,static_cast<std::int16_t>(xy[0]),static_cast<std::int16_t>(xy[1]),expected,tile,tiles,entities,metrics,e,error));
            invalidations+=e.activeInvalidations;
        }
        DirtyRedrawEffects ignored;
        CHECK(UpdateDirtyRedraw(*city,*state,random,expected,redraw,names,sprites,metrics,ignored,error));
        CHECK(UpdateRemovalRedraw(*city,*state,random,runtime,{1,1,4},tile,redraw,tiles,entities,names,sprites,metrics,effects,error));
        CHECK(SameRuntime(runtime,expected)&&effects.activeInvalidations==invalidations);
    }
    tile.view.dirtyAliasesClip=false;
    runtime={};runtime.dirty={0,-1000,0,0};runtime.diagonalBounds={1000,1000,0,0};
    // Two leading walks each visit eight tiles, followed by four footprint
    // visits. Duplicates still invalidate; the final square extends +Y.
    CHECK(UpdateRemovalRedraw(*city,*state,random,runtime,{17,29,2},tile,redraw,tiles,entities,names,sprites,metrics,effects,error));
    CHECK(effects.activeInvalidations==20);
    CHECK(effects.redraw.selection.stage==DirtyRedrawStage::ResourcesUnavailable);
    CHECK(runtime.diagonalBounds[0]==114&&runtime.diagonalBounds[1]==38);
    CHECK(runtime.diagonalBounds[2]==116&&runtime.diagonalBounds[3]==48);
    CHECK(random.State().crt==11&&random.State().game==7&&random.State().feedback==9);
    // Zero size still calls redraw; a statistics draw resets dirty/bounds.
    redraw.view={true,true,true,0,1,-1,0,0};redraw.viewClip=redraw.client={-100000,-100000,100000,100000};
    CHECK(UpdateRemovalRedraw(*city,*state,random,runtime,{17,29,0},tile,redraw,tiles,entities,names,sprites,metrics,effects,error));
    CHECK(effects.activeInvalidations==0&&effects.redraw.selection.stage==DirtyRedrawStage::Draw);
    CHECK(runtime.dirty.top==-1000&&runtime.diagonalBounds[0]==1000&&runtime.diagonalBounds[2]==0);
    // First in-map tile dirties successfully; a later invalid terrain must
    // roll back that work and retain the previously published redraw effects.
    runtime.dirty={9,-1000,10,11};runtime.diagonalBounds={1000,1000,0,0};
    city->xter[15*128+27]=72;
    const auto saved=runtime;const auto eventCount=effects.redraw.events.size();
    CHECK(!UpdateRemovalRedraw(*city,*state,random,runtime,{17,29,2},tile,redraw,tiles,entities,names,sprites,metrics,effects,error));
    CHECK(SameRuntime(runtime,saved));
    CHECK(effects.activeInvalidations==0&&effects.redraw.events.size()==eventCount);
    CHECK(!UpdateRemovalRedraw(*city,*state,random,runtime,{17,29,5},tile,redraw,tiles,entities,names,sprites,metrics,effects,error));
    // Off-map signed-word coordinates are passed through the original helper's
    // early gate, including wrap from32767 to-32768 in the +Y square.
    CHECK(UpdateRemovalRedraw(*city,*state,random,runtime,{32767,32767,4},tile,redraw,tiles,entities,names,sprites,{},effects,error));
    CHECK(effects.activeInvalidations==0);
    // Redraw can consume RNG and clear stale markers before a later missing
    // sprite aborts. None of those candidate changes may escape the postlude.
    redraw.view={true,true,true,0,0,0,0,0};redraw.viewClip={-1,-1000,1,1000};
    redraw.client={-100,-2000,100,2000};redraw.activeView.view={1,0,0};redraw.labelsEnabled=1;
    (*city->xtxt)[129]=0xfb;(*city->xtxt)[258]=0xc9;(*city->xtxt)[387]=1;
    city->xthg.emplace();(*city->xthg)[0]=1;state->labels[1].fill(0xa5);
    metrics[269].present=false;runtime.dirty={-1,-999,1,1000};
    const auto text=*city->xtxt;const auto labels=state->labels;
    const auto savedStage=effects.redraw.selection.stage;
    const auto beforeFailure=runtime;const auto streams=random.State();
    CHECK(!UpdateRemovalRedraw(*city,*state,random,runtime,{1,1,0},tile,redraw,tiles,entities,names,sprites,metrics,effects,error));
    CHECK(*city->xtxt==text&&state->labels==labels&&random.State().crt==11);
    CHECK(SameRuntime(runtime,beforeFailure)&&effects.redraw.selection.stage==savedStage);
    CHECK(random.State().game==streams.game&&random.State().feedback==streams.feedback);
    // The same nonempty walk and surface draw now commit actual overlay work.
    metrics[269].present=true;redraw.labelsEnabled=0;(*city->xtxt)[387]=0;
    Random expectedRandom(random.State());expectedRandom.Crt();
    CHECK(UpdateRemovalRedraw(*city,*state,random,runtime,{0,0,1},tile,redraw,tiles,entities,names,sprites,metrics,effects,error));
    CHECK(effects.redraw.selection.stage==DirtyRedrawStage::Draw&&effects.redraw.overlay.crtDraws==1);
    CHECK((*city->xtxt)[258]==0&&random.State().crt==expectedRandom.State().crt);
    CHECK(runtime.dirty.top==-1000&&runtime.diagonalBounds[0]==1000&&!runtime.bufferBound);
    // Actual underground traversal, not just the structural selector.
    city->xund.emplace();redraw.activeView.underground=1;tile.underground=1;
    runtime.dirty={-1,-999,1,1000};
    CHECK(UpdateRemovalRedraw(*city,*state,random,runtime,{0,0,1},tile,redraw,tiles,entities,names,sprites,metrics,effects,error));
    CHECK(effects.redraw.selection.path==ViewRenderPath::Underground&&effects.redraw.undergroundFill);
    return 0;
}
