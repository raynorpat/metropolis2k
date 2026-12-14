#pragma once
#include "sim/ViewSelection.h"
#include <initializer_list>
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
