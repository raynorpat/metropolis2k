#include "sim/ViewSelection.h"
#include "dirty_redraw_expected.h"
#include <cstdio>
#include <initializer_list>
#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"FAIL dirty redraw:%d profile%u: %s\n",__LINE__,profile,#c);return 1;}}while(0)
using namespace sc2k::sim;
DirtyRedrawInputs Fixture(unsigned profile)
{
    DirtyRedrawInputs in;const auto bits=(profile%512)/4;const std::int16_t zooms[]={0,1,2,-1};auto& v=in.view;
    v.hasBackingStore=(bits&1)!=0;v.hasBitmap=(bits&2)!=0;v.initializeSucceeded=(bits&4)!=0;
    v.iconic=(bits&8)?0x80000000u:0;v.statisticsEnabled=(bits&16)?0xffffffffu:0;v.statisticsMode=(bits&32)?-1:0;v.underground=(bits&64)?2:0;v.zoom=zooms[profile%4];
    in.dirty={10,20,110,120};in.viewClip={0,0,640,480};in.client={0,0,640,480};
    if(profile>=512){v={true,true,true,0,0,0,0,0};
        switch(profile){
        case 512:in.dirty.top=-1000;break;
        case 513:in.viewClip={0,0,10,10};in.dirty={100,100,110,110};break;
        case 514:in.client={500,500,600,600};break;
        case 515:in.client={0,0,0,0};break;
        case 516:in.viewClip={0,0,10,10};in.dirty={100,100,110,110};in.client={0,0,0,0};break;
        case 517:in.dirty={110,100,10,110};break;
        case 518:in.dirty={(-2147483647-1),0,2147483647,2147483647};break;
        case 519:v.zoom=29;break;
        case 520:v.zoom=-32768;break;
        case 521:in.dirty.top=-999;break;
        case 522:in.viewClip={0,0,0,0};break;
        case 523:v.hasBackingStore=v.hasBitmap=v.initializeSucceeded=false;break;
        case 524:v.statisticsEnabled=0xffffffff;v.statisticsMode=-1;v.underground=2;break;
        case 525:v.statisticsEnabled=0xffffffff;v.statisticsMode=-1;v.underground=2;v.iconic=0x80000000;break;
        case 526:in.dirty={10,20,30,40};in.client={10,20,10,40};break;
        case 527:in.dirty={10,20,30,40};in.viewClip={50,60,70,80};in.client={10,20,10,40};break;
        }
    }
    return in;
}
struct Hash
{
    unsigned value=2166136261u;
    void Add(unsigned v,unsigned n=4){for(unsigned i=0;i<n;++i)value=(value^((v>>(8*i))&255))*16777619u;}
    void Rect(const MarkerRectangle& r){for(auto v:{r.left,r.top,r.right,r.bottom})Add(v);}
};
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
