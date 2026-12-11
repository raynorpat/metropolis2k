#include "sim/ViewSelection.h"
#include <cstdio>
#include <initializer_list>
#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"FAIL view selection:%d: %s\n",__LINE__,#c);return 1;}}while(0)
using namespace sc2k::sim;
int main()
{
    ViewRenderInputs view;auto selected=SelectViewRenderPath(view);
    CHECK(selected.path==ViewRenderPath::None&&selected.initializeRequested);
    view.hasBackingStore=true;view.hasBitmap=true;selected=SelectViewRenderPath(view);
    CHECK(selected.path==ViewRenderPath::SurfaceSmall&&!selected.initializeRequested);
    view.statisticsEnabled=0xffffffff;view.statisticsMode=-1;view.underground=2;
    CHECK(SelectViewRenderPath(view).path==ViewRenderPath::Statistics);
    view.iconic=0x80000000;CHECK(SelectViewRenderPath(view).path==ViewRenderPath::Underground);
    view.iconic=0;view.statisticsMode=0;CHECK(SelectViewRenderPath(view).path==ViewRenderPath::Underground);
    view.underground=0;view.zoom=1;CHECK(SelectViewRenderPath(view).path==ViewRenderPath::SurfaceMedium);
    view.zoom=-1;CHECK(SelectViewRenderPath(view).path==ViewRenderPath::SurfaceLarge);
    view.hasBackingStore=false;view.initializeSucceeded=true;selected=SelectViewRenderPath(view);
    CHECK(selected.path==ViewRenderPath::SurfaceLarge&&selected.initializeRequested);
    unsigned input=2166136261u,output=2166136261u;
    const auto add=[](unsigned& h,unsigned v,unsigned n){for(unsigned i=0;i<n;++i)h=(h^((v>>(i*8))&255))*16777619u;};
    for(unsigned c=0;c<512;++c){const unsigned bits=c/4,z=c%4;const std::int16_t zooms[]={0,1,2,-1};ViewRenderInputs v;
        v.hasBackingStore=(bits&1)!=0;v.hasBitmap=(bits&2)!=0;v.initializeSucceeded=(bits&4)!=0;
        v.iconic=(bits&8)?0x80000000u:0;v.statisticsEnabled=(bits&16)?0xffffffffu:0;v.statisticsMode=(bits&32)?-1:0;v.underground=(bits&64)?2:0;v.zoom=zooms[z];
        for(bool value:{v.hasBackingStore,v.hasBitmap,v.initializeSucceeded})add(input,value,1);
        add(input,v.iconic,4);add(input,v.statisticsEnabled,4);add(input,static_cast<unsigned>(v.statisticsMode),2);add(input,v.underground,4);add(input,static_cast<unsigned>(v.zoom),2);
        const auto result=SelectViewRenderPath(v);add(output,static_cast<unsigned>(result.path),1);add(output,result.initializeRequested,1);
    }
    CHECK(input==0x0E00B345u);CHECK(output==0xA4E4712Au);
    return 0;
}
