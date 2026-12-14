#pragma once
#include "sim/TunnelRemoval.h"
#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include <memory>
using namespace sc2k::sim;
struct TunnelCase
{
    unsigned direction,v,length,receiver,active,terminal,seed,rotation,slot;int x,y,tx,ty,dx,dy;bool animated,post,main=false,under=false;
    explicit TunnelCase(unsigned profile){
        if(profile==192){*this=TunnelCase(96);main=true;return;}
        if(profile==193){*this=TunnelCase(96);x=y=ty=16;tx=17;main=true;under=true;active=0;return;}
        direction=profile/48;const auto q=profile%48;v=q/6;const unsigned lengths[]={1,2,5,11,33,64,126,127};const int axis[]={17,127,0,29,64,1,126,63};const int xx[]={-1,0,1,0},yy[]={0,-1,0,1};
        length=lengths[v];dx=xx[direction];dy=yy[direction];x=direction==0?length:direction==2?0:axis[v];y=direction==1?length:direction==3?0:axis[v];tx=x+dx*int(length);ty=y+dy*int(length);
        receiver=q%3;active=(q%3+1+v)%3;animated=q/3%2!=0;terminal=0x3f+(profile/3+v)%4;seed=profile*0x9e3779b9u+0x1234567u;rotation=profile/12%4;post=v>=4;slot=v>=4?7:0;
    }
};
struct TunnelHash{unsigned value=2166136261u;void Add(unsigned n,unsigned size){for(unsigned i=0;i<size;++i)value=(value^((n>>(8*i))&255))*16777619u;}};
struct TunnelTrace
{
    struct Event{unsigned kind;int x=0,y=0;unsigned value=0;std::optional<MarkerRectangle> rectangle;};
    std::vector<Event> events;std::vector<MarkerSpriteRequest> requests;unsigned waits=0,draws=0;
    void Add(unsigned k,int x=0,int y=0,unsigned value=0,std::optional<MarkerRectangle> r={}){events.push_back({k,x,y,value,r});}
    void Step(const TunnelRemovalStepEffects& step){draws+=step.crtDraws;for(const auto& e:step.events){switch(e.kind){
        case TunnelRemovalEventKind::TileDirty:Add(1,e.x,e.y);break;case TunnelRemovalEventKind::TileWrite:Add(3,e.x,e.y);break;case TunnelRemovalEventKind::PrepareRaster:Add(7,0,0,0,e.rectangle);break;
        case TunnelRemovalEventKind::Sprite:Add(4,0,0,static_cast<unsigned>(requests.size()));requests.push_back(step.requests[e.value]);break;
        case TunnelRemovalEventKind::InvalidateActive:Add(5);break;case TunnelRemovalEventKind::Cleanup:Add(8);break;case TunnelRemovalEventKind::InvalidateReceiver:Add(9,0,0,0,e.rectangle);break;
        case TunnelRemovalEventKind::Present:Add(10);break;case TunnelRemovalEventKind::Sound:Add(6,0,0,e.value);break;case TunnelRemovalEventKind::Wait:Add(11,0,0,e.value);break;
        case TunnelRemovalEventKind::Redraw:for(unsigned i=0;i<step.redraw->activeInvalidations;++i)Add(5);Add(12);break;
    }}}
};
struct TunnelFixture
{
    unsigned profile;TunnelCase f;std::unique_ptr<CityModel> city=std::make_unique<CityModel>();std::unique_ptr<SimulationState> state=std::make_unique<SimulationState>();
    Random random;DirtyRedrawRuntime runtime;TileDirtyTables tiles;EntityDirtyTables entities;NeighbourNameRecords names{};EntitySpriteTables sprites;
    std::vector<MarkerSpriteMetrics> metrics;TunnelTrace trace;bool presented=false;
    explicit TunnelFixture(unsigned p):profile(p),f(p),random({7,f.seed,9}),metrics(1500){
        city->xtxt.emplace();city->xthg.emplace();city->xund.emplace();
        for(unsigned i=0;i<16384;++i)city->altm[i]=static_cast<std::uint16_t>(((i*7+p)&31)|(((i*13+p*3)&31)<<5)|(((i*11+p*5)&63)<<10));
        const unsigned inside[]={0,1,0x2c,0x70,0xcc,0xfc,0xff};
        for(unsigned j=0;j<=f.length;++j){const int x=f.x+f.dx*int(j),y=f.y+f.dy*int(j),i=x*128+y;
            city->xbld[i]=static_cast<std::uint8_t>(j==0?0x3f+f.direction:j==f.length?f.terminal:inside[j%7]);city->xzon[i]=static_cast<std::uint8_t>(0xe0|(j+p)%16);city->xbit[i]=static_cast<std::uint8_t>(j*37+p*17);(*city->xund)[i]=static_cast<std::uint8_t>((j*11+p)%36);
        }
        const unsigned markers[]={0,1,51,200,201,206,240,1};
        for(unsigned end=0;end<2;++end){const int x=end?f.tx:f.x,y=end?f.ty:f.y;const auto marker=markers[(f.v+end*3)%8];(*city->xtxt)[x*128+y]=static_cast<std::uint8_t>(marker);
            if(marker>=201&&marker<=240){const std::uint8_t r[]={static_cast<std::uint8_t>(1+(p+end)%16),7,11,static_cast<std::uint8_t>(x),static_cast<std::uint8_t>(y),3,31,41,51,61,71,81};for(unsigned i=0;i<12;++i)(*city->xthg)[(marker-201)*12+i]=r[i];}
        }
        if(f.slot==7){const std::uint8_t r[]={static_cast<std::uint8_t>(1+p%16),7,11,static_cast<std::uint8_t>(f.x),static_cast<std::uint8_t>(f.y),3,31,41,51,61,71,81};for(unsigned i=0;i<12;++i)(*city->xthg)[7*12+i]=r[i];}
        city->xbld[2*128+3]=0xcb;city->xzon[2*128+3]=0xa7;city->xbit[2*128+3]=0xd3;(*city->xund)[2*128+3]=31;(*city->xtxt)[2*128+3]=51;
        if(f.under){city->altm[f.x*128+f.y]=city->altm[f.tx*128+f.ty]=0x7c00;(*city->xund)[f.x*128+f.y]=(*city->xund)[f.tx*128+f.ty]=0;}
        for(unsigned i=0;i<1500;++i)metrics[i]={static_cast<std::uint16_t>(i*997+p*31),static_cast<std::uint16_t>(i*991+p*17)};
        if(f.under)for(auto& m:metrics)m={1,1};
        for(unsigned i=0;i<256;++i)state->buildingTileCounts[i]=static_cast<std::int16_t>(static_cast<std::uint16_t>(0x7ff0+i*257));state->buildingTileCounts[0]=-32768;state->buildingTileCounts[5]=32767;state->buildingTileCounts[6]=-1;
        for(unsigned i=0;i<16;++i)state->census.sectorCounts[i]=static_cast<std::uint16_t>(65535+i);state->support.native004B301C=17;state->events.native004B341C=static_cast<std::int16_t>(f.slot);state->controls.rotation=static_cast<std::uint16_t>(f.rotation);
        const MarkerRectangle dirty[]={{11,22,33,44},{0,-1000,0,0},{100,100,10,10},{(-2147483647-1),(-2147483647-1),2147483647,2147483647}};
        runtime.dirty=dirty[f.v%4];runtime.diagonalBounds={1000,1000,0,0};runtime.rasterClip={31,32,33,34};runtime.shadowMode=0xdeadbeef;runtime.bufferBound=true;
        if(f.under)runtime.dirty={0,-1000,0,0};
        for(unsigned i=0;i<72;++i)tiles.surface[i]=static_cast<std::int16_t>(i*7%300);tiles.corners={0x10,0x20,0x40,0x80};
        for(unsigned i=0;i<17;++i){entities.upper[i]=static_cast<std::uint8_t>(i*13+17);entities.lower[i]=static_cast<std::uint8_t>(i*19+23);entities.halfWidth[i]=static_cast<std::uint8_t>(i*29+31);}
    }
    TunnelRemovalResources Resources()const{return {tiles,entities,names,sprites,metrics};}
    TunnelRemovalInput Input()const{return {static_cast<std::int16_t>(f.x),static_cast<std::int16_t>(f.y),static_cast<std::uint16_t>(f.receiver),f.animated,f.main};}
    TunnelRemovalEnvironment Environment()const{
        TunnelRemovalEnvironment e;e.tile.view.clip=e.redraw.viewClip=e.redraw.client={-100000,-100000,100000,100000};e.tile.labelsEnabled=f.v%2;e.tile.rotation=static_cast<std::uint16_t>(f.rotation);
        const int origins[][2]={{100,200},{32760,-32760},{-32768,32767},{32000,32000}};
        int active=f.active,receiver=f.receiver,x=origins[f.v%4][0],y=origins[f.v%4][1];unsigned automatic=f.v%2;
        if(f.under)x=y=100;
        if(presented&&f.post){active=(f.active+2)%3;automatic=(f.v+1)%2;receiver=(f.receiver+1)%3;x=-2000+profile%71;y=3000+profile%91;}
        if(trace.waits){active=(profile+trace.waits)%3;automatic=trace.waits%2;receiver=(f.receiver+trace.waits+1)%3;x=1000+profile;y=2000+profile;}
        e.tile.view.zoom=static_cast<std::int16_t>(active);e.tile.view.automaticInvalidate=automatic;e.tile.view.originX=static_cast<std::int16_t>(x);e.tile.view.originY=static_cast<std::int16_t>(y);e.redraw.view.zoom=static_cast<std::int16_t>(receiver);e.tile.underground=e.redraw.activeView.underground=f.under?1:0;e.redraw.activeView.view={static_cast<unsigned>(active),static_cast<std::int16_t>(x),static_cast<std::int16_t>(y)};return e;
    }
    void Present(Random& r,DirtyRedrawRuntime& runtime){presented=true;if(f.post){auto s=r.State();s.crt^=0x5a5a1234+profile;r=Random(s);runtime.dirty.top=-900-int(profile%31);runtime.rasterClip={41+int(profile),42,43,44};}}
    void Wait(Random& r,DirtyRedrawRuntime& runtime){++trace.waits;auto s=r.State();s.crt^=0x12345678+trace.waits;r=Random(s);runtime.dirty.top=-700-int(trace.waits);runtime.rasterClip={51+int(profile),52,53,54};}
    unsigned Packet()const{
        TunnelHash h;for(auto n:city->altm)h.Add(n,2);for(const auto* plane:{&city->xbld,&city->xbit,&city->xzon,&city->xter,&*city->xund,&*city->xtxt})for(auto n:*plane)h.Add(n,1);
        for(auto n:*city->xthg)h.Add(n,1);for(auto n:state->buildingTileCounts)h.Add(static_cast<std::uint16_t>(n),2);for(auto n:state->census.sectorCounts)h.Add(n,2);h.Add(state->support.native004B301C,2);
        for(auto n:{runtime.dirty.left,runtime.dirty.top,runtime.dirty.right,runtime.dirty.bottom,runtime.traversalClip.left,runtime.traversalClip.top,runtime.traversalClip.right,runtime.traversalClip.bottom,runtime.rasterClip.left,runtime.rasterClip.top,runtime.rasterClip.right,runtime.rasterClip.bottom})h.Add(n,4);
        h.Add(runtime.shadowMode,4);h.Add(runtime.bufferBound,1);for(auto n:runtime.diagonalBounds)h.Add(n,2);h.Add(random.State().crt,4);h.Add(trace.waits,4);h.Add(trace.draws,4);
        for(const auto& r:trace.requests){h.Add(r.sprite,2);h.Add(static_cast<std::uint16_t>(r.x),2);h.Add(static_cast<std::uint16_t>(r.y),2);h.Add(r.flip,2);}
        h.Add(static_cast<unsigned>(trace.events.size()),4);for(const auto& e:trace.events){h.Add(e.kind,1);h.Add(static_cast<std::uint16_t>(e.x),2);h.Add(static_cast<std::uint16_t>(e.y),2);h.Add(e.value,4);h.Add(e.rectangle.has_value(),1);const auto r=e.rectangle.value_or(MarkerRectangle{});for(auto n:{r.left,r.top,r.right,r.bottom})h.Add(n,4);}return h.value;
    }
};
