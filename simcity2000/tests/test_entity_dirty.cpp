#include "sim/DirtyRegion.h"
#include "sim/DirtyRedraw.h"
#include "sim/CityModel.h"
#include "sim/OriginalTables.h"
#include "entity_dirty_expected.h"
#include <cstdio>
#include <memory>
#include <initializer_list>
#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"FAIL entity dirty:%d profile%u: %s\n",__LINE__,profile,#c);return 1;}}while(0)
using namespace sc2k::sim;
struct Hash{unsigned value=2166136261u;void Add(unsigned v,unsigned n=4){for(unsigned i=0;i<n;++i)value=(value^((v>>(i*8))&255))*16777619u;}void Rect(const MarkerRectangle& r){for(auto v:{r.left,r.top,r.right,r.bottom})Add(v);}};
unsigned ResultHash(const DirtyRedrawRuntime& runtime,const EntityDirtyEffects& effects)
{
    Hash h;h.Rect(runtime.dirty);for(auto v:runtime.diagonalBounds)h.Add(v,2);h.Add(effects.invalidateActive);return h.value;
}
int main()
{
    unsigned profile=0;
    const auto original=OriginalEntityDirtyTables();
#ifdef SC2K_DEMO_DIR
    CHECK(original);Hash provider;
    for(auto value:original->minimumZoom)provider.Add(value,2);
    for(const auto* field:{&original->upper,&original->lower,&original->halfWidth})for(auto value:*field)provider.Add(value,1);
    CHECK(provider.value==0xC17C191Au);
#else
    CHECK(!original);
#endif
    auto city=std::make_unique<CityModel>();city->xthg.emplace();std::string error;
    for(unsigned profile=0;profile<544;++profile){
        const unsigned kind=profile/32,zv=profile%32,zoom=zv/8,v=zv%8,slot=profile%40;
        const unsigned xs[]={0,127,3,119,128,255,64,1},ys[]={0,127,119,3,5,128,1,64};
        const int origins[][2]={{0,0},{32760,-32760},{-32768,32767},{0,0},{0,0},{0,0},{17,-23},{32000,32000}};
        const MarkerRectangle clips[]={{-100000,-100000,100000,100000},{32000,-33000,33000,33000},{-33000,-33000,33000,33000},{-10,-10,10,10},{0,0,0,0},{0,0,1,1},{-1,-1,1,1},{(-2147483647-1),(-2147483647-1),2147483647,2147483647}};
        const unsigned raw[]={0,1,0x80000000u,0xffffffffu};
        const MarkerRectangle rectangles[]={{11,22,33,44},{0,-1000,0,0},{100,100,10,10},{(-2147483647-1),(-2147483647-1),2147483647,2147483647}};
        const std::array<std::uint16_t,4> bounds[]={{1000,1000,0,0},{0,0,65535,65535},{32768,32767,65535,1},{200,100,100,200}};
        EntityDirtyEnvironment env;env.zoom=static_cast<std::int16_t>(zoom);env.originX=static_cast<std::int16_t>(origins[v][0]);env.originY=static_cast<std::int16_t>(origins[v][1]);env.clip=clips[v];env.automaticInvalidate=raw[v%4];
        EntityDirtyTables tables;tables.minimumZoom[kind]=static_cast<std::int16_t>(v==3?zoom+1:v==4?-32768:v==5?-1:0);
        for(unsigned i=0;i<17;++i){tables.upper[i]=static_cast<std::uint8_t>(i*13+v*17);tables.lower[i]=static_cast<std::uint8_t>(i*19+v*23);tables.halfWidth[i]=static_cast<std::uint8_t>(i*29+v*31);}
        const unsigned record[]={kind,7,11,xs[v],ys[v],(v*37)&255,31,41,51,61,71,81};city->xthg->fill(0);
        for(unsigned i=0;i<12;++i)(*city->xthg)[slot*12+i]=static_cast<std::uint8_t>(record[i]);
        const auto altitude=static_cast<std::uint16_t>(v*0x1234+kind*0x321);const unsigned flags[]={0,4,255,2};
        if(xs[v]<128&&ys[v]<128){city->altm[xs[v]*128+ys[v]]=altitude;city->xbit[xs[v]*128+ys[v]]=static_cast<std::uint8_t>(flags[v%4]);}
        DirtyRedrawRuntime runtime;runtime.dirty=rectangles[v%4];runtime.diagonalBounds=bounds[v%4];
        runtime.shadowMode=0x12345678;runtime.redrawWord=0xa55a;runtime.bufferBound=true;runtime.traversalClip={1,2,3,4};runtime.rasterClip={5,6,7,8};
        Hash input;input.Add(slot);input.Add(zoom,2);input.Add(env.originX,2);input.Add(env.originY,2);input.Rect(env.clip);input.Add(env.automaticInvalidate);input.Add(altitude,2);input.Add(flags[v%4],1);
        for(auto b:record)input.Add(b,1);for(auto m:tables.minimumZoom)input.Add(m,2);for(const auto* a:{&tables.upper,&tables.lower,&tables.halfWidth})for(auto b:*a)input.Add(b,1);
        input.Rect(runtime.dirty);for(auto b:runtime.diagonalBounds)input.Add(b,2);CHECK(input.value==entityDirtyExpected[profile][0]);
        EntityDirtyEffects effects;CHECK(UpdateEntityDirtyRegion(*city,slot,runtime,env,tables,effects,error));
        CHECK(ResultHash(runtime,effects)==entityDirtyExpected[profile][1]);
        CHECK(runtime.shadowMode==0x12345678&&runtime.redrawWord==0xa55a&&runtime.bufferBound&&runtime.traversalClip.top==2&&runtime.rasterClip.bottom==8);
    }
    profile=544;EntityDirtyEnvironment env;env.zoom=0;env.clip={-10000,-10000,10000,10000};env.automaticInvalidate=1;
    EntityDirtyTables tables;tables.upper.fill(1);tables.lower.fill(1);tables.halfWidth.fill(1);
    city->xthg->fill(0);(*city->xthg)[0]=5;(*city->xthg)[3]=10;(*city->xthg)[4]=20;(*city->xthg)[5]=7;
    DirtyRedrawRuntime runtime;runtime.dirty={0,-1000,0,0};runtime.diagonalBounds={1000,1000,0,0};EntityDirtyEffects effects;
    CHECK(UpdateEntityDirtyRegion(*city,0,runtime,env,tables,effects,error));const auto first=runtime.diagonalBounds[1];
    CHECK(UpdateEntityDirtyRegion(*city,0,runtime,env,tables,effects,error));CHECK(runtime.diagonalBounds[1]==static_cast<std::uint16_t>(first-7));
    // Unowned/malformed reached records reject atomically; original early exits
    // must not need a supported zoom or unrelated optional chunks.
    const auto hash=ResultHash(runtime,effects);(*city->xthg)[0]=17;
    CHECK(!UpdateEntityDirtyRegion(*city,0,runtime,env,tables,effects,error));CHECK(ResultHash(runtime,effects)==hash);
    (*city->xthg)[0]=1;env.zoom=4;CHECK(!UpdateEntityDirtyRegion(*city,0,runtime,env,tables,effects,error));CHECK(ResultHash(runtime,effects)==hash);
    (*city->xthg)[0]=0;CHECK(UpdateEntityDirtyRegion(*city,0,runtime,env,tables,effects,error));CHECK(!effects.invalidateActive);
    (*city->xthg)[0]=1;tables.minimumZoom[1]=5;CHECK(UpdateEntityDirtyRegion(*city,0,runtime,env,tables,effects,error));
    tables.minimumZoom[1]=0;(*city->xthg)[3]=128;CHECK(UpdateEntityDirtyRegion(*city,0,runtime,env,tables,effects,error));
    const auto lateHash=ResultHash(runtime,effects);CHECK(!UpdateEntityDirtyRegion(*city,40,runtime,env,tables,effects,error));CHECK(ResultHash(runtime,effects)==lateHash);
    CHECK(!UpdateEntityDirtyRegion(*city,-1,runtime,env,tables,effects,error));CHECK(ResultHash(runtime,effects)==lateHash);
    city->xthg.reset();CHECK(!UpdateEntityDirtyRegion(*city,0,runtime,env,tables,effects,error));CHECK(ResultHash(runtime,effects)==lateHash);
    return 0;
}
