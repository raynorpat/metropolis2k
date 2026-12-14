#include "sim/DirtyRegion.h"
#include "sim/DirtyRedraw.h"
#include "sim/CityModel.h"
#include "sim/OriginalTables.h"
#include "tile_dirty_expected.h"
#include <cstdio>
#include <memory>
#include <initializer_list>
#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"FAIL tile dirty:%d profile%u: %s\n",__LINE__,profile,#c);return 1;}}while(0)
using namespace sc2k::sim;
struct Hash{unsigned value=2166136261u;void Add(unsigned v,unsigned n=4){for(unsigned i=0;i<n;++i)value=(value^((v>>(i*8))&255))*16777619u;}void Rect(const MarkerRectangle& r){for(auto v:{r.left,r.top,r.right,r.bottom})Add(v);}};
unsigned ResultHash(const DirtyRedrawRuntime& runtime,const TileDirtyEffects& effects)
{
    Hash h;h.Rect(runtime.dirty);for(auto v:runtime.diagonalBounds)h.Add(v,2);h.Add(effects.activeInvalidations);return h.value;
}
int main()
{
    {
        const unsigned profile=0;const auto original=OriginalTileDirtyTables();
#ifdef SC2K_DEMO_DIR
        CHECK(original);Hash provider;
        for(const auto* field:{&original->surface,&original->underground})for(auto value:*field)provider.Add(value,2);
        for(auto value:original->corners)provider.Add(value,2);
        CHECK(provider.value==0x8FD82287u);
#else
        CHECK(!original);
#endif
    }
    auto city=std::make_unique<CityModel>();city->xtxt.emplace();city->xund.emplace();city->xthg.emplace();std::string error;
    for(unsigned profile=0;profile<sizeof(tileDirtyExpected)/sizeof(tileDirtyExpected[0]);++profile){
        const unsigned base=profile%1536,zoom=base/512,underground=(base/256)%2,building=base%256,v=building%16;
        const int xs[]={0,127,3,119,1,64,15,42},ys[]={0,127,119,3,64,1,42,15},edges[]={-32768,-1,0,1,126,127,128,32767};
        const int x=profile>=1536?edges[(profile-1536)%8]:xs[v%8],y=profile>=1536?edges[(profile-1536)/8]:ys[v%8];
        const unsigned markers[]={0,1,50,51,200,201,202,240,0,1,50,51,200,201,202,240},raw[]={0,1,0x80000000u,0xffffffffu};
        const int origins[][2]={{0,0},{32760,-32760},{-32768,32767},{32000,32000}};
        const MarkerRectangle clips[]={{-100000,-100000,100000,100000},{-1,-1,1,1},{-100000,-100000,100000,100000},{(-2147483647-1),(-2147483647-1),2147483647,2147483647}};
        const MarkerRectangle rectangles[]={{11,22,33,44},{0,-1000,0,0},{100,100,10,10},{(-2147483647-1),(-2147483647-1),2147483647,2147483647}};
        const std::array<std::uint16_t,4> bounds[]={{1000,1000,0,0},{0,0,65535,65535},{32768,32767,65535,1},{200,100,100,200}};
        TileDirtyEnvironment env;env.view.zoom=static_cast<std::int16_t>(zoom);env.view.originX=static_cast<std::int16_t>(origins[v%4][0]);env.view.originY=static_cast<std::int16_t>(origins[v%4][1]);
        env.view.clip=markers[v]>200?clips[0]:clips[v%4];env.view.automaticInvalidate=raw[v%4];env.underground=underground?raw[1+v%3]:0;env.labelsEnabled=raw[v%4];env.rotation=static_cast<std::uint16_t>((building/16)%4);
        const unsigned terrain[]={0,15,16,69,71,33,48,64,32,46,49,62,14,1,70,69},zones[]={0,0x10,0xf0,0xff},pipes[]={0,1,69,255},flags[]={0,4,255,2};
        const auto altitude=static_cast<std::uint16_t>(((v*3)&31)|(((v*7+3)&31)<<5)|((v%4==0?0:(v*11)&31)<<10));
        const unsigned kind=(building/16+zoom+underground)%17,slot=markers[v]>200?markers[v]-201:0;
        const unsigned record[]={kind,7,11,static_cast<unsigned>(x)&255,static_cast<unsigned>(y)&255,(v*37)&255,31,41,51,61,71,81};city->xthg->fill(0);
        for(unsigned i=0;i<12;++i)(*city->xthg)[slot*12+i]=static_cast<std::uint8_t>(record[i]);
        if(x>=0&&x<128&&y>=0&&y<128){const auto index=x*128+y;city->altm[index]=altitude;city->xter[index]=static_cast<std::uint8_t>(terrain[v]);city->xbld[index]=static_cast<std::uint8_t>(building);city->xzon[index]=static_cast<std::uint8_t>(zones[v%4]);(*city->xund)[index]=static_cast<std::uint8_t>(pipes[v%4]);(*city->xtxt)[index]=static_cast<std::uint8_t>(markers[v]);city->xbit[index]=static_cast<std::uint8_t>(flags[v%4]);}
        EntityDirtyTables entities;entities.minimumZoom[kind]=static_cast<std::int16_t>(v==7?zoom+1:0);
        for(unsigned i=0;i<17;++i){entities.upper[i]=static_cast<std::uint8_t>(i*13+v*17);entities.lower[i]=static_cast<std::uint8_t>(i*19+v*23);entities.halfWidth[i]=static_cast<std::uint8_t>(i*29+v*31);}
        TileDirtyTables tables;for(unsigned i=0;i<72;++i){tables.surface[i]=static_cast<std::int16_t>((i*7+profile%13)%300);tables.underground[i]=static_cast<std::int16_t>((i*11+profile%17)%300);}tables.corners={0x10,0x20,0x40,0x80};
        std::vector<MarkerSpriteMetrics> metrics(1500);for(unsigned i=0;i<1500;++i){metrics[i].height=static_cast<std::uint16_t>(i*997+profile*31);metrics[i].width=static_cast<std::uint16_t>(i*991+profile*17);}
        DirtyRedrawRuntime runtime;runtime.dirty=rectangles[v%4];runtime.diagonalBounds=bounds[v%4];runtime.shadowMode=0x12345678;runtime.redrawWord=0xa55a;runtime.bufferBound=true;
        Hash input;input.Add(x,2);input.Add(y,2);input.Add(zoom,2);input.Add(env.view.originX,2);input.Add(env.view.originY,2);input.Rect(env.view.clip);input.Add(env.view.automaticInvalidate);input.Add(env.underground);input.Add(env.labelsEnabled);input.Add(env.rotation,2);
        input.Add(altitude,2);for(auto b:{terrain[v],building,zones[v%4],pipes[v%4],markers[v],flags[v%4]})input.Add(b,1);for(auto b:record)input.Add(b,1);
        for(auto m:entities.minimumZoom)input.Add(m,2);for(const auto* a:{&entities.upper,&entities.lower,&entities.halfWidth})for(auto b:*a)input.Add(b,1);
        for(const auto* a:{&tables.surface,&tables.underground})for(auto b:*a)input.Add(b,2);for(auto b:tables.corners)input.Add(b,2);
        for(const auto& m:metrics){input.Add(m.height,2);input.Add(m.width,2);}input.Rect(runtime.dirty);for(auto b:runtime.diagonalBounds)input.Add(b,2);
        CHECK(input.value==tileDirtyExpected[profile][0]);TileDirtyEffects effects;
        CHECK(UpdateTileDirtyRegion(*city,static_cast<std::int16_t>(x),static_cast<std::int16_t>(y),runtime,env,tables,entities,metrics,effects,error));
        CHECK(ResultHash(runtime,effects)==tileDirtyExpected[profile][1]);
        CHECK(runtime.shadowMode==0x12345678&&runtime.redrawWord==0xa55a&&runtime.bufferBound);
    }
    // Independent native controls: unwrapped underground bottom and the
    // height-step fallback top, with no upper layer or pipe metric.
    {
        const unsigned profile=1600;TileDirtyEnvironment env;env.view.clip={-100000,-100000,100000,100000};env.view.originY=-32768;env.underground=1;
        TileDirtyTables tables;EntityDirtyTables entities;std::vector<MarkerSpriteMetrics> metrics(1500,{0,0});
        city->altm[0]=31;city->xter[0]=0;city->xbld[0]=0;city->xbit[0]=0;city->xzon[0]=0;(*city->xund)[0]=0;(*city->xtxt)[0]=0;
        const int tops[]={3,6,12},rights[]={8,16,32},bottoms[]={-32861,-32954,-33140};
        for(unsigned z=0;z<3;++z){
            env.view.zoom=static_cast<std::int16_t>(z);DirtyRedrawRuntime runtime;runtime.dirty={0,-1000,0,0};TileDirtyEffects effects;
            CHECK(UpdateTileDirtyRegion(*city,0,0,runtime,env,tables,entities,metrics,effects,error));
            CHECK(runtime.dirty.left==0&&runtime.dirty.top==tops[z]&&runtime.dirty.right==rights[z]&&runtime.dirty.bottom==bottoms[z]);
        }
        // Highest retained marker expands a visible type3 entity and produces
        // both entity and tile invalidations; its bottom extension is80.
        env.view.zoom=2;env.view.originY=0;env.view.automaticInvalidate=1;env.underground=0;
        city->altm[0]=0;(*city->xtxt)[0]=240;city->xthg->fill(0);(*city->xthg)[39*12]=3;
        entities.upper.fill(1);entities.lower.fill(1);entities.halfWidth.fill(1);metrics.assign(1500,{8,8});
        DirtyRedrawRuntime runtime;runtime.dirty={0,-1000,0,0};runtime.diagonalBounds={1000,1000,0,0};TileDirtyEffects effects;
        CHECK(UpdateTileDirtyRegion(*city,0,0,runtime,env,tables,entities,metrics,effects,error));
        CHECK(runtime.dirty.left==0&&runtime.dirty.top==-16&&runtime.dirty.right==32&&runtime.dirty.bottom==80);
        const std::array<std::uint16_t,4> expectedBounds={126,65535,128,1};
        CHECK(runtime.diagonalBounds==expectedBounds&&effects.activeInvalidations==2);
        // Native structural alias mode: tile sentinel replacement narrows the
        // clip before entity expansion. The entity at5,5 must then be culled.
        env.view.zoom=0;env.view.clip={-16,-1000,16,1000};env.view.dirtyAliasesClip=true;
        (*city->xtxt)[0]=201;city->xthg->fill(0);(*city->xthg)[0]=3;(*city->xthg)[3]=5;(*city->xthg)[4]=5;
        city->altm[5*128+5]=0;city->xbit[5*128+5]=0;
        runtime.dirty=env.view.clip;runtime.diagonalBounds={1000,1000,0,0};
        CHECK(UpdateTileDirtyRegion(*city,0,0,runtime,env,tables,entities,metrics,effects,error));
        CHECK(runtime.dirty.left==0&&runtime.dirty.top==-8&&runtime.dirty.right==8&&runtime.dirty.bottom==0);
        const std::array<std::uint16_t,4> aliasBounds={127,0,127,0};
        CHECK(runtime.diagonalBounds==aliasBounds&&effects.activeInvalidations==1);
        env.view.clip={10000,10000,11000,11000};runtime.dirty={-16,-1000,16,1000};runtime.diagonalBounds={1000,1000,0,0};
        CHECK(UpdateTileDirtyRegion(*city,0,0,runtime,env,tables,entities,metrics,effects,error));
        CHECK(runtime.dirty.top==-8&&runtime.dirty.bottom==0&&runtime.diagonalBounds==aliasBounds&&effects.activeInvalidations==1);
    }
    // Fail only after tile bounds and rectangle have reached entity expansion.
    unsigned profile=1600;TileDirtyEnvironment env;env.view.clip={-10000,-10000,10000,10000};env.view.automaticInvalidate=1;
    TileDirtyTables tables;EntityDirtyTables entities;std::vector<MarkerSpriteMetrics> metrics(1500,{8,8});DirtyRedrawRuntime runtime;runtime.dirty={0,-1000,0,0};runtime.diagonalBounds={1000,1000,0,0};
    city->xter[0]=0;city->altm[0]=0;city->xbld[0]=0;(*city->xtxt)[0]=201;city->xthg->fill(0);TileDirtyEffects effects;
    CHECK(UpdateTileDirtyRegion(*city,0,0,runtime,env,tables,entities,metrics,effects,error));CHECK(effects.activeInvalidations==1);
    const auto hash=ResultHash(runtime,effects);(*city->xthg)[0]=17;
    CHECK(!UpdateTileDirtyRegion(*city,0,0,runtime,env,tables,entities,metrics,effects,error));CHECK(ResultHash(runtime,effects)==hash);
    (*city->xtxt)[0]=241;CHECK(!UpdateTileDirtyRegion(*city,0,0,runtime,env,tables,entities,metrics,effects,error));CHECK(ResultHash(runtime,effects)==hash);
    (*city->xtxt)[0]=201;city->xthg.reset();CHECK(!UpdateTileDirtyRegion(*city,0,0,runtime,env,tables,entities,metrics,effects,error));CHECK(ResultHash(runtime,effects)==hash);
    // Culled tiles still update diagonal bounds, but need no entity owner.
    env.view.clip={10000,10000,11000,11000};runtime.diagonalBounds={1000,1000,0,0};(*city->xtxt)[0]=250;
    CHECK(UpdateTileDirtyRegion(*city,0,0,runtime,env,tables,entities,metrics,effects,error));CHECK(runtime.diagonalBounds[0]==127&&runtime.diagonalBounds[1]==0&&effects.activeInvalidations==0);
    env.view.clip={-10000,-10000,10000,10000};(*city->xtxt)[0]=0;city->xund.reset();
    CHECK(UpdateTileDirtyRegion(*city,0,0,runtime,env,tables,entities,metrics,effects,error));
    const auto saved=ResultHash(runtime,effects);env.underground=1;
    CHECK(!UpdateTileDirtyRegion(*city,0,0,runtime,env,tables,entities,metrics,effects,error));CHECK(ResultHash(runtime,effects)==saved);
    env.underground=0;metrics[0].present=false;CHECK(!UpdateTileDirtyRegion(*city,0,0,runtime,env,tables,entities,metrics,effects,error));CHECK(ResultHash(runtime,effects)==saved);
    metrics[0].present=true;city->xtxt.reset();CHECK(!UpdateTileDirtyRegion(*city,0,0,runtime,env,tables,entities,metrics,effects,error));CHECK(ResultHash(runtime,effects)==saved);
    // Out-of-map calls exit before zoom, optional owners or metrics are used.
    env.view.zoom=-1;CHECK(UpdateTileDirtyRegion(*city,-1,0,runtime,env,tables,entities,{},effects,error));
    env.view.zoom=0;city->xtxt.emplace();city->xbld[0]=97;env.rotation=4;
    const auto invalidHash=ResultHash(runtime,effects);
    CHECK(!UpdateTileDirtyRegion(*city,0,0,runtime,env,tables,entities,metrics,effects,error));CHECK(ResultHash(runtime,effects)==invalidHash);
    env.rotation=0;city->xter[0]=72;
    CHECK(!UpdateTileDirtyRegion(*city,0,0,runtime,env,tables,entities,metrics,effects,error));CHECK(ResultHash(runtime,effects)==invalidHash);
    city->xter[0]=0;tables.surface[0]=-1;
    CHECK(!UpdateTileDirtyRegion(*city,0,0,runtime,env,tables,entities,metrics,effects,error));CHECK(ResultHash(runtime,effects)==invalidHash);
    return 0;
}
