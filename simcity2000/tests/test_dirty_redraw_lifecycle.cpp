#include "sim/DirtyRedraw.h"
#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include "dirty_redraw_fixture.h"
#include "dirty_redraw_lifecycle_expected.h"
#include <cstdio>
#include <memory>
#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"FAIL redraw lifecycle:%d profile%u: %s\n",__LINE__,profile,#c);return 1;}}while(0)
using namespace sc2k::sim;
unsigned PacketHash(const DirtyRedrawEffects& effects,const DirtyRedrawRuntime& runtime)
{
    const auto& s=effects.selection;Hash h;
    h.Add(static_cast<unsigned>(s.stage),1);h.Add(s.initializeRequested,1);h.Add(static_cast<unsigned>(s.path),1);h.Rect(s.expandedDirty);
    for(const auto* r:{&s.traversalClip,&s.rasterClip}){h.Add(r->has_value(),1);h.Rect(r->value_or(MarkerRectangle{}));}
    h.Rect(runtime.dirty);h.Rect(runtime.traversalClip);h.Rect(runtime.rasterClip);
    h.Add(runtime.redrawWord,2);for(auto b:runtime.diagonalBounds)h.Add(b,2);h.Add(runtime.bufferBound,1);
    h.Add(static_cast<unsigned>(effects.events.size()));
    for(const auto& e:effects.events){h.Add(static_cast<unsigned>(e.kind),1);if(e.kind==DirtyRedrawEventKind::Invalidate){h.Add(e.rectangle.has_value(),1);h.Rect(e.rectangle.value_or(MarkerRectangle{}));}}
    return h.value;
}
unsigned OverlayHash(const DirtyRedrawEffects& effects)
{
    Hash h;h.Add(effects.undergroundFill,1);h.Add(effects.rotation,2);
    const auto& e=effects.overlay;h.Rect(e.traversalClip);h.Add(e.crtDraws);h.Add(e.feedbackDraws);
    h.Add(static_cast<unsigned>(e.requests.size()));
    for(const auto& r:e.requests){h.Add(static_cast<unsigned>(r.kind),1);h.Add(r.sprite,2);h.Add(r.x,2);h.Add(r.y,2);h.Add(r.flip,2);}
    h.Add(static_cast<unsigned>(e.labels.size()));
    for(const auto& r:e.labels){h.Add(r.x,1);h.Add(r.y,1);h.Add(r.marker,1);h.Add(r.text.length,1);for(auto b:r.text.bytes)h.Add(b,1);}
    h.Add(static_cast<unsigned>(e.order.size()));
    for(const auto& r:e.order){h.Add(static_cast<unsigned>(r.kind),1);h.Add(r.index);}
    return h.value;
}
int main()
{
    auto city=std::make_unique<CityModel>();auto state=std::make_unique<SimulationState>();city->xtxt.emplace();
    NeighbourNameRecords names{};EntitySpriteTables tables;std::vector<MarkerSpriteMetrics> metrics(1500,{8,8});
    Random random({7,11,9});std::string error;
    for(unsigned profile=0;profile<528;++profile){
        const auto in=Fixture(profile);DirtyRedrawEnvironment env;
        env.view=in.view;env.viewClip=in.viewClip;env.client=in.client;env.mainReceiver=(profile%2)!=0;
        env.activeView.view={1,0,0};env.activeView.underground=in.view.underground;
        DirtyRedrawRuntime runtime;runtime.dirty=in.dirty;runtime.traversalClip={31,32,33,34};runtime.rasterClip={21,22,23,24};
        runtime.redrawWord=0xa55a;runtime.diagonalBounds={101,102,103,104};runtime.bufferBound=true;
        DirtyRedrawEffects effects;CHECK(UpdateDirtyRedraw(*city,*state,random,runtime,env,names,tables,metrics,effects,error));
        CHECK(PacketHash(effects,runtime)==dirtyRedrawLifecycleExpected[profile]);
        CHECK(effects.undergroundFill==(in.view.underground!=0)&&effects.rotation==state->controls.rotation);
        CHECK(random.State().game==7&&random.State().crt==11&&random.State().feedback==9);
    }
    // A real sprite draw mutates dirty before invalidation; cleanup preserves
    // that rectangle except its sentinel top. No minimap/update-window intent.
    unsigned profile=528;DirtyRedrawEnvironment env;env.view={true,true,true,0,0,0,0,0};
    env.viewClip={-1,-1000,1,1000};env.client={-100,-2000,100,2000};env.activeView.view={1,0,0};
    DirtyRedrawRuntime runtime;runtime.dirty={-1,-999,1,1000};runtime.redrawWord=42;
    (*city->xtxt)[129]=0xfb;(*city->xtxt)[258]=0xc9;city->xthg.emplace();(*city->xthg)[0]=1;
    Random expected(random.State());expected.Crt();state->controls.rotation=3;
    DirtyRedrawEffects effects;CHECK(UpdateDirtyRedraw(*city,*state,random,runtime,env,names,tables,metrics,effects,error));
    CHECK(effects.overlay.crtDraws==1&&effects.overlay.requests.size()==1&&(*city->xtxt)[258]==0);
    CHECK(random.State().crt==expected.State().crt&&effects.rotation==3&&!effects.undergroundFill);
    CHECK(effects.events.back().kind==DirtyRedrawEventKind::Invalidate&&effects.events.back().rectangle);
    CHECK(effects.events.back().rectangle->top!=-1000&&runtime.dirty.top==-1000&&runtime.redrawWord==0);
    CHECK(effects.events.back().rectangle->right==12&&runtime.dirty.right==12);
    CHECK(runtime.rasterClip.left==0&&runtime.rasterClip.bottom==0&&!runtime.bufferBound);
    // Fail after a random marker and stale entity have already been processed.
    (*city->xtxt)[258]=0xc9;(*city->xtxt)[387]=1;env.labelsEnabled=1;state->labels[1].fill(0xa5);
    metrics[269].present=false;runtime.dirty={-1,-999,1,1000};
    const auto text=*city->xtxt;const auto labels=state->labels;const auto streams=random.State();
    const auto saved=runtime;const auto savedHash=PacketHash(effects,runtime),savedOverlay=OverlayHash(effects);
    CHECK(!UpdateDirtyRedraw(*city,*state,random,runtime,env,names,tables,metrics,effects,error));
    CHECK(!error.empty()&&*city->xtxt==text&&state->labels==labels);
    CHECK(random.State().crt==streams.crt&&random.State().game==streams.game&&random.State().feedback==streams.feedback);
    CHECK(runtime.dirty.top==saved.dirty.top&&runtime.shadowMode==saved.shadowMode&&runtime.redrawWord==saved.redrawWord);
    CHECK(PacketHash(effects,runtime)==savedHash);
    CHECK(OverlayHash(effects)==savedOverlay);
    // Statistics does not require map overlays or their metric/label resources.
    env.view.statisticsEnabled=1;env.view.statisticsMode=-1;city->xtxt.reset();
    CHECK(UpdateDirtyRedraw(*city,*state,random,runtime,env,names,tables,{},effects,error));
    CHECK(effects.selection.path==ViewRenderPath::Statistics&&effects.overlay.requests.empty());
    const unsigned zooms[]={1,12,13,29,31};const int lefts[]={-16,32768,0,0,0},bottoms[]={156,-32628,140,140,140};
    for(unsigned i=0;i<5;++i){
        const auto in=Fixture(524);env.view=in.view;env.viewClip=in.viewClip;env.client=in.client;
        env.activeView.view.zoom=zooms[i];runtime.dirty=in.dirty;
        CHECK(UpdateDirtyRedraw(*city,*state,random,runtime,env,names,tables,{},effects,error));
        CHECK(runtime.traversalClip.left==lefts[i]&&runtime.traversalClip.bottom==bottoms[i]);
    }
    return 0;
}
