#pragma once
#include "sim/OrdinaryRemoval.h"
#include "sim/BuildingCatalog.h"
#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include <memory>
using namespace sc2k::sim;
struct OrdinaryCase
{
    unsigned family,v,receiver,active,seed,rotation,slot,size,building,mode;int x=17,y=29,bx,by,water;bool animated,post,main=false,transport;
    explicit OrdinaryCase(unsigned profile){
        const unsigned mainCases[]={99,159,123,207},edges[]={27,72,3,159};const auto effective=profile<216?profile:profile<220?mainCases[profile-216]:edges[profile-220];
        family=effective/12;const auto q=effective%12;const unsigned types[]={6,0x1d,0x49,0x50,0x61,0x69,0x70,0x9f,0xc9,0xd0,0xd7,0xdb,0xf3,0xfb,0xfe,0xff,0x70,0xff},sizes[]={1,1,2,2,2,2,2,3,4,3,2,2,1,0,4,4,0,1};
        building=types[family];size=sizes[family];if(profile==220||profile==221)x=y=127;if(profile==222||profile==223)x=y=0;
        transport=(building>=0x49&&building<=0x50)||(building>=0x61&&building<=0x6b);bx=transport?x&~1:x;by=transport?(y&~1)+1:size>1?y+int(size)-1:y;
        v=family%8;receiver=q%3;active=(q%3+1+family)%3;animated=q/3%2!=0;seed=profile*0x9e3779b9u+0x1234567u;rotation=profile==223?65535:family%4;post=q>=6;slot=post?7:0;main=profile>=216&&profile<220;mode=family%2;const int levels[]={0,9,31,-1};water=levels[family%4];
    }
    std::vector<std::pair<int,int>> Cells()const{std::vector<std::pair<int,int>> c;for(int dx=0;dx<int(size);++dx)for(int dy=0;dy<int(size);++dy){const int a=bx+dx,b=by-dy;if(a>=0&&a<128&&b>=0&&b<128)c.push_back({a,b});}return c;}
};
struct OrdinaryHash{unsigned value=2166136261u;void Add(unsigned n,unsigned size){for(unsigned i=0;i<size;++i)value=(value^((n>>(8*i))&255))*16777619u;}};
struct OrdinaryTrace
{
    struct Event{unsigned kind;int x=0,y=0;unsigned value=0;std::optional<MarkerRectangle> rectangle;};
    std::vector<Event> events;std::vector<MarkerSpriteRequest> requests;unsigned waits=0,draws=0;
    void Add(unsigned k,int x=0,int y=0,unsigned value=0,std::optional<MarkerRectangle> r={}){events.push_back({k,x,y,value,r});}
    void Step(const OrdinaryRemovalStepEffects& step){
        if(step.frame){draws+=step.frame->crtDraws;for(const auto& e:step.frame->events)switch(e.kind){
            case RemovalExplosionEventKind::PrepareRaster:Add(7,0,0,0,e.rectangle);break;
            case RemovalExplosionEventKind::Sprite:Add(4,0,0,static_cast<unsigned>(requests.size()));requests.push_back(step.frame->requests[e.value]);break;
            case RemovalExplosionEventKind::InvalidateActive:Add(5);break;case RemovalExplosionEventKind::Cleanup:Add(8);break;
            case RemovalExplosionEventKind::InvalidateReceiver:Add(9,0,0,0,e.rectangle);break;case RemovalExplosionEventKind::Present:Add(10);break;
            case RemovalExplosionEventKind::Sound:Add(6,0,0,e.value);break;case RemovalExplosionEventKind::Wait:Add(11,0,0,e.value);break;
        }}
        if(step.prefix&&step.prefix->availability){const auto& a=*step.prefix->availability;for(unsigned i=0;i<a.count;++i)Add(a.events[i].kind==AvailabilitySetterEffectKind::Mark5?13:a.events[i].kind==AvailabilitySetterEffectKind::Menu?14:15,0,0,a.events[i].mask5);}
        if(step.footprint)draws+=step.footprint->crtDraws;
        for(const auto& e:step.events)switch(e.kind){
            case OrdinaryRemovalEventKind::Sound:Add(6,0,0,e.value);break;case OrdinaryRemovalEventKind::Wait:Add(11,0,0,e.value);break;
            case OrdinaryRemovalEventKind::Terrain:Add(2,e.x,e.y);break;case OrdinaryRemovalEventKind::Redraw:for(unsigned i=0;i<step.redraw->activeInvalidations;++i)Add(5);Add(12);break;
        }
    }

};
struct OrdinaryFixture
{
    unsigned profile;OrdinaryCase f;std::unique_ptr<CityModel> city=std::make_unique<CityModel>();std::unique_ptr<SimulationState> state=std::make_unique<SimulationState>();
    Random random;DirtyRedrawRuntime runtime;TileDirtyTables tiles;EntityDirtyTables entities;NeighbourNameRecords names{};EntitySpriteTables sprites;
    std::vector<MarkerSpriteMetrics> metrics;OrdinaryTrace trace;unsigned last=0;TerrainReconstructionTables terrain;
    explicit OrdinaryFixture(unsigned p):profile(p),f(p),random({7,f.seed,9}),metrics(1500){
        city->xtxt.emplace();city->xthg.emplace();city->xund.emplace();city->xmic.emplace();city->xmic->fill(0xa5);state->utilities.emplace();
        for(unsigned i=0;i<6400;++i)state->labels[i/25][i%25]=static_cast<std::uint8_t>(i*17+3);
        for(unsigned i=0;i<16384;++i)city->altm[i]=f.transport?0:static_cast<std::uint16_t>(((i*7+p)&31)|(((i*13+p*3)&31)<<5)|(((i*11+p*5)&63)<<10));
        const unsigned markers[]={0,1,51,60,61,200,201,250},buildings[]={0x2c,0xca,0x70};unsigned j=0;
        for(const auto& [x,y]:f.Cells()){const int i=x*128+y;city->xbld[i]=static_cast<std::uint8_t>(buildings[j%3]);city->xzon[i]=static_cast<std::uint8_t>(0xe0|(j%2?7:2));city->xbit[i]=static_cast<std::uint8_t>(j*37+p*17);(*city->xund)[i]=static_cast<std::uint8_t>((j*11+p)%36);city->xter[i]=static_cast<std::uint8_t>(j%3?(j*17+p)%72:0);(*city->xtxt)[i]=static_cast<std::uint8_t>(markers[(j+p)%8]);if(f.transport)city->altm[i]=5|(9<<5)|0x7c00;++j;}
        if(f.x>=2&&f.y>=2){const auto i=(f.x-2)*128+f.y-2;city->xbld[i]=0x70;city->xzon[i]=0x20;}
        const int root=f.x*128+f.y;city->xbld[root]=static_cast<std::uint8_t>(f.building);city->xzon[root]=0xf7;city->xter[root]=p%2?0:17;city->xbit[root]=static_cast<std::uint8_t>((city->xbit[root]&~4)|(p%2?4:0));
        const std::uint8_t first[]={2,7,11,19,21,3,31,41,51,61,71,81};for(unsigned i=0;i<12;++i)(*city->xthg)[i]=first[i];
        if(f.slot==7){const std::uint8_t r[]={static_cast<std::uint8_t>(1+p%16),7,11,static_cast<std::uint8_t>(f.x),static_cast<std::uint8_t>(f.y),3,31,41,51,61,71,81};for(unsigned i=0;i<12;++i)(*city->xthg)[7*12+i]=r[i];}
        if(f.building==0xd7){(*city->xtxt)[f.bx*128+f.by]=61;(*city->xmic)[80]=0xd7;(*city->xmic)[84]=static_cast<std::uint8_t>(p&31);}
        state->availability.masks[5]=p%2?0:0x12345678;state->feedback.sectorMask=static_cast<std::uint16_t>(0x1234+p);state->native004B2FF0=p%2?0:65535;state->utilities->markedTransportTiles=static_cast<std::uint16_t>(65535-p);state->controls.mode=static_cast<std::uint16_t>(f.mode);state->waterLevel=static_cast<std::int16_t>(f.water);
        const int dx[]={-1,0,1,1,1,0,-1,-1},dy[]={-1,-1,-1,0,1,1,1,0};for(unsigned i=0;i<8;++i){terrain.dx[i]=static_cast<std::int16_t>(dx[i]);terrain.dy[i]=static_cast<std::int16_t>(dy[i]);terrain.bits[i]=static_cast<std::uint8_t>(1<<i);}for(unsigned i=0;i<256;++i)terrain.shapes[i]=i&128?7:50;
        city->xbld[2*128+3]=0xcb;city->xzon[2*128+3]=0xa7;city->xbit[2*128+3]=0xd3;(*city->xund)[2*128+3]=31;(*city->xtxt)[2*128+3]=51;
        for(unsigned i=0;i<1500;++i)metrics[i]={static_cast<std::uint16_t>(i*997+p*31),static_cast<std::uint16_t>(i*991+p*17)};
        for(unsigned i=0;i<256;++i)state->buildingTileCounts[i]=static_cast<std::int16_t>(static_cast<std::uint16_t>(0x7ff0+i*257));state->buildingTileCounts[0]=-32768;state->buildingTileCounts[5]=32767;state->buildingTileCounts[6]=-1;
        for(unsigned i=0;i<16;++i)state->census.sectorCounts[i]=static_cast<std::uint16_t>(65535+i);state->support.native004B301C=17;state->events.native004B341C=static_cast<std::int16_t>(f.slot);state->controls.rotation=static_cast<std::uint16_t>(f.rotation);
        const MarkerRectangle dirty[]={{11,22,33,44},{0,-1000,0,0},{100,100,10,10},{(-2147483647-1),(-2147483647-1),2147483647,2147483647}};
        runtime.dirty=dirty[f.v%4];runtime.diagonalBounds={1000,1000,0,0};runtime.rasterClip={31,32,33,34};runtime.shadowMode=0xdeadbeef;runtime.bufferBound=true;
        for(unsigned i=0;i<72;++i)tiles.surface[i]=static_cast<std::int16_t>(i*7%300);tiles.corners={0x10,0x20,0x40,0x80};
        for(unsigned i=0;i<17;++i){entities.upper[i]=static_cast<std::uint8_t>(i*13+17);entities.lower[i]=static_cast<std::uint8_t>(i*19+23);entities.halfWidth[i]=static_cast<std::uint8_t>(i*29+31);}
    }
    OrdinaryRemovalResources Resources()const{return {tiles,entities,names,sprites,metrics,terrain};}
    BuildingCatalog Catalog()const{BuildingSizes sizes;sizes.fill(static_cast<std::int16_t>(f.size));CornerMarkers corners;corners.fill(0xf0);return BuildingCatalog(sizes,corners,std::nullopt);}
    OrdinaryRemovalInput Input()const{return {static_cast<std::int16_t>(f.x),static_cast<std::int16_t>(f.y),static_cast<std::uint16_t>(f.receiver),f.animated,f.main};}
    OrdinaryRemovalEnvironment Environment()const{
        OrdinaryRemovalEnvironment e;e.tile.view.clip=e.redraw.viewClip=e.redraw.client={-100000,-100000,100000,100000};e.tile.labelsEnabled=f.v%2;e.tile.rotation=static_cast<std::uint16_t>(f.rotation);
        const int origins[][2]={{100,200},{32760,-32760},{-32768,32767},{32000,32000}};
        int active=f.active,receiver=f.receiver,x=origins[f.v%4][0],y=origins[f.v%4][1];unsigned automatic=f.v%2;
        if(last==1){active=(f.active+2)%3;automatic=(f.v+1)%2;receiver=(f.receiver+1)%3;x=-2000+profile%71;y=3000+profile%91;}
        if(last==2){active=(profile+trace.waits)%3;automatic=trace.waits%2;receiver=(f.receiver+trace.waits+1)%3;x=1000+profile;y=2000+profile;}
        if(last==3){active=2;receiver=1;automatic=1;x=-1234;y=2345;}
        e.tile.view.zoom=static_cast<std::int16_t>(active);e.tile.view.automaticInvalidate=automatic;e.tile.view.originX=static_cast<std::int16_t>(x);e.tile.view.originY=static_cast<std::int16_t>(y);e.redraw.view.zoom=static_cast<std::int16_t>(receiver);e.tile.underground=e.redraw.activeView.underground=0;e.redraw.activeView.view={static_cast<unsigned>(active),static_cast<std::int16_t>(x),static_cast<std::int16_t>(y)};return e;
    }
    void Present(Random& r,DirtyRedrawRuntime& runtime){if(f.post){last=1;auto s=r.State();s.crt^=0x5a5a1234+profile;r=Random(s);runtime.dirty.top=-900-int(profile%31);runtime.rasterClip={41+int(profile),42,43,44};}}
    void Wait(Random& r,DirtyRedrawRuntime& runtime,CityModel& working,SimulationState& state){last=2;++trace.waits;auto s=r.State();s.crt^=0x12345678+trace.waits;r=Random(s);runtime.dirty.top=-700-int(trace.waits);runtime.rasterClip={51+int(profile),52,53,54};
        const auto root=f.x*128+f.y,sample=f.bx*128+f.by;const auto alt=working.altm[sample];working.altm[sample]=static_cast<std::uint16_t>((alt&0xffe0)|((alt+trace.waits*3)&31));working.xbit[root]^=4;if(f.post)working.xbld[root]=0xca;
        state.controls.mode=static_cast<std::uint16_t>((f.mode+trace.waits)%2);state.waterLevel=static_cast<std::int16_t>(f.water+(trace.waits%2?3:-1));state.controls.rotation=static_cast<std::uint16_t>((f.rotation+trace.waits)%4);
        for(unsigned i=0;i<1500;++i)metrics[i].height=static_cast<std::uint16_t>(i*991+profile*17+trace.waits*97);
        if(f.building==0xd7){(*working.xtxt)[f.bx*128+f.by]=61;(*working.xmic)[80]=0xd7;(*working.xmic)[84]=static_cast<std::uint8_t>((profile+trace.waits)&31);}
    }
    void Frontend(CityModel& c,SimulationState& state,Random& r,DirtyRedrawRuntime& runtime){if(f.post){last=3;auto s=r.State();s.crt^=0xa1b2c3d4u+profile;r=Random(s);state.availability.masks[5]^=0x20000000|profile;const auto root=f.x*128+f.y;c.xbld[root]=0xca;c.xter[root]=0;(*c.xtxt)[root]=61;(*c.xmic)[80]=0x7a;state.controls.mode=static_cast<std::uint16_t>(f.mode^1);state.waterLevel=15;state.controls.rotation=static_cast<std::uint16_t>((f.rotation+1)%4);runtime.dirty.top=-500-int(profile);runtime.rasterClip={61+int(profile),62,63,64};}}
    unsigned Packet()const{
        OrdinaryHash h;for(auto n:city->altm)h.Add(n,2);for(const auto* plane:{&city->xbld,&city->xbit,&city->xzon,&city->xter,&*city->xund,&*city->xtxt})for(auto n:*plane)h.Add(n,1);
        for(auto n:*city->xthg)h.Add(n,1);for(auto n:state->buildingTileCounts)h.Add(static_cast<std::uint16_t>(n),2);for(auto n:state->census.sectorCounts)h.Add(n,2);h.Add(state->support.native004B301C,2);
        for(auto n:{runtime.dirty.left,runtime.dirty.top,runtime.dirty.right,runtime.dirty.bottom,runtime.traversalClip.left,runtime.traversalClip.top,runtime.traversalClip.right,runtime.traversalClip.bottom})h.Add(n,4);
        for(auto n:*city->xmic)h.Add(n,1);for(const auto& label:state->labels)for(auto n:label)h.Add(n,1);h.Add(state->availability.masks[5],4);h.Add(state->feedback.sectorMask,2);h.Add(state->native004B2FF0,2);h.Add(state->utilities->markedTransportTiles,2);h.Add(state->controls.mode,2);h.Add(state->waterLevel,2);h.Add(state->controls.rotation,2);
        for(auto n:{runtime.rasterClip.left,runtime.rasterClip.top,runtime.rasterClip.right,runtime.rasterClip.bottom})h.Add(n,4);
        h.Add(runtime.shadowMode,4);h.Add(runtime.bufferBound,1);for(auto n:runtime.diagonalBounds)h.Add(n,2);h.Add(random.State().crt,4);h.Add(trace.waits,4);h.Add(trace.draws,4);
        for(const auto& r:trace.requests){h.Add(r.sprite,2);h.Add(static_cast<std::uint16_t>(r.x),2);h.Add(static_cast<std::uint16_t>(r.y),2);h.Add(r.flip,2);}
        h.Add(static_cast<unsigned>(trace.events.size()),4);for(const auto& e:trace.events){h.Add(e.kind,1);h.Add(static_cast<std::uint16_t>(e.x),2);h.Add(static_cast<std::uint16_t>(e.y),2);h.Add(e.value,4);h.Add(e.rectangle.has_value(),1);const auto r=e.rectangle.value_or(MarkerRectangle{});for(auto n:{r.left,r.top,r.right,r.bottom})h.Add(n,4);}return h.value;
    }
};
