#include "sim/Phase23.h"
#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include <cstdio>
#include <memory>
#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"FAIL phase23:%d: %s\n",__LINE__,#c);return 1;}}while(0)
using namespace sc2k::sim;
unsigned EffectsHash(const Phase23Effects& effects)
{
    unsigned h=2166136261u;const auto add=[&](unsigned value,unsigned bytes){for(unsigned i=0;i<bytes;++i)h=(h^((value>>(8*i))&255))*16777619u;};
    add(static_cast<unsigned>(effects.views.size()),4);add(static_cast<unsigned>(effects.events.size()),4);
    for(const auto& event:effects.events){add(static_cast<unsigned>(event.kind),1);add(event.value,4);}
    for(const auto& view:effects.views){add(view.viewIndex,4);add(static_cast<unsigned>(view.selection.path),1);add(view.selection.initializeRequested,1);
        const auto& e=view.overlay;add(e.crtDraws,4);add(e.feedbackDraws,4);add(static_cast<unsigned>(e.requests.size()),4);
        for(const auto& r:e.requests){add(static_cast<unsigned>(r.kind),1);add(r.sprite,2);add(static_cast<unsigned>(r.x),2);add(static_cast<unsigned>(r.y),2);add(r.flip,2);}
        add(static_cast<unsigned>(e.labels.size()),4);for(const auto& r:e.labels){add(r.x,1);add(r.y,1);add(r.marker,1);add(r.text.length,1);for(auto b:r.text.bytes)add(b,1);}
        add(static_cast<unsigned>(e.order.size()),4);for(const auto& r:e.order){add(static_cast<unsigned>(r.kind),1);add(r.index,4);}
    }
    return h;
}
int main()
{
    auto city=std::make_unique<CityModel>();auto state=std::make_unique<SimulationState>();
    city->xtxt.emplace();city->xthg.emplace();(*city->xtxt)[129]=0xfb;
    // A stale entity marker is cleared by the first view before the next view.
    (*city->xtxt)[258]=0xc9;(*city->xthg)[0]=1;
    EntitySpriteTables tables;std::vector<MarkerSpriteMetrics> metrics(1500,MarkerSpriteMetrics{8,8});
    NeighbourNameRecords names{};Random random({7,11,9});Phase23Runtime runtime;
    Phase23Environment env;env.activeView.view={1,0,0};
    env.views.push_back({true,true,false,0,0,{-1,-1000,1,1000}});
    env.views.push_back({true,true,false,0,2,{-1,-1000,1,1000}});
    Phase23Effects effects;std::string error;
    CHECK(UpdatePhase23(*city,*state,random,runtime,env,names,tables,metrics,effects,error));
    CHECK(error.empty()&&effects.views.size()==2&&effects.events.size()==9);
    CHECK(effects.views[0].selection.path==ViewRenderPath::SurfaceSmall);
    CHECK(effects.views[1].selection.path==ViewRenderPath::SurfaceLarge);
    CHECK(effects.views[0].overlay.crtDraws==1&&effects.views[1].overlay.crtDraws==1);
    CHECK(effects.views[0].overlay.requests[0].sprite==996&&effects.views[1].overlay.requests[0].sprite==996);
    CHECK((*city->xtxt)[258]==0&&random.State().game==7&&random.State().feedback==9);
    for(unsigned i=0;i<2;++i){const unsigned p=i*3;
        CHECK(effects.events[p].kind==Phase23EventKind::DrawView&&effects.events[p].value==i);
        CHECK(effects.events[p+1].kind==Phase23EventKind::RefreshPanel&&effects.events[p+1].value==0xf6);
        CHECK(effects.events[p+2].kind==Phase23EventKind::PresentView&&effects.events[p+2].value==i);
    }
    CHECK(effects.events[6].value==0x80&&effects.events[7].value==0xa0&&effects.events[8].value==0x98);
    // A late view error must undo the earlier view's random draws and effects.
    env.labelsEnabled=1;(*city->xtxt)[0]=250;(*city->xtxt)[258]=0xc9;
    state->labels[250].fill(0xa5);names[2][0]='Q';runtime.dirty={11,22,33,44};
    const auto streams=random.State();const auto savedRuntime=runtime;
    const auto text=*city->xtxt;const auto labels=state->labels;const auto savedEffects=EffectsHash(effects);
    env.views[1].hasBackingStore=false;env.views[1].initializeSucceeded=true;
    env.views[1].clip={-1,-1000,1,1000};metrics[1269].present=false;
    CHECK(!UpdatePhase23(*city,*state,random,runtime,env,names,tables,metrics,effects,error));
    CHECK(!error.empty()&&random.State().crt==streams.crt&&random.State().game==streams.game&&random.State().feedback==streams.feedback);
    CHECK(*city->xtxt==text&&state->labels==labels);
    CHECK(runtime.shadowMode==savedRuntime.shadowMode&&runtime.dirty.left==savedRuntime.dirty.left&&runtime.dirty.top==savedRuntime.dirty.top&&runtime.dirty.right==savedRuntime.dirty.right&&runtime.dirty.bottom==savedRuntime.dirty.bottom);
    CHECK(EffectsHash(effects)==savedEffects);
    env.documentUpdatesBlocked=0x80000000;
    CHECK(UpdatePhase23(*city,*state,random,runtime,env,names,tables,metrics,effects,error));
    CHECK(effects.views.empty()&&effects.events.size()==3&&random.State().crt==streams.crt);
    // A failed resource initialization still reaches the view's UpdateWindow.
    env.documentUpdatesBlocked=0;env.views.resize(1);env.views[0].hasBitmap=false;env.views[0].initializeSucceeded=false;
    CHECK(UpdatePhase23(*city,*state,random,runtime,env,names,tables,metrics,effects,error));
    CHECK(effects.views[0].selection.path==ViewRenderPath::None&&effects.events.size()==5);
    CHECK(effects.events[0].kind==Phase23EventKind::InitializationRequested&&effects.events[1].kind==Phase23EventKind::PresentView);
    env.views[0].initializeSucceeded=true;
    CHECK(UpdatePhase23(*city,*state,random,runtime,env,names,tables,metrics,effects,error));
    CHECK(effects.events.size()==7&&effects.events[0].kind==Phase23EventKind::InitializationRequested&&effects.events[1].kind==Phase23EventKind::DrawView);
    const auto afterInit=random.State();
    // Statistics and an explicitly empty document have no numeric overlay work.
    env.views[0].hasBitmap=true;env.statisticsEnabled=1;env.statisticsMode=1;city->xtxt.reset();
    CHECK(UpdatePhase23(*city,*state,random,runtime,env,names,tables,metrics,effects,error));
    CHECK(effects.views[0].selection.path==ViewRenderPath::Statistics&&effects.views[0].overlay.requests.empty());
    CHECK(effects.events.size()==6&&random.State().crt==afterInit.crt);
    // Underground ignores the receiver's surface zoom and uses saved rotation
    // plus the session-supplied names for normalized neighbor-label preparation.
    env.activeView.underground=2;env.statisticsEnabled=0;env.labelsEnabled=1;
    env.views[0].zoom=-32768;city->xtxt.emplace();(*city->xtxt)[0]=250;
    state->controls.rotation=3;names[1][0]='N';
    CHECK(UpdatePhase23(*city,*state,random,runtime,env,names,tables,metrics,effects,error));
    CHECK(effects.views[0].selection.path==ViewRenderPath::Underground);
    CHECK(effects.views[0].overlay.labels.size()==1&&effects.views[0].overlay.labels[0].text.bytes[0]=='N');
    CHECK(state->labels[250][0]=='N'&&state->labels[250][1]==' '&&state->labels[250][2]=='7'&&state->labels[250][3]==0);
    CHECK(random.State().crt==afterInit.crt);
    env.views.clear();CHECK(UpdatePhase23(*city,*state,random,runtime,env,names,tables,metrics,effects,error));
    CHECK(effects.views.empty()&&effects.events.size()==3);
    return 0;
}
