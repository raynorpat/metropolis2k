#include "sim/ViewSelection.h"
#include "dirty_redraw_expected.h"
#include <cstdio>
#include <initializer_list>
#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"FAIL dirty redraw:%d profile%u: %s\n",__LINE__,profile,#c);return 1;}}while(0)
using namespace sc2k::sim;
#include "dirty_redraw_fixture.h"
int main()
{
    for(unsigned profile=0;profile<528;++profile){
        const auto in=Fixture(profile);const auto& v=in.view;Hash h;
        for(bool b:{v.hasBackingStore,v.hasBitmap,v.initializeSucceeded})h.Add(b,1);
        h.Add(v.iconic);h.Add(v.statisticsEnabled);h.Add(v.statisticsMode,2);h.Add(v.underground);h.Add(v.zoom,2);h.Rect(in.dirty);h.Rect(in.viewClip);h.Rect(in.client);
        CHECK(h.value==dirtyRedrawExpected[profile][0]);
        const auto out=SelectDirtyRedrawPath(in);Hash result;
        result.Add(static_cast<unsigned>(out.stage),1);result.Add(out.initializeRequested,1);result.Add(static_cast<unsigned>(out.path),1);result.Rect(out.expandedDirty);
        for(const auto* r:{&out.traversalClip,&out.rasterClip}){result.Add(r->has_value(),1);result.Rect(r->value_or(MarkerRectangle{}));}
        CHECK(result.value==dirtyRedrawExpected[profile][1]);
    }
    const unsigned profile=513;const auto out=SelectDirtyRedrawPath(Fixture(profile));
    CHECK(out.stage==DirtyRedrawStage::Draw&&out.path==ViewRenderPath::SurfaceSmall);
    CHECK(out.traversalClip&&out.traversalClip->left==0&&out.traversalClip->right==0);
    CHECK(out.rasterClip&&out.rasterClip->right==640&&out.rasterClip->bottom==480);
    for(int top:{1,2}){
        auto in=Fixture(512);in.dirty.top=top;
        const auto edge=SelectDirtyRedrawPath(in);
        CHECK(edge.stage==DirtyRedrawStage::Draw&&edge.rasterClip&&edge.rasterClip->top==1);
    }
    return 0;
}
