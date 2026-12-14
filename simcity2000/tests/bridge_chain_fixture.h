#pragma once
#include "sim/BridgeRemoval.h"
#include "sim/PlantRemoval.h"
#include "sim/BuildingCatalog.h"
#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include <memory>
#include <array>
using namespace sc2k::sim;
struct ChainCase
{
    unsigned family=0,v=0,size=1,length=1,receiver=0,active=0,building=0x51,shape=0,mode=0,seed=0,ground=8,child=0;
    int bx=18,by=28,x=18,y=28,water=0;
    bool horizontal=true,animated=false,wet=false,ordinary=false,corner=false,mixed=false,trailing=false,shiftChild=false;
    explicit ChainCase(unsigned profile){
        if(profile>=180){
            if(profile<184){*this=ChainCase(108);length=1;bx=17;by=28;x=17;y=29;child=0;animated=true;ordinary=true;
                if(profile==181){family=2;horizontal=false;building=0x49;}
                if(profile==182){family=3;horizontal=true;building=0x4a;by=127;x=18;y=127;corner=true;}
                if(profile==183){family=3;horizontal=true;building=0x4a;by=29;x=18;y=29;corner=true;}
            }else if(profile<186){*this=ChainCase(profile==184?0:24);length=4;x=profile==184?21:18;y=profile==184?28:31;animated=true;receiver=1;active=2;mixed=true;}
            else{*this=ChainCase(168+profile%2);trailing=true;}
            seed=profile*0x9e3779b9u+0x1234567u;return;
        }
        family=profile/24;v=profile%24;if(profile>=168){family=4;v=profile-168;}
        size=family<2?1:2;horizontal=family==0||family==3||family==4||family==6;length=1+v/6%3;if(profile>=168)length=3;
        x=bx+(horizontal?int(length/2*size):0);y=by+(horizontal?0:int(length/2*size));
        if(size==2&&profile<168){x+=v%2;y+=v/2%2;}
        receiver=v%3;active=(v+1)%3;animated=profile<168?v/3%2!=0:true;
        const unsigned buildings[]={0x51,0x58,0x49,0x4a,0x61,0x6a,0x6b},shapes[]={0,1,50};const int waters[]={0,9,15,-1};
        building=buildings[family];shape=shapes[v/4%3];mode=v%2;water=waters[v%4];seed=profile*0x9e3779b9u+0x1234567u;ground=v%5==0?0:8;wet=v%2!=0;child=profile>=168?(v%2?0xfe:0xc9):0;
        if(profile==170||profile==171){corner=true;shiftChild=true;}
    }
};
struct ChainHash
{
    unsigned value=2166136261u;
    void Add(unsigned n,unsigned size){for(unsigned i=0;i<size;++i)value=(value^((n>>(i*8))&255))*16777619u;}
};
struct ChainTrace
{
    struct Event{unsigned kind;int x=0,y=0;unsigned value=0;std::optional<MarkerRectangle> rect;};
    std::vector<Event> events;std::vector<MarkerSpriteRequest> requests;std::vector<std::array<int,5>> roots;
    unsigned waits=0,draws=0;
    void EventAt(unsigned k,int x=0,int y=0,unsigned value=0,std::optional<MarkerRectangle> r={}){events.push_back({k,x,y,value,r});}
    void Sprite(const MarkerSpriteRequest& r){EventAt(4,0,0,static_cast<unsigned>(requests.size()));requests.push_back(r);}
    void Root(const CityModel& city,int x,int y,bool animated,unsigned zoom){roots.push_back({x,y,int(animated),city.xbld[x*128+y],int(zoom)});}
    void Entry(bool acquire,const EntityDirtyEffects& e){if(acquire)EventAt(0);if(e.invalidateActive)EventAt(5);}
    void Span(const BridgeRemovalSpanEffects& s){draws+=s.crtDraws;for(const auto& e:s.events){
        switch(e.kind){case BridgeRemovalSpanEventKind::TileDirty:EventAt(1,e.x,e.y);break;case BridgeRemovalSpanEventKind::TileWrite:EventAt(3,e.x,e.y);break;
        case BridgeRemovalSpanEventKind::Sprite:Sprite(s.requests[e.value]);break;case BridgeRemovalSpanEventKind::InvalidateActive:EventAt(5);break;}
    }}
    void Redraw(const RemovalRedrawEffects& r){for(unsigned i=0;i<r.activeInvalidations;++i)EventAt(5);EventAt(12);}
    void Bridge(const BridgeRemovalStepEffects& s){for(const auto& e:s.events){switch(e.kind){
        case BridgeRemovalEventKind::TileDirty:EventAt(1,e.x,e.y);break;case BridgeRemovalEventKind::Terrain:EventAt(2,e.x,e.y);break;case BridgeRemovalEventKind::TileWrite:EventAt(3,e.x,e.y);break;
        case BridgeRemovalEventKind::Span:Span(s.spans[e.value]);break;case BridgeRemovalEventKind::InvalidateActive:EventAt(5);break;case BridgeRemovalEventKind::Sound:EventAt(6,0,0,e.value);break;
        case BridgeRemovalEventKind::PrepareRaster:EventAt(7);break;case BridgeRemovalEventKind::Cleanup:EventAt(8);break;case BridgeRemovalEventKind::InvalidateReceiver:EventAt(9,0,0,0,e.rectangle);break;
        case BridgeRemovalEventKind::Present:EventAt(10);break;case BridgeRemovalEventKind::Wait:EventAt(11,0,0,e.value);break;case BridgeRemovalEventKind::Redraw:Redraw(*s.redraw);break;
    }}}
    void Plant(const PlantRemovalStepEffects& s){if(s.frame){draws+=s.frame->crtDraws;for(const auto& e:s.frame->events){switch(e.kind){
        case RemovalExplosionEventKind::PrepareRaster:EventAt(7);break;case RemovalExplosionEventKind::Sprite:Sprite(s.frame->requests[e.value]);break;
        case RemovalExplosionEventKind::InvalidateActive:EventAt(5);break;case RemovalExplosionEventKind::Cleanup:EventAt(8);break;case RemovalExplosionEventKind::InvalidateReceiver:EventAt(9,0,0,0,e.rectangle);break;
        case RemovalExplosionEventKind::Present:EventAt(10);break;case RemovalExplosionEventKind::Sound:EventAt(6,0,0,e.value);break;case RemovalExplosionEventKind::Wait:EventAt(11,0,0,e.value);break;
    }}}if(s.footprint)draws+=s.footprint->crtDraws;if(s.redraw)Redraw(*s.redraw);}
};
struct ChainFixture
{
    ChainCase f;std::unique_ptr<CityModel> city=std::make_unique<CityModel>();std::unique_ptr<SimulationState> state=std::make_unique<SimulationState>();
    Random random;DirtyRedrawRuntime runtime;TileDirtyTables tiles;EntityDirtyTables entities;NeighbourNameRecords names{};EntitySpriteTables sprites;
    std::vector<MarkerSpriteMetrics> metrics;TerrainReconstructionTables terrain;BuildingSizes sizes{};CornerMarkers corners{};ChainTrace trace;
    explicit ChainFixture(unsigned profile):f(profile),random({7,f.seed,9}),metrics(1500,{8,8}){
        city->xtxt.emplace();city->xthg.emplace();city->xund.emplace();city->altm.fill(3|(9<<5));
        for(unsigned j=0;j<f.length;++j){const int x=f.bx+(f.horizontal?int(j*f.size):0),y=f.by+(f.horizontal?0:int(j*f.size));
            for(unsigned dx=0;dx<f.size;++dx)for(unsigned dy=0;dy<f.size;++dy){if(f.child&&!f.trailing&&(dx||dy))continue;
                if(x+dx>=128||y+dy>=128)continue;
                const int i=(x+dx)*128+y+dy;city->xbld[i]=static_cast<std::uint8_t>(f.building);city->xzon[i]=static_cast<std::uint8_t>(((f.family>=2&&f.family<=4)?0xf0:0x80)|(f.v%2?7:2));
                city->xbit[i]=static_cast<std::uint8_t>(((f.family>=2&&f.family<=4)?4:0)|(f.horizontal?2:0)|0x50);
                if(f.mixed&&(j==1||j==2)){city->xbld[i]=static_cast<std::uint8_t>(0x69+j);city->xbit[i]=f.horizontal?0:2;}
            }
        }
        for(const int end:{-1,int(f.length)}){const int x=f.bx+(f.horizontal?end*int(f.size):0),y=f.by+(f.horizontal?0:end*int(f.size));
            for(unsigned dx=0;dx<f.size;++dx)for(unsigned dy=0;dy<f.size;++dy){const int i=(x+dx)*128+y+dy;if(y+dy>=128)continue;
                city->altm[i]=static_cast<std::uint16_t>(f.ground|(12<<5));(*city->xund)[i]=31;city->xbit[i]=f.wet?6:2;city->xzon[i]=2;
            }
        }
        if(f.child){const int childx=f.trailing?f.bx+int(f.length*f.size):16;city->xbld[childx*128+28]=static_cast<std::uint8_t>(f.child);city->xzon[childx*128+28]=f.shiftChild?0x22:0x82;}
        if(f.ordinary){city->xbld[f.x*128+f.y]=0x70;city->xzon[f.x*128+f.y]=f.corner?0x20:0x80;}
        city->xbld[2*128+3]=0xcc;city->xbit[2*128+3]=0xd3;city->xzon[2*128+3]=0xe2;
        for(unsigned i=0;i<256;++i)state->buildingTileCounts[i]=static_cast<std::int16_t>(static_cast<std::uint16_t>(0x7ff0+i*257));state->buildingTileCounts[0]=-32768;state->buildingTileCounts[5]=32767;state->buildingTileCounts[6]=-1;
        for(unsigned i=0;i<16;++i)state->census.sectorCounts[i]=static_cast<std::uint16_t>(65535+i);state->support.native004B301C=17;
        runtime.dirty={0,-1000,0,0};runtime.diagonalBounds={1000,1000,0,0};tiles.corners={0x10,0x20,0x40,0x80};
        const int dx[]={-1,0,1,1,1,0,-1,-1},dy[]={-1,-1,-1,0,1,1,1,0};for(unsigned i=0;i<8;++i){terrain.dx[i]=static_cast<std::int16_t>(dx[i]);terrain.dy[i]=static_cast<std::int16_t>(dy[i]);terrain.bits[i]=static_cast<std::uint8_t>(1<<i);}terrain.shapes.fill(static_cast<std::uint8_t>(f.shape));
        sizes.fill(4);corners.fill(0xf0);if(f.ordinary)sizes[0]=2;if(f.corner)for(unsigned i=0;i<16;++i)corners[i]=static_cast<std::uint16_t>(0x10<<i%4);
    }
    BuildingCatalog Catalog()const{return BuildingCatalog(sizes,corners,std::nullopt);}
    BridgeRemovalResources Resources()const{return {tiles,entities,names,sprites,metrics,terrain};}
    BridgeRemovalEnvironment Environment(bool child=false)const{
        BridgeRemovalEnvironment e;e.tile.view.clip=e.redraw.viewClip=e.redraw.client={-10000,-10000,10000,10000};
        e.tile.view.zoom=static_cast<std::int16_t>(trace.waits?trace.waits%3:f.active);e.tile.view.automaticInvalidate=trace.waits?trace.waits%2:f.v%2;
        e.tile.view.originX=static_cast<std::int16_t>(trace.waits?1000+trace.waits:100);e.tile.view.originY=static_cast<std::int16_t>(trace.waits?2000+trace.waits:200);
        e.redraw.view.zoom=child?e.tile.view.zoom:static_cast<std::int16_t>((f.receiver+trace.waits)%3);
        e.terrain.appMode=static_cast<std::uint16_t>(trace.waits?trace.waits%2:f.mode);e.terrain.waterLevel=static_cast<std::int16_t>(trace.waits?7+trace.waits:f.water);e.terrain.activeViewToken=0x2003000;return e;
    }
    void Wait(Random& streams,DirtyRedrawRuntime& r){++trace.waits;auto s=streams.State();s.crt^=0x12345678+trace.waits;streams=Random(s);r.dirty.top=-700-int(trace.waits);}
    unsigned Packet()const{
        ChainHash h;for(auto n:city->altm)h.Add(n,2);for(const auto* plane:{&city->xbld,&city->xbit,&city->xzon,&city->xter,&*city->xund,&*city->xtxt})for(auto n:*plane)h.Add(n,1);
        for(auto n:*city->xthg)h.Add(n,1);for(auto n:state->buildingTileCounts)h.Add(static_cast<std::uint16_t>(n),2);for(auto n:state->census.sectorCounts)h.Add(n,2);h.Add(state->support.native004B301C,2);
        for(auto n:{runtime.dirty.left,runtime.dirty.top,runtime.dirty.right,runtime.dirty.bottom,runtime.traversalClip.left,runtime.traversalClip.top,runtime.traversalClip.right,runtime.traversalClip.bottom})h.Add(n,4);
        for(auto n:runtime.diagonalBounds)h.Add(n,2);h.Add(random.State().crt,4);h.Add(trace.waits,4);h.Add(trace.draws,4);h.Add(static_cast<unsigned>(trace.roots.size()),4);
        for(const auto& root:trace.roots)for(auto n:root)h.Add(static_cast<std::uint16_t>(n),2);
        h.Add(static_cast<unsigned>(trace.requests.size()),4);for(const auto& r:trace.requests){h.Add(r.sprite,2);h.Add(static_cast<std::uint16_t>(r.x),2);h.Add(static_cast<std::uint16_t>(r.y),2);h.Add(r.flip,2);}
        h.Add(static_cast<unsigned>(trace.events.size()),4);for(const auto& e:trace.events){h.Add(e.kind,1);h.Add(static_cast<std::uint16_t>(e.x),2);h.Add(static_cast<std::uint16_t>(e.y),2);h.Add(e.value,4);h.Add(e.rect.has_value(),1);const auto r=e.rect.value_or(MarkerRectangle{});for(auto n:{r.left,r.top,r.right,r.bottom})h.Add(n,4);}return h.value;
    }
};
